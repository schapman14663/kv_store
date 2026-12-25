// test each input for proper error returning.
#include "helper_funcs.h"
#include "kv.h"
#include "test_kv.h"
#include "unity/unity.h"
#include <stddef.h>

void test_kv_get(void) {
  // test guard clause
  TEST_ASSERT_NULL(kv_get(NULL, "").data);
  TEST_ASSERT_EQUAL_UINT64(0, kv_get(NULL, "").length);

  kv_t *test_table = kv_init(8);

  TEST_ASSERT_NULL(kv_get(test_table, NULL).data);
  TEST_ASSERT_EQUAL_UINT64(0, kv_get(test_table, NULL).length);
  TEST_ASSERT_EQUAL_UINT64(8, test_table->capacity);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->tombstone_count);

  // test empty table
  TEST_ASSERT_NULL(kv_get(test_table, "").data);
  TEST_ASSERT_EQUAL_UINT64(0, kv_get(test_table, "").length);
  TEST_ASSERT_EQUAL_UINT64(8, test_table->capacity);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->tombstone_count);

  // test empty string key
  kv_put(test_table, "", "This actually has a value now");
  TEST_ASSERT_EQUAL_UINT64(8, test_table->capacity);
  TEST_ASSERT_EQUAL_UINT64(1, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->tombstone_count);

  assert_slice_eq("This actually has a value now", kv_get(test_table, ""));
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

  assert_slice_eq("C_value", kv_get(test_table, "c "));
  TEST_ASSERT_EQUAL_UINT64(8, test_table->capacity);
  TEST_ASSERT_EQUAL_UINT64(2, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(2, test_table->tombstone_count);

  TEST_ASSERT_NULL(kv_get(test_table, "ab").data);
  TEST_ASSERT_EQUAL_UINT64(0, kv_get(test_table, "ab").length);
  TEST_ASSERT_EQUAL_UINT64(8, test_table->capacity);
  TEST_ASSERT_EQUAL_UINT64(2, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(2, test_table->tombstone_count);

  TEST_ASSERT_NULL(kv_get(test_table, "bA").data);
  TEST_ASSERT_EQUAL_UINT64(0, kv_get(test_table, "bA").length);
  TEST_ASSERT_EQUAL_UINT64(8, test_table->capacity);
  TEST_ASSERT_EQUAL_UINT64(2, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(2, test_table->tombstone_count);

  // The following is to fill the table without triggering a resize
  kv_delete(test_table, "c ");
  kv_delete(test_table, "");

  const uint8_t *tombstone_ptr = NULL;
  for (size_t i = 0; i < test_table->capacity; i++) {
    if (test_table->entries[i].key.data != NULL) {
      tombstone_ptr = test_table->entries[i].key.data;
      break;
    }
  }

  TEST_ASSERT_NOT_NULL(tombstone_ptr);

  for (size_t i = 0; i < test_table->capacity; i++) {
    if (!test_table->entries[i].key.data) {
      test_table->entries[i].key.data = tombstone_ptr;
      test_table->entries[i].key.length = 0;
      test_table->entries[i].value.data = NULL;
      test_table->entries[i].value.length = 0;
    }
  }
  test_table->tombstone_count = 8;

  string_slice_t invalid_key = kv_get(test_table, "invalid key");
  TEST_ASSERT_NULL(invalid_key.data);
  TEST_ASSERT_EQUAL_UINT64(0, invalid_key.length);

  // set to zero so that the following put commands don't trigger a resize
  test_table->tombstone_count = 2;

  kv_put(test_table, "B", "N/A");
  kv_put(test_table, "cC", "None");

  assert_slice_eq("N/A", kv_get(test_table, "B"));
  assert_slice_eq("None", kv_get(test_table, "cC"));

  kv_delete(test_table, "B");

  assert_slice_eq("None", kv_get(test_table, "cC"));

  kv_free(test_table);
}
