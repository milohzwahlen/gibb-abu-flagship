// Unit tests for the ground station input logic (lib/control/src/ground_controls.h).
// Run on the PC: `pio test -e native`.

#include <unity.h>

#include "ground_controls.h"

using namespace flagship::control;

void setUp() {}
void tearDown() {}

// ---------------------------------------------------------------- Button

static void test_button_reports_press_once() {
    Button b;
    TEST_ASSERT_FALSE(b.pressedEdge(false, 0));
    TEST_ASSERT_TRUE(b.pressedEdge(true, 100));
    TEST_ASSERT_FALSE(b.pressedEdge(true, 110));   // held: no new edge
    TEST_ASSERT_FALSE(b.pressedEdge(false, 300));  // release is not a press
    TEST_ASSERT_TRUE(b.pressedEdge(true, 400));
}

static void test_button_ignores_bounce() {
    Button b;
    TEST_ASSERT_TRUE(b.pressedEdge(true, 100));
    TEST_ASSERT_FALSE(b.pressedEdge(false, 105));  // bounce
    TEST_ASSERT_FALSE(b.pressedEdge(true, 110));   // bounce
    TEST_ASSERT_FALSE(b.pressedEdge(false, 115));
    TEST_ASSERT_FALSE(b.pressedEdge(true, 120));
    TEST_ASSERT_FALSE(b.pressedEdge(true, 200));   // still the same press
}

// ---------------------------------------------------------------- GroundControls

static void press(GroundControls& g, bool stab, bool arm, uint32_t& t) {
    g.update(stab, arm, 0, t);
    t += 50;
    g.update(false, false, 0, t);
    t += 50;
}

static void test_starts_disarmed_without_stabilisation() {
    GroundControls g;
    g.update(false, false, 0, 0);
    TEST_ASSERT_FALSE(g.armed());
    TEST_ASSERT_FALSE(g.stabilisation());
    TEST_ASSERT_EQUAL_UINT16(0, g.throttle());
}

static void test_arm_button_toggles() {
    GroundControls g;
    uint32_t t = 0;
    g.update(false, false, 0, t);
    press(g, false, true, t);
    TEST_ASSERT_TRUE(g.armed());
    press(g, false, true, t);
    TEST_ASSERT_FALSE(g.armed());
}

static void test_stab_button_toggles() {
    GroundControls g;
    uint32_t t = 0;
    g.update(false, false, 0, t);
    press(g, true, false, t);
    TEST_ASSERT_TRUE(g.stabilisation());
    press(g, true, false, t);
    TEST_ASSERT_FALSE(g.stabilisation());
}

static void test_throttle_held_at_zero_while_disarmed() {
    GroundControls g(2000);
    g.update(false, false, 1000, 0);
    g.update(false, false, 1000, 1000);  // full stick for 1 s, but disarmed
    TEST_ASSERT_EQUAL_UINT16(0, g.throttle());
}

static void test_throttle_rises_when_armed_and_kill_resets() {
    GroundControls g(2000);
    uint32_t t = 0;
    g.update(false, false, 0, t);
    press(g, false, true, t);  // arm
    g.update(false, false, 0, t);  // stick centred until now
    g.update(false, false, 1000, t + 1000);  // full stick 1 s -> half throttle
    TEST_ASSERT_UINT16_WITHIN(5, 500, g.throttle());
    t += 1100;
    press(g, false, true, t);  // kill
    TEST_ASSERT_FALSE(g.armed());
    TEST_ASSERT_EQUAL_UINT16(0, g.throttle());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_button_reports_press_once);
    RUN_TEST(test_button_ignores_bounce);
    RUN_TEST(test_starts_disarmed_without_stabilisation);
    RUN_TEST(test_arm_button_toggles);
    RUN_TEST(test_stab_button_toggles);
    RUN_TEST(test_throttle_held_at_zero_while_disarmed);
    RUN_TEST(test_throttle_rises_when_armed_and_kill_resets);
    return UNITY_END();
}
