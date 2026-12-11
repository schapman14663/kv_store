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

  kv_t *table = kv_init(10);
  printf("%p\n", table);
  printf("%ld\n", table->capacity);

  kv_put(table, "a", "b");
  kv_put(table, "hehe", "hoho");
  kv_put(table, "haha", "lmao");

  // kv_delete(table, "a");

  for (size_t i = 0; i < table->capacity; i++) {
    printf("%s : %s\n", table->entries[i].key, table->entries[i].value);
  }

  char *get = kv_get(table, "hehe");
  printf("%s\n", get);

  kv_free(table);
}
