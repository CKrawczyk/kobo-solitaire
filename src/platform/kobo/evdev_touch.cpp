#include "platform/log.h"
#include "platform/kobo/evdev_touch.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <utility>

#include "platform/kobo/power_irq.h"
#include "platform/region_copy.h"
#include "platform/tilt_tracker.h"

#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <unistd.h>

// The koxtoolchain cross-sysroot's linux/input.h predates the MT-B slot protocol constant;
// 0x2f is ABS_MT_SLOT's stable, longstanding value from the upstream kernel UAPI header
// (include/uapi/linux/input-event-codes.h), safe to hardcode as a fallback.
#ifndef ABS_MT_SLOT
#define ABS_MT_SLOT 0x2f
#endif

namespace solitaire {

namespace {
bool hasAbsAxis(int fd, unsigned axis) {
    unsigned char bits[(ABS_MAX + 7) / 8] = {};
    if (ioctl(fd, EVIOCGBIT(EV_ABS, sizeof bits), bits) < 0) return false;
    return bits[axis / 8] & (1u << (axis % 8));
}

bool envFlag(const char* name) {
    const char* v = getenv(name);
    return v && *v && *v != '0';
}

// The env var's value if it is set, otherwise `fallback`.
bool envOverride(const char* name, bool fallback) {
    const char* v = getenv(name);
    if (!v || !*v) return fallback;
    return *v != '0';
}

// A Kobo touch panel's slot count is small in practice (2-10); this is a defensive cap, not a
// hardware limit -- extra slots beyond it are simply never tracked (equivalent to a very large
// number of "ignored third+ fingers", already a defined case for GestureRecognizer).
constexpr int kMaxSlots = 16;

int64_t nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}
}  // namespace

// Kobo reports the sleep cover's magnet sensor as a key on its gpio-keys device, held down while
// the cover is closed: KEY_F1 (59) on recent models, KEY_H (35) on older ones (the same codes
// KOReader maps to the sleep cover).
constexpr int kSleepCoverKeys[] = {KEY_F1, KEY_H};

namespace {
bool bitSet(const unsigned char* bits, int k) { return bits[k / 8] & (1u << (k % 8)); }
}  // namespace

// Kobo's tilt sensor codes (EV_MSC / MSC_RAW), as used by KOReader on Forma, Libra and later.
constexpr int kGsensorPortraitDown = 0x17;  // upside down
constexpr int kGsensorPortraitUp = 0x18;    // upright

namespace {
// One line per input device for crash.log: event types, MSC and ABS codes (with current values).
void describeDevice(int fd, const char* path) {
    char name[64] = "?";
    ioctl(fd, EVIOCGNAME(sizeof name), name);
    unsigned char types[(EV_MAX + 7) / 8] = {}, msc[(MSC_MAX + 7) / 8] = {}, abs[(ABS_MAX + 7) / 8] = {};
    ioctl(fd, EVIOCGBIT(0, sizeof types), types);
    std::string line = std::string(path) + " \"" + name + "\" types:";
    for (int t = 0; t <= EV_MAX && t < 32; ++t)
        if (bitSet(types, t)) line += " " + std::to_string(t);
    if (bitSet(types, EV_MSC) && ioctl(fd, EVIOCGBIT(EV_MSC, sizeof msc), msc) >= 0) {
        line += " msc:";
        for (int c = 0; c <= MSC_MAX; ++c)
            if (bitSet(msc, c)) line += " " + std::to_string(c);
    }
    if (bitSet(types, EV_ABS) && ioctl(fd, EVIOCGBIT(EV_ABS, sizeof abs), abs) >= 0) {
        line += " abs:";
        int shown = 0;
        for (int c = 0; c <= ABS_MAX && shown < 8; ++c) {
            if (!bitSet(abs, c)) continue;
            input_absinfo a{};
            ioctl(fd, EVIOCGABS(c), &a);
            line += " " + std::to_string(c) + "=" + std::to_string(a.value) + "[" + std::to_string(a.minimum) +
                    ".." + std::to_string(a.maximum) + "]";
            ++shown;
        }
    }
    std::fprintf(stderr, "input detail: %s\n", line.c_str());
}
}  // namespace

void EvdevTouch::openGyro() {
    if (getenv("SOLITAIRE_GYRO") && !envFlag("SOLITAIRE_GYRO")) return;  // SOLITAIRE_GYRO=0: off
    gyroSwap_ = envFlag("SOLITAIRE_GYRO_SWAP");
    for (int i = 0; i < 12; ++i) {
        char path[32];
        std::snprintf(path, sizeof path, "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) continue;
        if (debug_) describeDevice(fd, path);
        char name[64] = "";
        ioctl(fd, EVIOCGNAME(sizeof name), name);
        unsigned char types[(EV_MAX + 7) / 8] = {}, msc[(MSC_MAX + 7) / 8] = {};
        ioctl(fd, EVIOCGBIT(0, sizeof types), types);
        const bool mscRaw = bitSet(types, EV_MSC) && ioctl(fd, EVIOCGBIT(EV_MSC, sizeof msc), msc) >= 0 &&
                            bitSet(msc, MSC_RAW) && !bitSet(types, EV_KEY);
        const std::string n = name;
        const bool accelName = n.find("accel") != std::string::npos || n.find("gsensor") != std::string::npos ||
                               n.find("kx1") != std::string::npos;
        if (gyroFd_ < 0 && (mscRaw || accelName)) {
            gyroFd_ = fd;
            // Raw accelerometer axes (EV_ABS X/Y): orientation from the direction of gravity.
            gyroAbs_ = bitSet(types, EV_ABS) && hasAbsAxis(fd, ABS_X) && hasAbsAxis(fd, ABS_Y);
            if (solitaire::verbose()) std::fprintf(stderr, "tilt sensor: %s \"%s\" codes=%d axes=%d%s\n", path, name, mscRaw, gyroAbs_,
                         gyroSwap_ ? " (codes swapped)" : "");
            // Kobo kernels expose an on/off switch for some sensors; list what this one has.
            char sys[96];
            std::snprintf(sys, sizeof sys, "/sys/class/input/event%d/device/", i);
            gyroSysfs_ = sys;
            std::string cmd = std::string("ls ") + sys + " " + sys + "device/ 2>/dev/null | tr '\\n' ' '";
            if (FILE* f = debug_ ? popen(cmd.c_str(), "r") : nullptr) {
                char buf[512] = "";
                size_t got = fread(buf, 1, sizeof buf - 1, f);
                buf[got] = 0;
                pclose(f);
                std::fprintf(stderr, "tilt sensor sysfs: %s\n", buf);
            }
            continue;  // keep it open
        }
        close(fd);
    }
    if (gyroFd_ < 0) {
        if (solitaire::verbose()) std::fprintf(stderr, "tilt sensor: none found\n");
        return;
    }
    // On the Libra Colour the kx122 sends nothing to its input device while Kobo's reader is paused
    // (its axes read 0): the reader polls it through sysfs instead. Do the same: switch it on if it
    // is off (put back on exit) and read "xyz".
    if (debug_)
        for (const char* f : {"enable", "delay", "status", "status_AP", "xyz", "tilt_angle_ll", "tilt_angle_hl", "tilt_timer"})
            std::fprintf(stderr, "tilt sensor %s: %s\n", f, readSysfs(f).c_str());
    std::string en = readSysfs("enable");
    if (!en.empty() && en[0] == '0') {
        if (writeSysfs("enable", "1")) {
            restoreEnable_ = true;
            if (solitaire::verbose()) std::fprintf(stderr, "tilt sensor: switched on\n");
        } else {
            std::fprintf(stderr, "tilt sensor: could not switch on: %s\n", strerror(errno));
        }
    }
}

std::string EvdevTouch::readSysfs(const char* file) const {
    if (gyroSysfs_.empty()) return {};
    std::string path = gyroSysfs_ + file;
    int fd = open(path.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) return "(unreadable)";
    char buf[128];
    ssize_t n = read(fd, buf, sizeof buf - 1);
    close(fd);
    if (n < 0) return "(read error)";
    buf[n] = 0;
    std::string s = buf;
    while (!s.empty() && (s.back() == '\n' || s.back() == ' ')) s.pop_back();
    for (char& c : s)
        if (c == '\n') c = '|';
    return s;
}

bool EvdevTouch::writeSysfs(const char* file, const char* value) const {
    std::string path = gyroSysfs_ + file;
    int fd = open(path.c_str(), O_WRONLY | O_CLOEXEC);
    if (fd < 0) return false;
    bool ok = write(fd, value, strlen(value)) == static_cast<ssize_t>(strlen(value));
    close(fd);
    return ok;
}

void EvdevTouch::sampleSysfs() {
    if (gyroSysfs_.empty()) return;
    const std::string xyz = readSysfs("xyz");
    // Any three integers, whatever the separators ("x y z", "x,y,z", "(x, y, z)").
    int v[3] = {0, 0, 0}, found = 0;
    const char* p = xyz.c_str();
    while (*p && found < 3) {
        if ((*p == '-' && std::isdigit(static_cast<unsigned char>(p[1]))) || std::isdigit(static_cast<unsigned char>(*p))) {
            char* end = nullptr;
            v[found++] = static_cast<int>(std::strtol(p, &end, 10));
            p = end;
        } else {
            ++p;
        }
    }
    if (debug_ && sysfsLogged_ < 4) {  // a few samples, to see the format and scale
        ++sysfsLogged_;
        std::fprintf(stderr, "tilt sensor xyz: \"%s\" status: \"%s\"\n", xyz.c_str(), readSysfs("status").c_str());
    }
    if (found == 3) orientationFromAxes(v[0], v[1], v[2]);
}

void EvdevTouch::setTiltEnabled(bool on) {
    if (on == tiltOn_) return;
    tiltOn_ = on;
    if (gyroSysfs_.empty()) return;
    if (!on && restoreEnable_) {  // we switched it on: off again
        writeSysfs("enable", "0");
        restoreEnable_ = false;
    } else if (on) {
        const std::string en = readSysfs("enable");
        if (!en.empty() && en[0] == '0' && writeSysfs("enable", "1")) restoreEnable_ = true;
    }
    if (solitaire::verbose()) std::fprintf(stderr, "tilt sensor: %s\n", on ? "followed" : "ignored");
}

long EvdevTouch::sensorDelay() const {
    const std::string d = readSysfs("delay");
    return d.empty() || !std::isdigit(static_cast<unsigned char>(d[0])) ? -1 : std::atol(d.c_str());
}

bool EvdevTouch::setSensorDelay(long value) {
    if (gyroSysfs_.empty()) return false;
    if (originalDelay_ < 0) originalDelay_ = sensorDelay();
    const std::string v = std::to_string(value);
    return writeSysfs("delay", v.c_str());
}

void EvdevTouch::setStartedUpsideDown(bool upsideDown) {
    tilt_ = TiltTracker(upsideDown, envFlag("SOLITAIRE_LANDSCAPE_SWAP"));
}

void EvdevTouch::orientationFromAxes(int x, int y, int z) {
    if (auto pose = tilt_.feed(x, y, z)) {
        if (debug_) std::fprintf(stderr, "tilt sensor: x=%d y=%d z=%d -> pose %d\n", x, y, z, *pose);
        poseChange_ = pose;
    }
}

void EvdevTouch::sampleAxes() {
    if (!tiltOn_) return;
    sampleSysfs();
    if (gyroFd_ < 0 || !gyroAbs_) return;
    input_absinfo a[3]{};
    if (ioctl(gyroFd_, EVIOCGABS(ABS_X), &a[0]) < 0 || ioctl(gyroFd_, EVIOCGABS(ABS_Y), &a[1]) < 0) return;
    ioctl(gyroFd_, EVIOCGABS(ABS_Z), &a[2]);
    orientationFromAxes(a[0].value, a[1].value, a[2].value);
}

void EvdevTouch::drainGyro() {
    input_event ev[16];
    ssize_t n;
    while ((n = read(gyroFd_, ev, sizeof ev)) > 0) {
        for (size_t k = 0; k < static_cast<size_t>(n) / sizeof(input_event); ++k) {
            const input_event& e = ev[k];
            if (debug_ && gyroLogged_ < 20 && e.type != EV_SYN) {  // enough to see what the sensor sends
                ++gyroLogged_;
                std::fprintf(stderr, "tilt sensor event: type=%d code=%d value=%d\n", e.type, e.code, e.value);
            }
            if (!tiltOn_ || e.type != EV_MSC || e.code != MSC_RAW) continue;
            if (e.value != kGsensorPortraitDown && e.value != kGsensorPortraitUp) continue;  // landscape, flat
            const bool upsideDown = (e.value == kGsensorPortraitDown) != gyroSwap_;
            poseChange_ = upsideDown ? 2 : 0;
        }
    }
    sampleAxes();
}

std::optional<int> EvdevTouch::takePoseChange() {
    auto c = poseChange_;
    poseChange_.reset();
    return c;
}

EvdevTouch::~EvdevTouch() {
    if (originalDelay_ >= 0) writeSysfs("delay", std::to_string(originalDelay_).c_str());
    if (restoreEnable_) writeSysfs("enable", "0");  // as Kobo's reader left it
    if (gyroFd_ >= 0) close(gyroFd_);
    if (coverFd_ >= 0) close(coverFd_);
    if (fd_ >= 0) close(fd_);
    for (int k : keyFds_) close(k);
}

void EvdevTouch::openPowerKeys() {
    // Logs every input device (always, it's a few lines) so a missing power button can be
    // diagnosed from crash.log: its name, whether it reports KEY_POWER, and whether another
    // program holds it exclusively (then we would never see its key presses).
    for (int i = 0; i < 32; ++i) {
        char path[32];
        std::snprintf(path, sizeof path, "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) continue;
        char name[64] = "?";
        ioctl(fd, EVIOCGNAME(sizeof name), name);
        unsigned char keys[(KEY_MAX + 7) / 8] = {};
        bool hasKeys = ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys) >= 0;
        bool hasPower = hasKeys && (keys[KEY_POWER / 8] & (1u << (KEY_POWER % 8)));
        const char* grab = "free";
        if (ioctl(fd, EVIOCGRAB, 1) == 0) ioctl(fd, EVIOCGRAB, 0);
        else grab = errno == EBUSY ? "held exclusively by another program" : "grab test failed";
        if (solitaire::verbose()) std::fprintf(stderr, "input: %s \"%s\" power=%d %s\n", path, name, hasPower, grab);
        if (!hasPower) { close(fd); continue; }
        // Not grabbed by us: Nickel still gets the press when it resumes, and goes to sleep.
        keyFds_.push_back(fd);
    }
    if (keyFds_.empty()) std::fprintf(stderr, "input: no power button device found\n");
}

void EvdevTouch::initPowerIrq() {
    const std::string text = readProcInterrupts();
    PowerIrqScan scan = scanPowerIrqs(text);
    powerIrqCount_ = scan.count;
    if (solitaire::verbose()) for (const auto& l : scan.lines) std::fprintf(stderr, "power irq: %s\n", l.c_str());
    if (scan.count < 0) {
        // Not found: log the likely candidates so the name can be added.
        std::fprintf(stderr, "power irq: none matched; candidate lines:\n");
        std::istringstream in(text);
        std::string line;
        while (std::getline(in, line)) {
            std::string l = line;
            for (auto& c : l) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if (l.find("key") != std::string::npos || l.find("pwr") != std::string::npos ||
                l.find("power") != std::string::npos || l.find("bd718") != std::string::npos)
                std::fprintf(stderr, "  %s\n", line.c_str());
        }
    }
}

void EvdevTouch::openSleepCover() {
    for (int i = 0; i < 32; ++i) {
        char path[32];
        std::snprintf(path, sizeof path, "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) continue;
        unsigned char keys[(KEY_MAX + 7) / 8] = {};
        bool hasCoverKey = false;
        if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys) >= 0)
            for (int k : kSleepCoverKeys) hasCoverKey = hasCoverKey || bitSet(keys, k);
        if (!hasCoverKey || hasAbsAxis(fd, ABS_MT_POSITION_X) || hasAbsAxis(fd, ABS_X)) {
            close(fd);
            continue;
        }
        std::string codes;
        for (int k = 1; k < KEY_MAX; ++k)
            if (keys[k / 8] & (1u << (k % 8))) codes += " " + std::to_string(k);
        coverFd_ = fd;
        coverWasClosed_ = sleepCoverClosed();
        if (solitaire::verbose()) std::fprintf(stderr, "sleep cover: %s (keys:%s) closed=%d\n", path, codes.c_str(), coverWasClosed_);
        return;
    }
    if (solitaire::verbose()) std::fprintf(stderr, "sleep cover: no device reports key 59 or 35\n");
}

bool EvdevTouch::sleepCoverClosed() const {
    if (coverFd_ < 0) return false;
    unsigned char state[(KEY_MAX + 7) / 8] = {};
    if (ioctl(coverFd_, EVIOCGKEY(sizeof state), state) < 0) return false;
    for (int k : kSleepCoverKeys)
        if (bitSet(state, k)) return true;
    return false;
}

bool EvdevTouch::powerIrqFired() {
    if (powerIrqCount_ < 0) return false;
    long long now = scanPowerIrqs(readProcInterrupts()).count;
    if (now > powerIrqCount_) {
        if (solitaire::verbose()) std::fprintf(stderr, "power irq: count %lld -> %lld\n", powerIrqCount_, now);
        powerIrqCount_ = now;
        return true;
    }
    return false;
}

void EvdevTouch::drainPowerKeys(int fd) {
    input_event ev[16];
    ssize_t n;
    while ((n = read(fd, ev, sizeof ev)) > 0)
        for (size_t k = 0; k < static_cast<size_t>(n) / sizeof(input_event); ++k)
            if (ev[k].type == EV_KEY) {
                std::fprintf(stderr, "key: code=%d value=%d\n", ev[k].code, ev[k].value);
                if (ev[k].code == KEY_POWER && ev[k].value == 1) powerPressed_ = true;
            }
}

bool EvdevTouch::init(const DisplayInfo& display, bool swapXY, bool mirrorX, bool mirrorY) {
    viewW_ = display.width;
    viewH_ = display.height;
    swapXY_ = envOverride("SOLITAIRE_TOUCH_SWAP_XY", swapXY);
    mirrorX_ = envOverride("SOLITAIRE_TOUCH_MIRROR_X", mirrorX);
    mirrorY_ = envOverride("SOLITAIRE_TOUCH_MIRROR_Y", mirrorY);
    debug_ = verbose();
    if (solitaire::verbose()) std::fprintf(stderr, "touch mapping: swap=%d mirrorX=%d mirrorY=%d\n", swapXY_, mirrorX_, mirrorY_);
    openPowerKeys();
    initPowerIrq();
    openSleepCover();
    openGyro();

    for (int i = 0; i < 12; ++i) {
        char path[32];
        std::snprintf(path, sizeof path, "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) continue;
        bool mt = hasAbsAxis(fd, ABS_MT_POSITION_X);
        bool st = hasAbsAxis(fd, ABS_X);
        if (!mt && !st) {
            close(fd);
            continue;
        }
        unsigned xAxis = mt ? ABS_MT_POSITION_X : ABS_X;
        unsigned yAxis = mt ? ABS_MT_POSITION_Y : ABS_Y;
        input_absinfo ax{}, ay{};
        if (ioctl(fd, EVIOCGABS(xAxis), &ax) < 0 || ioctl(fd, EVIOCGABS(yAxis), &ay) < 0) {
            close(fd);
            continue;
        }
        // Nickel keeps running underneath (nothing stops it); without an
        // exclusive grab it reads the same taps we do, so touches leak
        // through to the library/Settings behind our screen.
        if (ioctl(fd, EVIOCGRAB, 1) < 0 && debug_)
            std::fprintf(stderr, "touch: %s EVIOCGRAB failed: %s\n", path, strerror(errno));

        fd_ = fd;
        multiTouch_ = mt;
        {
            char name[64] = "?";
            ioctl(fd, EVIOCGNAME(sizeof name), name);
            if (debug_)
                std::fprintf(stderr, "touch: %s \"%s\" x[%d..%d] y[%d..%d]\n", path, name, ax.minimum,
                         ax.maximum, ay.minimum, ay.maximum);
        }
        rawMinX_ = ax.minimum; rawMaxX_ = ax.maximum;
        rawMinY_ = ay.minimum; rawMaxY_ = ay.maximum;

        int slotCount = 1;
        if (mt) {
            input_absinfo aslot{};
            if (ioctl(fd, EVIOCGABS(ABS_MT_SLOT), &aslot) == 0 && aslot.maximum >= aslot.minimum) {
                slotCount = aslot.maximum - aslot.minimum + 1;
            } else {
                slotCount = 2;  // conservative fallback: enough to recognize a pinch
            }
            slotCount = std::min(slotCount, kMaxSlots);
        }
        slots_.assign(static_cast<size_t>(slotCount), Slot{});
        currentSlot_ = 0;

        if (debug_)
            std::fprintf(stderr, "touch: %s mt=%d slots=%d x[%d..%d] y[%d..%d]\n", path, mt,
                         slotCount, rawMinX_, rawMaxX_, rawMinY_, rawMaxY_);
        return true;
    }
    std::fprintf(stderr, "touch: no touchscreen found under /dev/input\n");
    return false;
}

std::pair<int, int> EvdevTouch::toDisplay(int rawX, int rawY) const {
    int x = rawX, y = rawY;
    int maxX = rawMaxX_, minX = rawMinX_, maxY = rawMaxY_, minY = rawMinY_;
    if (swapXY_) {
        int t = x; x = y; y = t;
        t = maxX; maxX = maxY; maxY = t;
        t = minX; minX = minY; minY = t;
    }
    int px = (maxX > minX) ? static_cast<int>(static_cast<long long>(x - minX) * (viewW_ - 1) /
                                               (maxX - minX))
                            : x;
    int py = (maxY > minY) ? static_cast<int>(static_cast<long long>(y - minY) * (viewH_ - 1) /
                                               (maxY - minY))
                            : y;
    if (mirrorX_) px = viewW_ - 1 - px;
    if (mirrorY_) py = viewH_ - 1 - py;
    // (px, py) is on the upright panel; the picture may be turned.
    Point l = physicalToLogical({px, py}, rotation_, viewW_, viewH_);
    return {l.x, l.y};
}

std::optional<std::variant<Tap, core::GestureEvent>> EvdevTouch::waitForEvent(int timeoutMs) {
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);

    while (true) {
        int remaining = static_cast<int>(
            std::chrono::duration_cast<std::chrono::milliseconds>(
                deadline - std::chrono::steady_clock::now())
                .count());
        // A held touch, a slow drag, or sensor noise can keep producing
        // events without ever completing a down+up cycle; without capping
        // to the caller's original budget here, that would block the main
        // loop (and its idle-exit check) far longer than timeoutMs.
        if (remaining <= 0) return std::nullopt;

        pollfd pfds[1 + 9];
        nfds_t count = 0;
        pfds[count++] = {fd_, POLLIN, 0};
        for (int k : keyFds_)
            if (count < 9) pfds[count++] = {k, POLLIN, 0};
        if (gyroFd_ >= 0) pfds[count++] = {gyroFd_, POLLIN, 0};
        // Wake regularly to check the power key's interrupt count (see power_irq.h), the sleep cover
        // and the tilt sensor: every 250 ms while the game is in use, every second once it has
        // been left alone for a while (fewer wake-ups: a little less battery).
        const bool watching = powerIrqCount_ >= 0 || coverFd_ >= 0 || (gyroFd_ >= 0 && tiltOn_);
        const auto idleFor = std::chrono::steady_clock::now() - lastActivity_;
        const int every = idleFor < std::chrono::seconds(kBusySeconds) ? 250 : 1000;
        const int slice = watching ? std::min(remaining, every) : remaining;
        int rc = poll(pfds, count, slice);
        if (powerIrqFired()) powerPressed_ = true;
        sampleAxes();
        if (coverFd_ >= 0) {
            const bool closed = sleepCoverClosed();
            if (closed && !coverWasClosed_) {
                if (solitaire::verbose()) std::fprintf(stderr, "sleep cover: closed\n");
                powerPressed_ = true;
            }
            coverWasClosed_ = closed;
        }
        if (poseChange_) lastActivity_ = std::chrono::steady_clock::now();  // turning it is using it
        if (powerPressed_ || poseChange_) return std::nullopt;
        if (rc == 0 && slice < remaining) continue;  // just a power-check wake-up
        if (rc <= 0) return std::nullopt;  // timeout, or EINTR (SIGTERM path)
        for (nfds_t k = 1; k < count; ++k) {
            if (!(pfds[k].revents & POLLIN)) continue;
            if (pfds[k].fd == gyroFd_) drainGyro();
            else drainPowerKeys(pfds[k].fd);
        }
        if (powerPressed_ || poseChange_) return std::nullopt;
        if (!(pfds[0].revents & POLLIN)) continue;

        input_event ev[32];
        ssize_t n = read(fd_, ev, sizeof ev);
        if (n <= 0) return std::nullopt;
        lastActivity_ = std::chrono::steady_clock::now();

        for (size_t k = 0; k < static_cast<size_t>(n) / sizeof(input_event); ++k) {
            const input_event& e = ev[k];
            if (e.type == EV_ABS) {
                if (multiTouch_) {
                    switch (e.code) {
                        case ABS_MT_SLOT:
                            currentSlot_ = std::clamp(static_cast<int>(e.value), 0,
                                                       static_cast<int>(slots_.size()) - 1);
                            break;
                        case ABS_MT_TRACKING_ID:
                            slots_[currentSlot_].trackingId = e.value;  // < 0 means lifted
                            break;
                        case ABS_MT_POSITION_X: slots_[currentSlot_].rawX = e.value; break;
                        case ABS_MT_POSITION_Y: slots_[currentSlot_].rawY = e.value; break;
                        default: break;
                    }
                } else {
                    switch (e.code) {
                        case ABS_X: slots_[0].rawX = e.value; break;
                        case ABS_Y: slots_[0].rawY = e.value; break;
                        default: break;
                    }
                }
            } else if (e.type == EV_KEY && e.code == KEY_POWER && e.value == 1) {
                powerPressed_ = true;  // in case the power button shares the touch device
                return std::nullopt;
            } else if (e.type == EV_KEY && e.code == BTN_TOUCH && !multiTouch_) {
                slots_[0].trackingId = (e.value != 0) ? 0 : -1;
            } else if (e.type == EV_SYN && e.code == SYN_REPORT) {
                std::vector<core::TouchPoint> points;
                for (size_t s = 0; s < slots_.size(); ++s) {
                    if (slots_[s].trackingId < 0) continue;
                    auto [px, py] = toDisplay(slots_[s].rawX, slots_[s].rawY);
                    points.push_back({static_cast<int>(s), px, py});
                }

                auto result = gestureRecognizer_.feed(points, nowMs());
                if (!result) continue;

                if (auto* tap = std::get_if<core::GestureTap>(&*result)) {
                    if (debug_)
                        std::fprintf(stderr, "tap raw=(%d,%d) -> (%d,%d) longPress=%d\n",
                                     slots_[0].rawX, slots_[0].rawY, tap->x, tap->y, tap->longPress);
                    return Tap{tap->x, tap->y, tap->longPress};
                }
                auto* gesture = std::get_if<core::GestureEvent>(&*result);
                if (debug_)
                    std::fprintf(stderr, "gesture kind=%d zoomDelta=%d d=(%d,%d)\n",
                                 static_cast<int>(gesture->kind), gesture->zoomDelta,
                                 gesture->dxPx, gesture->dyPx);
                return *gesture;
            }
        }
    }
}

}  // namespace solitaire
