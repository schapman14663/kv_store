#include "kv.h"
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

  TEST_ASSERT_EQUAL_STRING("deep_value", kv_get(test_table, "deep_key"));
  TEST_ASSERT_NOT_EQUAL(deep_val, kv_get(test_table, "deep_key"));
  TEST_ASSERT_NULL(kv_get(test_table, "Something is wrong here..."));

  // overwrite testing
  kv_put(test_table, "deep_key", deep_val);

  TEST_ASSERT_EQUAL_STRING(deep_val, kv_get(test_table, "deep_key"));
  TEST_ASSERT_EQUAL_UINT64(3, test_table->count);

  // tombstone testing

  kv_put(test_table, "ab", ". . . ");
  kv_put(test_table, "bA", "Please let this work");

  TEST_ASSERT_EQUAL_UINT64(5, test_table->count);

  kv_delete(test_table, "ab");

  TEST_ASSERT_EQUAL_UINT64(4, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(1, test_table->tombstone_count);

  kv_put(test_table, "bA", "This just got overwritten");

  TEST_ASSERT_EQUAL_STRING("This just got overwritten",
                           kv_get(test_table, "bA"));
  TEST_ASSERT_EQUAL_UINT64(4, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(1, test_table->tombstone_count);

  // tombstone reuse test
  kv_put(test_table, "ab", "slot reused");

  TEST_ASSERT_EQUAL_STRING("slot reused", kv_get(test_table, "ab"));
  TEST_ASSERT_EQUAL_UINT64(5, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->tombstone_count);

  // resize testing
  kv_delete(test_table, "ab");

  TEST_ASSERT_EQUAL_UINT64(4, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(1, test_table->tombstone_count);

  kv_put(test_table, "resize", "now");
  kv_put(test_table, "MEGABYTE", "FOREVER");
  kv_put(test_table, "Fill", "Up");

  TEST_ASSERT_EQUAL_STRING("now", kv_get(test_table, "resize"));
  TEST_ASSERT_EQUAL_STRING("FOREVER", kv_get(test_table, "MEGABYTE"));
  TEST_ASSERT_EQUAL_STRING("Up", kv_get(test_table, "Fill"));
  TEST_ASSERT_EQUAL_STRING("TEST_VALUE", kv_get(test_table, ""));
  TEST_ASSERT_EQUAL_STRING("", kv_get(test_table, "TEST_KEY"));
  TEST_ASSERT_EQUAL_STRING(deep_val, kv_get(test_table, "deep_key"));
  TEST_ASSERT_EQUAL_STRING("This just got overwritten",
                           kv_get(test_table, "bA"));
  TEST_ASSERT_EQUAL_UINT64(7, test_table->count);
  TEST_ASSERT_EQUAL_UINT64(0, test_table->tombstone_count);
  TEST_ASSERT_EQUAL_UINT64(16, test_table->capacity);

  kv_free(test_table);
}
