#ifndef TEST_KV_H
#define TEST_KV_H

#include "../inc/helper_funcs.h"
#include "../inc/kv.h"
#include "../tests/unity/unity.h"
#include <string.h>

static inline void assert_slice_eq(const char *expected,
                                   string_slice_t actual) {
  size_t expected_len = strlen(expected);
  TEST_ASSERT_NOT_NULL(actual.data);
  TEST_ASSERT_EQUAL_UINT64(expected_len, actual.length);
  if (expected_len > 0) {
    TEST_ASSERT_EQUAL_MEMORY(expected, actual.data, expected_len);
  }
}

void test_kv_init(void);
void test_kv_put(void);
void test_kv_get(void);
void test_kv_delete(void);
void test_binary_slices(void);

#endif
