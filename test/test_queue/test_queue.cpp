#include <unity.h>
#include <string.h>
#include "../../src/offline_queue.h"

void setUp() {}
void tearDown() {}

void test_zero_padded_name() {
  char n[QNAME_LEN];
  qNameFor(n, 148);
  TEST_ASSERT_EQUAL_STRING("/q_00000148.json", n);
}

void test_lexicographic_order_is_chronological() {
  char a[QNAME_LEN], b[QNAME_LEN];
  qNameFor(a, 99); qNameFor(b, 100);
  TEST_ASSERT_TRUE(strcmp(a, b) < 0);     // 99 sorts before 100
  qNameFor(a, 9999999); qNameFor(b, 10000000);
  TEST_ASSERT_TRUE(strcmp(a, b) < 0);
}

void test_is_queue_file() {
  TEST_ASSERT_TRUE(qIsQueueFile("/q_00000001.json"));
  TEST_ASSERT_FALSE(qIsQueueFile("/last_round.json"));
  TEST_ASSERT_FALSE(qIsQueueFile("/index.html"));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_zero_padded_name);
  RUN_TEST(test_lexicographic_order_is_chronological);
  RUN_TEST(test_is_queue_file);
  return UNITY_END();
}
