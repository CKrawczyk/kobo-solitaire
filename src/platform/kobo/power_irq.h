#pragma once
// Power-button detection from /proc/interrupts.
//
// Kobo's reader (Nickel) holds the power button's input device exclusively (EVIOCGRAB), even while
// it is paused for the game, so the game cannot read its key events. Every press still raises the
// power key's hardware interrupt, and the kernel counts those publicly in /proc/interrupts. So the
// game watches that count: when it goes up, the button was pressed. The key event itself stays
// queued for Nickel, which acts on it (goes to sleep) once the game has exited and it resumes.
#include <string>
#include <vector>

namespace solitaire {

struct PowerIrqScan {
    long long count = -1;            // summed over all CPUs and matching lines; -1 = none found
    std::vector<std::string> lines;  // the matching lines (for the log)
};

// Pure parser (unit-tested): sums the counts of the interrupt lines whose name looks like a power
// key ("pwrkey", "pwr_key", "power-key", "powerkey", "pwron", "power key"), case-insensitively.
PowerIrqScan scanPowerIrqs(const std::string& procInterrupts);

// Reads /proc/interrupts; returns an empty string if it can't.
std::string readProcInterrupts();

}  // namespace solitaire
