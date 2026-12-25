#include "helper_funcs.h"
#include "kv.h"
#include "unity/unity.h"
#include <stdint.h>

void test_binary_slices(void) {
  kv_t *test_table = kv_init(8);
  TEST_ASSERT_NOT_NULL(test_table);

  // set up 2 keys that share the same prefix before a 0x00 and as such would
  // be treated as the same string under normal C String implementation.
  const uint8_t key_a_bytes[] = {0x61, 0x00, 0x01, 0x02};
  const uint8_t key_b_bytes[] = {0x61, 0x00, 0x99, 0xFF};

  const uint8_t value_a_bytes[] = {0x10, 0x00, 0x20, 0x00, 0x30};
  const uint8_t value_b_bytes[] = {0xDE, 0xAD, 0x00, 0xBE, 0xEF};

  string_slice_t key_a = {.data = key_a_bytes, .length = sizeof(key_a_bytes)};
  string_slice_t key_b = {.data = key_b_bytes, .length = sizeof(key_b_bytes)};
  string_slice_t value_a = {.data = value_a_bytes,
                            .length = sizeof(value_a_bytes)};
  string_slice_t value_b = {.data = value_b_bytes,
                            .length = sizeof(value_b_bytes)};

  // put both keys into the table and confirm that key_a is not overwritten by
  // key_b
  TEST_ASSERT_EQUAL_INT64(0, kv_put_slice(test_table, key_a, value_a));
  TEST_ASSERT_EQUAL_INT64(0, kv_put_slice(test_table, key_b, value_b));
  TEST_ASSERT_EQUAL_UINT64(2, test_table->count);

  // get both entries and verify that the length includes the 0x00's
  string_slice_t get_a = kv_get_slice(test_table, key_a);
  TEST_ASSERT_NOT_NULL(get_a.data);
  TEST_ASSERT_EQUAL_UINT64(sizeof(value_a_bytes), get_a.length);
  TEST_ASSERT_EQUAL_MEMORY(value_a_bytes, get_a.data, sizeof(value_a_bytes));

  string_slice_t get_b = kv_get_slice(test_table, key_b);
  TEST_ASSERT_NOT_NULL(get_b.data);
  TEST_ASSERT_EQUAL_UINT64(sizeof(value_b_bytes), get_b.length);
  TEST_ASSERT_EQUAL_MEMORY(value_b_bytes, get_b.data, sizeof(value_b_bytes));

  // test a 1 byte length entry to verify that both data and length must match
  const uint8_t prefix_bytes[] = {0x61};
  string_slice_t prefix = {.data = prefix_bytes,
                           .length = sizeof(prefix_bytes)};
  string_slice_t get_prefix = kv_get_slice(test_table, prefix);
  TEST_ASSERT_NULL(get_prefix.data);
  TEST_ASSERT_EQUAL_UINT64(0, get_prefix.length);

  // reverse of earlier test, verify deleting entry a leaves entry b alone
  TEST_ASSERT_EQUAL_INT64(0, kv_delete_slice(test_table, key_a));
  TEST_ASSERT_NULL(kv_get_slice(test_table, key_a).data);
  TEST_ASSERT_NOT_NULL(kv_get_slice(test_table, key_b).data);
  TEST_ASSERT_EQUAL_UINT64(1, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(1, test_table->tombstone_count);

  // free the testing table
  kv_free(test_table);
}
