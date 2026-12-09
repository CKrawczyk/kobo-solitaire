#include "doctest/doctest.h"

#include "platform/kobo/power_irq.h"

using solitaire::scanPowerIrqs;

TEST_CASE("power key interrupt: found, summed across CPUs, other lines ignored") {
    const char* sample =
        "           CPU0       CPU1\n"
        " 29:      48211      10223     GICv2  30 Level     arch_timer\n"
        " 45:          7          2   mt-eint  11 Edge      bd71828-pwrkey\n"
        " 46:        301          0   mt-eint  12 Edge      gpio-keys\n"
        " 60:       9150          0     GICv2 168 Level     Elan Touchscreen\n"
        " 70:         40          0  bd71828-irq  5 Edge    bd71828-charger\n"
        "IPI0:     1234       5678       Rescheduling interrupts\n"
        "Err:          0\n";
    auto r = scanPowerIrqs(sample);
    CHECK(r.count == 9);
    REQUIRE(r.lines.size() == 1);
    CHECK(r.lines[0].find("bd71828-pwrkey") != std::string::npos);
}

TEST_CASE("power key interrupt: other spellings, several lines, none at all") {
    CHECK(scanPowerIrqs(" 12:  3  PMIC  4 Edge  PWRON\n").count == 3);
    CHECK(scanPowerIrqs(" 12:  3 0  gpio  4 Edge  Power Key\n 13: 2 1 gpio 5 Edge power_key\n").count == 6);
    CHECK(scanPowerIrqs(" 12:  3  gpio  4 Edge  gpio-keys\n").count == -1);  // page buttons/cover only
    CHECK(scanPowerIrqs("").count == -1);
}
