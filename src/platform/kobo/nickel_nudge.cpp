#include "platform/log.h"
#include "platform/kobo/nickel_nudge.h"

#include <cerrno>
#include <cstdio>
#include <cstring>

#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <unistd.h>

namespace solitaire {

namespace {
// Kobo's page-turn buttons (Libra, Libra 2, Libra Colour, Forma, Sage...).
constexpr int kPageBack = 193;     // KEY_F23
constexpr int kPageForward = 194;  // KEY_F24

bool hasKey(int fd, int key) {
    unsigned char bits[(KEY_MAX + 7) / 8] = {};
    if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof bits), bits) < 0) return false;
    return bits[key / 8] & (1u << (key % 8));
}

bool send(int fd, int type, int code, int value) {
    input_event e{};
    gettimeofday(&e.time, nullptr);
    e.type = static_cast<unsigned short>(type);
    e.code = static_cast<unsigned short>(code);
    e.value = value;
    return write(fd, &e, sizeof e) == static_cast<ssize_t>(sizeof e);
}

bool press(int fd, int key) {
    return send(fd, EV_KEY, key, 1) && send(fd, EV_SYN, SYN_REPORT, 0) && send(fd, EV_KEY, key, 0) &&
           send(fd, EV_SYN, SYN_REPORT, 0);
}
}  // namespace

bool nudgeNickelAwake() {
    for (int i = 0; i < 12; ++i) {
        char path[32];
        std::snprintf(path, sizeof path, "/dev/input/event%d", i);
        int fd = open(path, O_WRONLY | O_CLOEXEC);
        if (fd < 0) continue;
        if (!hasKey(fd, kPageForward) || !hasKey(fd, kPageBack)) {
            close(fd);
            continue;
        }
        bool ok = press(fd, kPageForward) && press(fd, kPageBack);
        close(fd);
        if (!ok) std::fprintf(stderr, "keep awake: page buttons on %s: %s\n", path, strerror(errno));
        else if (verbose()) std::fprintf(stderr, "keep awake: page buttons sent on %s\n", path);
        return ok;
    }
    if (solitaire::verbose()) std::fprintf(stderr, "keep awake: no page-turn buttons found\n");
    return false;
}

}  // namespace solitaire
