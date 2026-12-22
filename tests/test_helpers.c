#include "helper_funcs.h"
#include "unity/unity.h"
#include <stddef.h>
#include <string.h>

static inline void assert_slice_eq(const char *exp, string_slice_t act) {
  size_t expected_len = strlen(exp);
  TEST_ASSERT_NOT_NULL(act.data);
  TEST_ASSERT_EQUAL_UINT64(expected_len, act.length);
  if (expected_len > 0) {
    TEST_ASSERT_EQUAL_MEMORY(exp, act.data, expected_len);
  }
}
