#include "doctest/doctest.h"

#include "platform/ini_read.h"

using solitaire::iniValue;

TEST_CASE("ini: finds a key in its own section only") {
    const std::string conf =
        "[Reading]\r\nFrontLightLevel=7\r\n\r\n"
        "[PowerOptions]\r\nAutoOffMinutes=60\r\nFrontLightLevel = 42 \r\nFrontLightState=true\r\n"
        "[Other]\nFrontLightLevel=99\n";
    CHECK(iniValue(conf, "PowerOptions", "FrontLightLevel") == "42");
    CHECK(iniValue(conf, "PowerOptions", "FrontLightState") == "true");
    CHECK(iniValue(conf, "Reading", "FrontLightLevel") == "7");
    CHECK(iniValue(conf, "PowerOptions", "Missing") == "");
    CHECK(iniValue(conf, "Nowhere", "FrontLightLevel") == "");
}

TEST_CASE("ini: last line without a newline, and empty text") {
    CHECK(iniValue("[PowerOptions]\nFrontLightLevel=0", "PowerOptions", "FrontLightLevel") == "0");
    CHECK(iniValue("", "PowerOptions", "FrontLightLevel") == "");
}
