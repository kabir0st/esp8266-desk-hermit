#include <unity.h>
#include "../../src/pomodoro.cpp"

static const uint32_t MIN = 60000;
static FocusSession s;

void setUp() {}
void tearDown() {}

void test_ready_shows_full_length() {
  Pomodoro p;
  TEST_ASSERT_EQUAL(READY, p.run());
  TEST_ASSERT_EQUAL_UINT32(25 * MIN, p.left(123));
  p.minutes[FOCUS] = 50;
  TEST_ASSERT_EQUAL_UINT32(50 * MIN, p.left(123));
}

void test_length_change_does_not_touch_a_running_phase() {
  Pomodoro p;
  p.start(0);
  p.minutes[FOCUS] = 50;
  TEST_ASSERT_EQUAL_UINT32(25 * MIN, p.total());
  TEST_ASSERT_EQUAL_UINT32(24 * MIN, p.left(MIN));
}

void test_pause_holds_time_and_keeps_first_start() {
  Pomodoro p;
  p.start(1000);
  p.pause(1000 + 5 * MIN);
  TEST_ASSERT_EQUAL_UINT32(20 * MIN, p.left(1000 + 60 * MIN));
  p.start(1000 + 60 * MIN);
  TEST_ASSERT_EQUAL_UINT32(1000, p.started());
  TEST_ASSERT_FALSE(p.tick(1000 + 79 * MIN, s));
  TEST_ASSERT_TRUE(p.tick(1000 + 80 * MIN, s));
  TEST_ASSERT_EQUAL_UINT32(1000, s.startedMs);
  TEST_ASSERT_EQUAL(25, s.minutes);
}

void test_full_set() {
  Pomodoro p;
  uint32_t t = 0;
  p.start(t);
  for (int i = 1; i <= 4; i++) {
    t += 25 * MIN;
    TEST_ASSERT_FALSE(p.tick(t - 1, s));
    TEST_ASSERT_TRUE(p.tick(t, s));
    TEST_ASSERT_EQUAL(i, p.done());
    TEST_ASSERT_EQUAL(i == 4 ? LONG_BREAK : BREAK, p.phase());
    TEST_ASSERT_EQUAL(RUNNING, p.run());
    t += (i == 4 ? 15 : 5) * MIN;
    TEST_ASSERT_FALSE(p.tick(t, s));
    TEST_ASSERT_EQUAL(FOCUS, p.phase());
  }
  // Waits for you after the long break.
  TEST_ASSERT_EQUAL(READY, p.run());
  TEST_ASSERT_EQUAL(0, p.done());
}

void test_late_tick_loses_no_time() {
  Pomodoro p;
  p.start(0);
  TEST_ASSERT_TRUE(p.tick(25 * MIN + 3000, s));
  TEST_ASSERT_EQUAL_UINT32(5 * MIN - 3000, p.left(25 * MIN + 3000));
}

void test_skip() {
  Pomodoro p;
  p.start(0);
  p.skip(MIN);
  TEST_ASSERT_EQUAL(BREAK, p.phase());
  TEST_ASSERT_EQUAL(RUNNING, p.run());
  TEST_ASSERT_EQUAL(0, p.done());
  p.pause(2 * MIN);
  p.skip(2 * MIN);
  TEST_ASSERT_EQUAL(FOCUS, p.phase());
  TEST_ASSERT_EQUAL(READY, p.run());
}

void test_reset_then_start_over() {
  Pomodoro p;
  p.start(0);
  p.tick(25 * MIN, s);
  p.reset();
  TEST_ASSERT_EQUAL(BREAK, p.phase());
  TEST_ASSERT_EQUAL(READY, p.run());
  TEST_ASSERT_EQUAL(1, p.done());
  p.reset();
  TEST_ASSERT_EQUAL(FOCUS, p.phase());
  TEST_ASSERT_EQUAL(0, p.done());
}

void test_new_day_leaves_a_running_timer_alone() {
  Pomodoro p;
  p.start(0);
  p.tick(25 * MIN, s);
  p.newDay();
  TEST_ASSERT_EQUAL(1, p.done());
  p.reset();
  p.newDay();
  TEST_ASSERT_EQUAL(0, p.done());
  TEST_ASSERT_EQUAL(FOCUS, p.phase());
}

void test_millis_overflow() {
  Pomodoro p;
  uint32_t t = 0xFFFFFFFFu - MIN;
  p.start(t);
  TEST_ASSERT_EQUAL_UINT32(23 * MIN, p.left(t + 2 * MIN));
  TEST_ASSERT_FALSE(p.tick(t + 24 * MIN, s));
  TEST_ASSERT_TRUE(p.tick(t + 25 * MIN, s));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_ready_shows_full_length);
  RUN_TEST(test_length_change_does_not_touch_a_running_phase);
  RUN_TEST(test_pause_holds_time_and_keeps_first_start);
  RUN_TEST(test_full_set);
  RUN_TEST(test_late_tick_loses_no_time);
  RUN_TEST(test_skip);
  RUN_TEST(test_reset_then_start_over);
  RUN_TEST(test_new_day_leaves_a_running_timer_alone);
  RUN_TEST(test_millis_overflow);
  return UNITY_END();
}
