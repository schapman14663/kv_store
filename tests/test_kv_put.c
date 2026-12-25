#include "kv.h"
#include "test_kv.h"
#include "unity/unity.h"
#include <string.h>

void test_kv_put() {
  // test invalid inputs
  TEST_ASSERT_EQUAL_INT64(-1, kv_put(NULL, "KEY", "VALUE"));

  kv_t *test_table = kv_init(8);
  TEST_ASSERT_EQUAL_INT64(-1, kv_put(test_table, NULL, "VALUE"));
  TEST_ASSERT_EQUAL_INT64(-1, kv_put(test_table, "KEY", NULL));

  // test empty key and empty value
  TEST_ASSERT_EQUAL_INT64(0, kv_put(test_table, "", "TEST_VALUE"));
  TEST_ASSERT_EQUAL_UINT64(1, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->tombstone_count);
  TEST_ASSERT_EQUAL_INT64(0, kv_put(test_table, "TEST_KEY", ""));
  TEST_ASSERT_EQUAL_UINT64(2, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->tombstone_count);

  // validate that mutating original data does not mutate database data
  char deep_key[64] = "deep_key";
  char deep_val[64] = "deep_value";

  kv_put(test_table, deep_key, deep_val);

  strcpy(deep_key, "Something is wrong here...");
  strcpy(deep_val, "I'm only going to get this one chance");

  assert_slice_eq("deep_value", kv_get(test_table, "deep_key"));
  TEST_ASSERT_NOT_EQUAL((const uint8_t *)deep_val,
                        kv_get(test_table, "deep_key").data);

  string_slice_t invalid_key = kv_get(test_table, "Something is wrong here...");
  TEST_ASSERT_NULL(invalid_key.data);
  TEST_ASSERT_EQUAL_UINT64(0, invalid_key.length);

  // overwrite testing
  kv_put(test_table, "deep_key", deep_val);

  assert_slice_eq(deep_val, kv_get(test_table, "deep_key"));
  TEST_ASSERT_EQUAL_UINT64(3, test_table->count);

  // tombstone testing

  kv_put(test_table, "ab", ". . . ");
  kv_put(test_table, "bA", "Please let this work");

  TEST_ASSERT_EQUAL_UINT64(5, test_table->count);

  kv_delete(test_table, "ab");

  TEST_ASSERT_EQUAL_UINT64(4, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(1, test_table->tombstone_count);

  kv_put(test_table, "bA", "This just got overwritten");

  assert_slice_eq("This just got overwritten", kv_get(test_table, "bA"));
  TEST_ASSERT_EQUAL_UINT64(4, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(1, test_table->tombstone_count);

  // tombstone reuse test
  kv_put(test_table, "ab", "slot reused");

  assert_slice_eq("slot reused", kv_get(test_table, "ab"));
  TEST_ASSERT_EQUAL_UINT64(5, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->tombstone_count);

  // resize testing
  kv_delete(test_table, "ab");

  TEST_ASSERT_EQUAL_UINT64(4, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(1, test_table->tombstone_count);

  kv_put(test_table, "resize", "now");
  kv_put(test_table, "MEGABYTE", "FOREVER");
  kv_put(test_table, "Fill", "Up");

  assert_slice_eq("now", kv_get(test_table, "resize"));
  assert_slice_eq("FOREVER", kv_get(test_table, "MEGABYTE"));
  assert_slice_eq("Up", kv_get(test_table, "Fill"));
  assert_slice_eq("TEST_VALUE", kv_get(test_table, ""));
  assert_slice_eq("", kv_get(test_table, "TEST_KEY"));
  assert_slice_eq(deep_val, kv_get(test_table, "deep_key"));
  assert_slice_eq("This just got overwritten", kv_get(test_table, "bA"));
  TEST_ASSERT_EQUAL_UINT64(7, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->tombstone_count);
  TEST_ASSERT_EQUAL_UINT64(16, test_table->capacity);

  kv_free(test_table);
}
