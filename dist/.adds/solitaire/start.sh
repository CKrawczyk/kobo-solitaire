#!/bin/sh
# Launch wrapper, started from NickelMenu (or KFMon, see extras/kfmon).
# stderr goes to crash.log (truncated each run) for field debugging.
cd /mnt/onboard/.adds/solitaire || exit 1

# Touch-panel orientation. The touch panel is mounted rotated relative to the screen on most
# Kobos. The game reads the right orientation for your model from FBInk's device data
# (Libra Colour: swap the axes, then mirror Y). Only if taps land in the wrong place, override
# it here (1 = on, 0 = off). With SOLITAIRE_DEBUG on (below), crash.log shows what was used and every tap:
# export SOLITAIRE_TOUCH_SWAP_XY=1
# export SOLITAIRE_TOUCH_MIRROR_X=0
# export SOLITAIRE_TOUCH_MIRROR_Y=1
# Only problems are written to crash.log (it starts afresh each time). For troubleshooting, log
# details too (input devices, taps, the tilt sensor):
# export SOLITAIRE_DEBUG=1
# The game turns with the reader, using its tilt sensor: portrait either way up, and TriPeaks in
# landscape either way round. If TriPeaks comes out upside down (another model), turn the two
# landscape ways round:
# export SOLITAIRE_LANDSCAPE_SWAP=1
# To keep the screen fixed the way it starts instead:
# export SOLITAIRE_GYRO=0
# After a long game, Exit presses the page-turn buttons once each (forward, then back) for Kobo's
# reader to see when it resumes, so it doesn't go straight to sleep. To stop that:
# export SOLITAIRE_KEEP_AWAKE=0
# Pressing the power button always saves the game and exits, whatever these settings are.
# export SOLITAIRE_IDLE_EXIT_SEC=300   # auto-exit after N seconds idle, 0 disables (overrides the setting)
# Power test: leave a game alone for 30 minutes and it logs, every 30 seconds, what wakes the
# processor and the battery's current draw to power-log.csv (next to this file), with the tilt
# sensor sampling as usual, then slowly, then off (10 minutes each; no idle exit meanwhile).
# export SOLITAIRE_POWER_TEST=1
# export SOLITAIRE_POWER_TEST_MIN=10

# Nickel keeps running in the background otherwise (we only take over touch
# input, not the screen): it periodically repaints its own UI (e.g. the
# status-bar clock) over ours. Freeze it for the duration -- the standard
# Kobo homebrew pattern. Nickel does NOT repaint on SIGCONT; the app
# snapshots the framebuffer at startup and restores it right before exiting,
# so the screen Nickel left behind is back in place by the time it resumes.
# NOTE: while frozen, Nickel can't react to the power button or its own
# inactivity timer, so the app auto-exits when idle (5 min unless changed in Settings) to
# hand control back before anything forces a hard power-off.
#
# Since FW 4.28 Kobo also runs "sickel", a watchdog that powers the device
# off/reboots it when nickel stops responding -- which a frozen nickel does,
# no matter how actively the user is using the app. Freeze it first so it
# never sees nickel unresponsive; thaw it last, after nickel is live again.
# Give Nickel a beat to finish repainting after the NickelMenu popup closes;
# freezing it mid-repaint would make the app snapshot (and later restore) a
# screen with the menu still open.
sleep 1

SICKEL_PID=$(pidof sickel)
[ -n "$SICKEL_PID" ] && kill -STOP "$SICKEL_PID"
NICKEL_PID=$(pidof nickel)
[ -n "$NICKEL_PID" ] && kill -STOP "$NICKEL_PID"

./solitaire 2> crash.log

[ -n "$NICKEL_PID" ] && kill -CONT "$NICKEL_PID"
[ -n "$SICKEL_PID" ] && kill -CONT "$SICKEL_PID"
exit 0
