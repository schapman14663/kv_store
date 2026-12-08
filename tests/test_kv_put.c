// test each input for proper error returning.

#include "kv.h"
#include "unity/unity.h"

void test_kv_put() {
  // test invalid inputs
  TEST_ASSERT_EQUAL_INT64(-1, kv_put(NULL, "KEY", "VALUE"));

  kv_t *test_table = kv_init(8);
  TEST_ASSERT_EQUAL_UINT64(-1, kv_put(test_table, NULL, "VALUE"));
  TEST_ASSERT_EQUAL_UINT64(-1, kv_put(test_table, "KEY", NULL));

  // test empty key and empty value
  TEST_ASSERT_EQUAL_INT64(0, kv_put(test_table, "", "TEST_VALUE"));
  TEST_ASSERT_EQUAL_INT64(1, test_table->count);
  TEST_ASSERT_EQUAL_INT64(0, test_table->tombstone_count);
  TEST_ASSERT_EQUAL_INT64(0, kv_put(test_table, "TEST_KEY", ""));
  TEST_ASSERT_EQUAL_INT64(2, test_table->count);
  TEST_ASSERT_EQUAL_INT64(0, test_table->tombstone_count);

  kv_free(test_table);
}
