#include "kv.h"
#include "test_kv.h"
#include "unity/unity.h"
#include "unity/unity_internals.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void test_kv_delete(void) {

  // initialise a table to test with
  kv_t *test_table = kv_init(16);

  for (int i = 0; i < 14; i++) {
    char key[32];
    char value[32];
    snprintf(key, sizeof(key), "key_%d", i);
    snprintf(value, sizeof(value), "value_%d", i);
    kv_put(test_table, key, value);
    // printf("%s %s\n", key, value);
  }

  // test guard clause
  TEST_ASSERT_EQUAL_INT64(-1, kv_delete(NULL, "key_0"));
  TEST_ASSERT_EQUAL_INT64(-1, kv_delete(test_table, NULL));

  // test a key that doesn't exist
  TEST_ASSERT_EQUAL_INT64(-1, kv_delete(test_table, "key_-1"));
  TEST_ASSERT_EQUAL_INT64(14, test_table->count);
  TEST_ASSERT_EQUAL_INT64(0, test_table->tombstone_count);

  // test a key that would match the hash of an existing key
  // "key_0T" will match the hash for "key_13" under the
  // existing djb2 hash function
  TEST_ASSERT_EQUAL_INT64(-1, kv_delete(test_table, "key_0T"));
  TEST_ASSERT_EQUAL_INT64(14, test_table->count);
  TEST_ASSERT_EQUAL_INT64(0, test_table->tombstone_count);

  // test deletion of a key
  TEST_ASSERT_EQUAL_INT64(0, kv_delete(test_table, "key_4"));
  TEST_ASSERT_EQUAL_INT64(13, test_table->count);
  TEST_ASSERT_EQUAL_INT64(1, test_table->tombstone_count);

  // test deletion of the same key twice
  TEST_ASSERT_EQUAL_INT64(-1, kv_delete(test_table, "key_4"));
  TEST_ASSERT_EQUAL_INT64(13, test_table->count);
  TEST_ASSERT_EQUAL_INT64(1, test_table->tombstone_count);

  // test deletion of an empty string key
  kv_put(test_table, "", "empty string");
  assert_slice_eq("empty string", kv_get(test_table, ""));
  TEST_ASSERT_EQUAL_INT64(0, kv_delete(test_table, ""));

  // test clusters input
  kv_put(test_table, "ab", "cluster_test_1");
  kv_put(test_table, "aB", "cluster_test_2");
  kv_put(test_table, "c ", "cluster_test_3");
  kv_delete(test_table, "aB");

  assert_slice_eq("cluster_test_1", kv_get(test_table, "ab"));
  TEST_ASSERT_EQUAL_INT64(15, test_table->count);
  TEST_ASSERT_EQUAL_INT64(3, test_table->tombstone_count);

  assert_slice_eq("cluster_test_3", kv_get(test_table, "c "));
  TEST_ASSERT_EQUAL_INT64(15, test_table->count);
  TEST_ASSERT_EQUAL_INT64(3, test_table->tombstone_count);

  TEST_ASSERT_EQUAL_INT64(0, kv_delete(test_table, "ab"));
  TEST_ASSERT_EQUAL_INT64(14, test_table->count);
  TEST_ASSERT_EQUAL_INT64(4, test_table->tombstone_count);

  TEST_ASSERT_EQUAL_INT64(0, kv_delete(test_table, "c "));
  TEST_ASSERT_EQUAL_INT64(13, test_table->count);
  TEST_ASSERT_EQUAL_INT64(5, test_table->tombstone_count);

  // test a cluster of entries that have matching hashes that loop round from
  // capacity - 1 to entry[0] then delete the key at entry[0] to ensure probing
  // wraps round
  kv_t *wrap_table = kv_init(8);
  TEST_ASSERT_EQUAL_INT64(0, kv_put(wrap_table, "aa", "slot_7"));
  TEST_ASSERT_EQUAL_INT64(0, kv_put(wrap_table, "ai", "slot_0"));
  TEST_ASSERT_EQUAL_INT64(0, kv_put(wrap_table, "aq", "slot_1"));

  TEST_ASSERT_EQUAL_INT64(0, kv_delete(wrap_table, "ai"));
  assert_slice_eq("slot_1", kv_get(wrap_table, "aq"));
  TEST_ASSERT_EQUAL_INT64(0, kv_delete(wrap_table, "aq"));
  TEST_ASSERT_NULL(kv_get(wrap_table, "aq").data);
  TEST_ASSERT_EQUAL_UINT64(1, wrap_table->count);
  TEST_ASSERT_EQUAL_UINT64(2, wrap_table->tombstone_count);

  // test full tombstone table, verify that kv_delete scans all slots and
  // returns -1, this test is very similar to the similar test in 'test_kv_get'
  kv_t *full_table = kv_init(8);
  kv_put(full_table, "seed", "value");
  kv_delete(full_table, "seed");

  const uint8_t *tombstone_ptr = NULL;
  for (size_t i = 0; i < full_table->capacity; i++) {
    if (full_table->entries[i].key.data != NULL) {
      tombstone_ptr = full_table->entries[i].key.data;
      break;
    }
  }
  TEST_ASSERT_NOT_NULL(tombstone_ptr);

  for (size_t i = 0; i < full_table->capacity; i++) {
    full_table->entries[i].key.data = tombstone_ptr;
    full_table->entries[i].key.length = 0;
    full_table->entries[i].value.data = NULL;
    full_table->entries[i].value.length = 0;
  }
  full_table->tombstone_count = full_table->capacity;

  TEST_ASSERT_EQUAL_INT64(-1, kv_delete(full_table, "missing"));
  TEST_ASSERT_EQUAL_UINT64(0, full_table->count);
  TEST_ASSERT_EQUAL_UINT64(8, full_table->tombstone_count);

  // test downward resizing, go up to a size 128 capacity, then bring it
  // back down to table with few enough entries to trigger the resize that fails
  // due to being capacigty 8 already
  kv_t *shrink_table = kv_init(8);
  for (int i = 0; i < 46; i++) {
    char key[32];
    char value[32];
    snprintf(key, sizeof(key), "shrink_%d", i);
    snprintf(value, sizeof(value), "val_%d", i);
    TEST_ASSERT_EQUAL_INT64(0, kv_put(shrink_table, key, value));
  }
  TEST_ASSERT_EQUAL_UINT64(128, shrink_table->capacity);

  for (int i = 0; i < 46; i++) {
    char key[32];
    snprintf(key, sizeof(key), "shrink_%d", i);
    TEST_ASSERT_EQUAL_INT64(0, kv_delete(shrink_table, key));
  }
  TEST_ASSERT_EQUAL_UINT64(0, shrink_table->count);
  TEST_ASSERT_EQUAL_UINT64(8, shrink_table->capacity);

  // free the tables!
  kv_free(test_table);
  kv_free(wrap_table);
  kv_free(full_table);
  kv_free(shrink_table);
}
