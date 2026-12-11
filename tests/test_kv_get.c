// test each input for proper error returning.
#include "kv.h"
#include "unity/unity.h"
#include <stddef.h>

void test_kv_get(void) {
  // test guard clause
  TEST_ASSERT_NULL(kv_get(NULL, ""));

  kv_t *test_table = kv_init(8);

  TEST_ASSERT_NULL(kv_get(test_table, NULL));
  TEST_ASSERT_EQUAL_UINT64(8, test_table->capacity);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->tombstone_count);

  // test empty table
  TEST_ASSERT_NULL(kv_get(test_table, ""));
  TEST_ASSERT_EQUAL_UINT64(8, test_table->capacity);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->tombstone_count);

  // test empty string key
  kv_put(test_table, "", "This actually has a value now");
  TEST_ASSERT_EQUAL_UINT64(8, test_table->capacity);
  TEST_ASSERT_EQUAL_UINT64(1, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->tombstone_count);

  TEST_ASSERT_EQUAL_STRING("This actually has a value now",
                           kv_get(test_table, ""));
  TEST_ASSERT_EQUAL_UINT64(8, test_table->capacity);
  TEST_ASSERT_EQUAL_UINT64(1, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->tombstone_count);

  // test tombstones, insert keys with matching hashes
  kv_put(test_table, "ab", "A_value");
  kv_put(test_table, "bA", "B_value");
  kv_put(test_table, "c ", "C_value");
  kv_delete(test_table, "ab");
  kv_delete(test_table, "bA");
  TEST_ASSERT_EQUAL_UINT64(8, test_table->capacity);
  TEST_ASSERT_EQUAL_UINT64(2, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(2, test_table->tombstone_count);

  TEST_ASSERT_EQUAL_STRING("C_value", kv_get(test_table, "c "));
  TEST_ASSERT_EQUAL_UINT64(8, test_table->capacity);
  TEST_ASSERT_EQUAL_UINT64(2, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(2, test_table->tombstone_count);

  TEST_ASSERT_NULL(kv_get(test_table, "ab"));
  TEST_ASSERT_EQUAL_UINT64(8, test_table->capacity);
  TEST_ASSERT_EQUAL_UINT64(2, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(2, test_table->tombstone_count);

  TEST_ASSERT_NULL(kv_get(test_table, "bA"));
  TEST_ASSERT_EQUAL_UINT64(8, test_table->capacity);
  TEST_ASSERT_EQUAL_UINT64(2, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(2, test_table->tombstone_count);

  // The following is to fill the table without triggering a resize
  kv_delete(test_table, "c ");
  kv_delete(test_table, "");

  char *tombstone_ptr = NULL;
  for (size_t i = 0; i < test_table->capacity; i++) {
    if (test_table->entries[i].key != NULL) {
      tombstone_ptr = test_table->entries[i].key;
      break;
    }
  }

  TEST_ASSERT_NOT_NULL(tombstone_ptr);

  for (size_t i = 0; i < test_table->capacity; i++) {
    if (!test_table->entries[i].key) {
      test_table->entries[i].key = tombstone_ptr;
      test_table->entries[i].value = NULL;
    }
  }
  test_table->tombstone_count = 8;

  TEST_ASSERT_NULL(kv_get(test_table, "invalid key"));

  // set to zero so that the following put commands don't trigger a resize
  test_table->tombstone_count = 2;

  kv_put(test_table, "B", "N/A");
  kv_put(test_table, "cC", "None");

  TEST_ASSERT_EQUAL_STRING("N/A", kv_get(test_table, "B"));
  TEST_ASSERT_EQUAL_STRING("None", kv_get(test_table, "cC"));

  kv_delete(test_table, "B");

  TEST_ASSERT_EQUAL_STRING("None", kv_get(test_table, "cC"));

  kv_free(test_table);
}
