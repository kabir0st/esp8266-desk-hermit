#include <unity.h>
#include <string>
#include "../../src/schedule.cpp"

static const int MON = 0, TUE = 1, SAT = 5, SUN = 6;
static Schedule s;
static Slot slots[Schedule::MOST];

static int at(int hour, int minute = 0) { return hour * 60 + minute; }

static std::string line(int start, int end, int days, const char* name) {
  return std::to_string(start) + "\t" + std::to_string(end) + "\t" + std::to_string(days) + "\t0\t" + name + "\n";
}

static void use(const std::string& text) { TEST_ASSERT_NULL(scheduleParse(text.c_str(), s)); }

void setUp() {}
void tearDown() {}

void test_reads_activities() {
  use("1020\t1080\t127\t2\tWorkout\n660\t720\t31\t0\tCook lunch\n");
  TEST_ASSERT_EQUAL(2, s.count);
  TEST_ASSERT_EQUAL(at(17), s.list[0].start);
  TEST_ASSERT_EQUAL(at(18), s.list[0].end);
  TEST_ASSERT_EQUAL(127, s.list[0].days);
  TEST_ASSERT_EQUAL(2, s.list[0].color);
  TEST_ASSERT_EQUAL_STRING("Workout", s.list[0].name);
  TEST_ASSERT_EQUAL_STRING("Cook lunch", s.list[1].name);
  use("");
  TEST_ASSERT_EQUAL(0, s.count);
}

void test_cleans_names() {
  use(line(600, 660, 1, "  Tea\tand\x01 cake \r"));
  TEST_ASSERT_EQUAL_STRING("Tea and  cake", s.list[0].name);
  // 47 letters and then one of two bytes, which does not fit in 48.
  std::string most(47, 'a');
  use(line(600, 660, 1, (most + "\xC3\xA5").c_str()));
  TEST_ASSERT_EQUAL_STRING(most.c_str(), s.list[0].name);
  use(line(600, 660, 1, (most.substr(1) + "\xC3\xA5").c_str()));
  TEST_ASSERT_EQUAL_STRING((most.substr(1) + "\xC3\xA5").c_str(), s.list[0].name);
}

void test_refuses_what_makes_no_sense() {
  const std::string bad[] = {
    "hello", "600", "600\t660\t1\t0", "-5\t660\t1\t0\tA\n", "600\t1440\t1\t0\tA\n", "600\t660\t128\t0\tA\n", "600\t660\t1\t4\tA\n",
    line(600, 660, 1, " "), line(600, 660, 0, "A"),
    line(600, 600, 1, "A"), line(600, 604, 1, "A"),
    line(at(11), at(0), 1, "A"),  // 11 to 12, with the wrong 12
  };
  for (const std::string& text : bad) TEST_ASSERT_NOT_NULL_MESSAGE(scheduleParse(text.c_str(), s), text.c_str());
  // Keeps what came before the problem.
  TEST_ASSERT_NOT_NULL(scheduleParse((line(600, 660, 1, "A") + "junk").c_str(), s));
  TEST_ASSERT_EQUAL(1, s.count);
}

void test_has_room_for_twelve() {
  std::string text;
  for (int i = 0; i < 12; i++) text += line(i * 60, i * 60 + 60, 127, "A");
  use(text);
  TEST_ASSERT_EQUAL(12, s.count);
  TEST_ASSERT_EQUAL(12, scheduleAhead(s, MON, 0, slots));
  TEST_ASSERT_NOT_NULL(scheduleParse((text + line(900, 960, 127, "A")).c_str(), s));
  TEST_ASSERT_EQUAL(12, s.count);
}

void test_shows_the_next_twelve_hours() {
  use(line(at(17), at(18), 127, "Workout"));
  TEST_ASSERT_EQUAL(0, scheduleAhead(s, MON, at(5), slots));
  TEST_ASSERT_EQUAL(1, scheduleAhead(s, MON, at(5, 1), slots));
  TEST_ASSERT_EQUAL(1, scheduleAhead(s, MON, at(17, 59), slots));
  TEST_ASSERT_EQUAL(0, scheduleAhead(s, MON, at(18), slots));
}

void test_only_on_its_days() {
  use(line(at(17), at(18), 1 << MON, "Workout"));
  TEST_ASSERT_EQUAL(1, scheduleAhead(s, MON, at(16), slots));
  TEST_ASSERT_EQUAL(0, scheduleAhead(s, TUE, at(16), slots));
}

void test_across_midnight() {
  use(line(at(23), at(7), 1 << SUN, "Sleep"));
  TEST_ASSERT_EQUAL(1, scheduleAhead(s, SUN, at(22), slots));
  TEST_ASSERT_EQUAL(at(23), slots[0].start);
  TEST_ASSERT_EQUAL(at(31), slots[0].end);
  // The week starts again on Monday, but this still belongs to Sunday.
  TEST_ASSERT_EQUAL(1, scheduleAhead(s, MON, at(6), slots));
  TEST_ASSERT_EQUAL(at(-1), slots[0].start);
  TEST_ASSERT_EQUAL(at(7), slots[0].end);
  TEST_ASSERT_EQUAL(0, scheduleAhead(s, MON, at(22), slots));
}

void test_tomorrow_morning() {
  use(line(at(6), at(7), 1 << SUN, "Run"));
  TEST_ASSERT_EQUAL(1, scheduleAhead(s, SAT, at(20), slots));
  TEST_ASSERT_EQUAL(at(30), slots[0].start);
}

void test_names_the_current_or_next() {
  use(line(at(19), at(20), 127, "Cook") + line(at(9), at(17), 127, "Work") + line(at(12), at(13), 127, "Lunch"));
  struct { int minute; const char* name; } expected[] = {
    {at(8), "Work"}, {at(9), "Work"}, {at(12), "Lunch"}, {at(13), "Work"}, {at(17), "Cook"}, {at(19, 30), "Cook"},
  };
  for (auto& e : expected) {
    int n = scheduleAhead(s, MON, e.minute, slots);
    for (int i = 1; i < n; i++) TEST_ASSERT_TRUE(slots[i - 1].start <= slots[i].start);
    TEST_ASSERT_EQUAL_STRING(e.name, scheduleShown(slots, n, e.minute)->what->name);
  }
  use("");
  TEST_ASSERT_NULL(scheduleShown(slots, scheduleAhead(s, MON, at(8), slots), at(8)));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_reads_activities);
  RUN_TEST(test_cleans_names);
  RUN_TEST(test_refuses_what_makes_no_sense);
  RUN_TEST(test_has_room_for_twelve);
  RUN_TEST(test_shows_the_next_twelve_hours);
  RUN_TEST(test_only_on_its_days);
  RUN_TEST(test_across_midnight);
  RUN_TEST(test_tomorrow_morning);
  RUN_TEST(test_names_the_current_or_next);
  return UNITY_END();
}
