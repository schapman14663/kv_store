#include "unity/unity.h"
#include "unity/unity_internals.h"
#include <kv.h>
#include <stdio.h>
#include <test_kv.h>

void setUp() {}

void tearDown() {}

int main() {

  RUN_TEST(test_kv_init);
  RUN_TEST(test_kv_put);
  RUN_TEST(test_kv_get);
  RUN_TEST(test_kv_delete);
  RUN_TEST(test_binary_slices);
}
