#include "kv.h"
#include "unity/unity.h"
#include "unity/unity_internals.h"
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
  TEST_ASSERT_EQUAL_STRING("empty string", kv_get(test_table, ""));
  TEST_ASSERT_EQUAL_INT64(0, kv_delete(test_table, ""));

  // TODO: test: input a cluster (keys "ab", "bA", "c "), delete "bA" and make
  // sure kv_get kv_delete both still work on "c ".
  kv_put(test_table, "ab", "cluster_test_1");
  kv_put(test_table, "aB", "cluster_test_2");
  kv_put(test_table, "c ", "cluster_test_3");
  kv_delete(test_table, "aB");

  TEST_ASSERT_EQUAL_STRING("cluster_test_1", kv_get(test_table, "ab"));
  TEST_ASSERT_EQUAL_INT64(15, test_table->count);
  TEST_ASSERT_EQUAL_INT64(3, test_table->tombstone_count);

  TEST_ASSERT_EQUAL_STRING("cluster_test_3", kv_get(test_table, "c "));
  TEST_ASSERT_EQUAL_INT64(15, test_table->count);
  TEST_ASSERT_EQUAL_INT64(3, test_table->tombstone_count);

  TEST_ASSERT_EQUAL_INT64(0, kv_delete(test_table, "ab"));
  TEST_ASSERT_EQUAL_INT64(14, test_table->count);
  TEST_ASSERT_EQUAL_INT64(4, test_table->tombstone_count);

  TEST_ASSERT_EQUAL_INT64(0, kv_delete(test_table, "c "));
  TEST_ASSERT_EQUAL_INT64(13, test_table->count);
  TEST_ASSERT_EQUAL_INT64(5, test_table->tombstone_count);

  //
  // TODO: test: input a pair that have matching hashes that loop round from
  // capacity - 1 to entry[0] then delete the key at entry[0] to ensure probing
  // wraps round
  //
  // TODO: test: test like in kv_get for "full" table
  //
  // TODO: test: downward resizing, go up to a size 128 capacity, then bring it
  // back down to table with few enough entries to trigger the resize that fails
  // due to being capacigty 8 already

  // free the table!
  kv_free(test_table);
}
