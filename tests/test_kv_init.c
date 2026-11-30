
#include "kv.h"
#include "unity/unity.h"
#include <math.h>
#include <stddef.h>

void test_kv_init(void) {
  // test capacity == 0 returns NULL
  TEST_ASSERT_NULL(kv_init(0));

  // test capacity < minimum_db_capacity returns a minimum_db_capacity database
  size_t below_min_cap[] = {1, 3, 5, 7};
  size_t len_below_min_cap = sizeof(below_min_cap) / sizeof(below_min_cap[0]);

  for (size_t i = 0; i < len_below_min_cap; i++) {
    kv_t *test_table = kv_init(below_min_cap[i]);
    TEST_ASSERT_EQUAL_INT(8, test_table->capacity);
    TEST_ASSERT_EQUAL_INT(0, test_table->count);
    TEST_ASSERT_EQUAL_INT(0, test_table->tombstone_count);
    TEST_ASSERT_NOT_NULL(test_table->entries);
    TEST_ASSERT_NULL(test_table->entries[0].key);
    TEST_ASSERT_NULL(test_table->entries[0].value);
    kv_free(test_table);
  }
  // test capacity = value that is not equal to 2^n returns a database with a
  // capacity that is a power of 2
  size_t non_power_of_2[] = {11,    27,    48,     96,    131,   259,
                             564,   1067,  3111,   5000,  10000, 20000,
                             40000, 70000, 140000, 270000};

  size_t len_non_power_of_2 =
      sizeof(non_power_of_2) / sizeof(non_power_of_2[0]);

  for (size_t i = 0; i < len_non_power_of_2; i++) {
    kv_t *test_table = kv_init(non_power_of_2[i]);
    size_t cap = round(pow(2.0, (i + 4)));
    TEST_ASSERT_EQUAL_INT(cap, test_table->capacity);
    TEST_ASSERT_EQUAL_INT(0, test_table->count);
    TEST_ASSERT_EQUAL_INT(0, test_table->tombstone_count);
    TEST_ASSERT_NOT_NULL(test_table->entries);
    TEST_ASSERT_NULL(test_table->entries[0].key);
    TEST_ASSERT_NULL(test_table->entries[0].value);
    kv_free(test_table);
  }
  // test non-int value passing to kv_init
}
