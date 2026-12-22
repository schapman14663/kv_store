
#include "kv.h"
#include "unity/unity.h"
#include <math.h>
#include <stddef.h>
#include <stdint.h>

void test_kv_init(void) {
  // test capacity == 0 returns NULL
  TEST_ASSERT_NULL(kv_init(0));

  // test overflow guard
  TEST_ASSERT_NULL(kv_init(SIZE_MAX));
  TEST_ASSERT_NULL(kv_init((SIZE_MAX >> 1) + 2));

  // test capacity < minimum_db_capacity returns a minimum_db_capacity database
  size_t below_min_cap[] = {1, 3, 5, 7};
  size_t len_below_min_cap = sizeof(below_min_cap) / sizeof(below_min_cap[0]);

  for (size_t i = 0; i < len_below_min_cap; i++) {
    kv_t *test_table = kv_init(below_min_cap[i]);
    TEST_ASSERT_NOT_NULL(test_table);
    TEST_ASSERT_EQUAL_UINT64(8, test_table->capacity);
    TEST_ASSERT_EQUAL_UINT64(0, test_table->count);
    TEST_ASSERT_EQUAL_UINT64(0, test_table->tombstone_count);
    TEST_ASSERT_NOT_NULL(test_table->entries);
    for (size_t j = 0; j < test_table->capacity; j++) {
      TEST_ASSERT_NULL(test_table->entries[j].key.data);
      TEST_ASSERT_EQUAL_UINT64(0, test_table->entries[j].key.length);
      TEST_ASSERT_NULL(test_table->entries[j].value.data);
      TEST_ASSERT_EQUAL_UINT64(0, test_table->entries[j].value.length);
    }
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
    TEST_ASSERT_NOT_NULL(test_table);
    TEST_ASSERT_EQUAL_UINT64(cap, test_table->capacity);
    TEST_ASSERT_EQUAL_UINT64(0, test_table->count);
    TEST_ASSERT_EQUAL_UINT64(0, test_table->tombstone_count);
    TEST_ASSERT_NOT_NULL(test_table->entries);
    for (size_t j = 0; j < test_table->capacity; j++) {
      TEST_ASSERT_NULL(test_table->entries[j].key.data);
      TEST_ASSERT_EQUAL_UINT64(0, test_table->entries[j].key.length);
      TEST_ASSERT_NULL(test_table->entries[j].value.data);
      TEST_ASSERT_EQUAL_UINT64(0, test_table->entries[j].value.length);
    }
    kv_free(test_table);
  }

  // test exact powers of 2 to ensure 2^x does not result in capacity 2^(x+1)
  size_t exact_powers[] = {8,       16,      32,      64,     128,     256,
                           1024,    2048,    4096,    8192,   16384,   32768,
                           65536,   131072,  262144,  524288, 1048576, 2097152,
                           4194304, 8388608, 16777216};

  size_t len_exact_powers = sizeof(exact_powers) / sizeof(exact_powers[0]);

  for (size_t i = 0; i < len_exact_powers; i++) {
    kv_t *test_table = kv_init(exact_powers[i]);
    TEST_ASSERT_NOT_NULL(test_table);
    TEST_ASSERT_EQUAL_UINT64(exact_powers[i], test_table->capacity);
    TEST_ASSERT_EQUAL_UINT64(0, test_table->count);
    TEST_ASSERT_EQUAL_UINT64(0, test_table->tombstone_count);
    TEST_ASSERT_NOT_NULL(test_table->entries);
    for (size_t j = 0; j < test_table->capacity; j++) {
      TEST_ASSERT_NULL(test_table->entries[j].key.data);
      TEST_ASSERT_EQUAL_UINT64(0, test_table->entries[j].key.length);
      TEST_ASSERT_NULL(test_table->entries[j].value.data);
      TEST_ASSERT_EQUAL_UINT64(0, test_table->entries[j].value.length);
    }
    kv_free(test_table);
  }
}
