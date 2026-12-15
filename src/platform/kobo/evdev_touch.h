#pragma once
#include <chrono>
#include <string>
#include <vector>

#include "core/gesture_recognizer.h"
#include "platform/input.h"
#include "platform/renderer.h"
#include "platform/tilt_tracker.h"

namespace solitaire {

// Raw evdev multitouch (type B, with type A/BTN_TOUCH fallback) on
// /dev/input/event*. Tracks every active contact (up to two) across calls and
// classifies them via a shared core::GestureRecognizer into a completed Tap or
// a mid-gesture pinch/drag step (docs/contracts/platform-abstraction.md,
// specs/005-board-zoom-pan/contracts/gesture-recognizer.md).
//
// Panel-to-display mapping differs per Kobo model. The defaults come from FBInk's per-device
// data; env vars override them in the field without a rebuild (1 = on, 0 = off):
//   SOLITAIRE_TOUCH_SWAP_XY=1   swap raw x/y first
//   SOLITAIRE_TOUCH_MIRROR_X=1  mirror x after swap
//   SOLITAIRE_TOUCH_MIRROR_Y=1  mirror y after swap
//   SOLITAIRE_DEBUG=1           log device details and raw+mapped taps to stderr (-> crash.log)
class EvdevTouch : public TouchInput {
public:
    ~EvdevTouch() override;

    // swap/mirror: this model's panel orientation (from FBInk); SOLITAIRE_TOUCH_* env vars, when
    // set (to 1 or 0), override each one.
    bool init(const DisplayInfo& display, bool swapXY, bool mirrorX, bool mirrorY);
    std::optional<std::variant<Tap, core::GestureEvent>> waitForEvent(int timeoutMs) override;

    // Timestamp of the most recent raw input activity, even if it never
    // formed a complete tap (a stray touch, a drag, sensor noise while
    // resting a finger). Idle-exit uses this so any touch counts, not just
    // ones that land as a clean down+up cycle.
    std::chrono::steady_clock::time_point lastActivity() const { return lastActivity_; }

    // True once the power button has been pressed or the sleep cover closed. The app treats it as
    // "save and exit"; Kobo's reader then acts on the same press/close itself (goes to sleep).
    bool powerPressed() const { return powerPressed_; }

    // The reader's tilt sensor ("kx122-accel" on the Libra Colour), read alongside the touch panel.
    // Returns the new pose (rotation number, see region_copy.h) once each time it changes.
    std::optional<int> takePoseChange();
    // How the game started (as Kobo's reader was showing its screen), for the tilt sensor's sense.
    void setStartedUpsideDown(bool upsideDown);
    // Whether to follow the tilt sensor at all. Off: it isn't read, and if the game switched it
    // on, it's switched off again (saves a little power). Cheap to call when nothing changes.
    void setTiltEnabled(bool on);
    // The tilt sensor's sysfs directory ("" if none), and its sampling interval ("delay", in the
    // driver's units), for the power test. The original interval is put back on exit.
    const std::string& sensorDir() const { return gyroSysfs_; }
    long sensorDelay() const;
    bool setSensorDelay(long value);
    // Map taps for a picture shown at rotation `r` (see region_copy.h) on the panel.
    void setRotation(int r) { rotation_ = r & 3; }

private:
    // How long after the last touch (or turn) the checks stay frequent (see waitForEvent).
    static constexpr int kBusySeconds = 30;

    // One tracked contact slot (MT-B ABS_MT_SLOT index, or 0 for the type-A/BTN_TOUCH fallback).
    struct Slot {
        int trackingId = -1;  // -1 == not currently down
        int rawX = 0, rawY = 0;
    };

    std::pair<int, int> toDisplay(int rawX, int rawY) const;

    void openPowerKeys();
    void initPowerIrq();
    void openSleepCover();
    void openGyro();
    void drainGyro();
    void sampleAxes();  // accelerometer axes, read directly (EVIOCGABS and sysfs)
    void sampleSysfs();
    std::string readSysfs(const char* file) const;   // a file in the sensor's sysfs directory
    bool writeSysfs(const char* file, const char* value) const;
    void orientationFromAxes(int x, int y, int z);
    bool sleepCoverClosed() const;  // current state, read with EVIOCGKEY (works on a grabbed device)
    bool powerIrqFired();  // true if the power key's interrupt count went up
    void drainPowerKeys(int fd);

    int fd_ = -1;
    int gyroFd_ = -1;
    int rotation_ = 0;
    std::optional<int> poseChange_;
    bool gyroSwap_ = false;
    bool gyroAbs_ = false;          // the sensor reports raw axes (ABS_X/Y/Z)
    TiltTracker tilt_;
    int gyroLogged_ = 0;
    std::string gyroSysfs_;        // e.g. /sys/class/input/event2/device/
    bool restoreEnable_ = false;   // we switched the sensor on; switch it off again on exit
    bool tiltOn_ = true;           // setTiltEnabled
    long originalDelay_ = -1;      // setSensorDelay changed it from this; put back on exit
    int sysfsLogged_ = 0;  // SOLITAIRE_GYRO_SWAP=1: the two portrait codes the other way round
    std::vector<int> keyFds_;  // input devices that report KEY_POWER (not grabbed)
    bool powerPressed_ = false;
    long long powerIrqCount_ = -1;  // -1: no power key interrupt found in /proc/interrupts
    int coverFd_ = -1;              // input device reporting the sleep cover, if any
    bool coverWasClosed_ = false;   // state at the last check (only a close counts)
    int rawMinX_ = 0, rawMaxX_ = 0, rawMinY_ = 0, rawMaxY_ = 0;
    int viewW_ = 0, viewH_ = 0;
    bool swapXY_ = false, mirrorX_ = false, mirrorY_ = false, debug_ = false;
    bool multiTouch_ = false;
    std::chrono::steady_clock::time_point lastActivity_ = std::chrono::steady_clock::now();

    std::vector<Slot> slots_;  // sized to the device's reported slot count (MT-B), or 1 (type A)
    int currentSlot_ = 0;      // slot index ABS_MT_* events currently apply to
    core::GestureRecognizer gestureRecognizer_;
};

}  // namespace solitaire
