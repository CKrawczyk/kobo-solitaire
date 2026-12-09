#include "doctest/doctest.h"

#include "platform/tilt_tracker.h"

using solitaire::TiltTracker;

TEST_CASE("tilt: portrait poses, learnt from the first clear reading") {
    TiltTracker t(false);
    CHECK(!t.feed(10, 5, 1000));  // flat on a table: nothing
    CHECK(!t.calibrated());
    auto a = t.feed(-533, -13070, -10862);  // the Libra Colour held upright (from its log)
    REQUIRE(a);
    CHECK(*a == 0);
    CHECK(t.calibrated());
    CHECK(!t.feed(-500, -13000, -10000));  // no change: nothing reported
    auto b = t.feed(5159, 12032, -8814);    // turned upside down (from the log)
    REQUIRE(b);
    CHECK(*b == 2);
    CHECK(!t.feed(6000, 7000, 0));          // ambiguous diagonal: ignored
    auto c = t.feed(6141, -13259, -12798);  // and back (from the log)
    REQUIRE(c);
    CHECK(*c == 0);
}

TEST_CASE("tilt: started upside down") {
    TiltTracker t(true);
    auto a = t.feed(0, 12000, -9000);  // gravity +y at the start: that's upside down here
    REQUIRE(a);
    CHECK(*a == 2);
    auto b = t.feed(0, -12000, -9000);
    REQUIRE(b);
    CHECK(*b == 0);
}

TEST_CASE("tilt: landscape poses from the short axis") {
    TiltTracker t(false);
    REQUIRE(t.feed(0, -13000, -9000));         // upright: y negative
    auto left = t.feed(13000, 300, -9000);    // +x down: the left edge at the bottom (Libra Colour)
    REQUIRE(left);
    CHECK(*left == 3);
    auto right = t.feed(-13000, 300, -9000);
    REQUIRE(right);
    CHECK(*right == 1);

    TiltTracker swapped(false, true);
    REQUIRE(swapped.feed(0, -13000, -9000));
    auto s = swapped.feed(13000, 0, 0);
    REQUIRE(s);
    CHECK(*s == 1);

    TiltTracker uncalibrated(false);  // straight into landscape: the Libra Colour's signs
    auto u = uncalibrated.feed(13000, 0, -5000);
    REQUIRE(u);
    CHECK(*u == 3);
}
