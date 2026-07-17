#include <unity.h>
#include "../../src/power.h"

void setUp() {}
void tearDown() {}

void test_vbat_from_mv() {
  // 2x equal-resistor divider: ADC node = VBAT/2, analogReadMilliVolts gives mV
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 3.92f, vbatFromMilliVolts(1960));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f,  vbatFromMilliVolts(0));
}

void test_sleep_backoff() {
  TEST_ASSERT_EQUAL_UINT32(6UL * 3600UL,       sleepSecondsFor(3.9f, 6));  // normal
  TEST_ASSERT_EQUAL_UINT32(4UL * 6UL * 3600UL, sleepSecondsFor(3.2f, 6));  // critical: x4
  TEST_ASSERT_EQUAL_UINT32(6UL * 3600UL,       sleepSecondsFor(0.0f, 6));  // divider unplugged: normal
  TEST_ASSERT_EQUAL_UINT32(1UL * 3600UL,       sleepSecondsFor(4.1f, 1));  // configurable cadence
}

void test_wake_reason() {
  TEST_ASSERT_EQUAL_STRING("timer",       wakeReasonFor(3.9f));
  TEST_ASSERT_EQUAL_STRING("low_battery", wakeReasonFor(3.2f));
  TEST_ASSERT_EQUAL_STRING("timer",       wakeReasonFor(0.0f));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_vbat_from_mv);
  RUN_TEST(test_sleep_backoff);
  RUN_TEST(test_wake_reason);
  return UNITY_END();
}
