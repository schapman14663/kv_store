#ifndef KV_H
#define KV_H

#include "helper_funcs.h"
#include <stdlib.h>

typedef struct {
  string_slice_t key;
  string_slice_t value;
} kv_entry_t;

typedef struct {
  size_t capacity;
  size_t count;
  size_t tombstone_count;
  kv_entry_t *entries;
} kv_t;

kv_t *kv_init(size_t capacity);
int kv_put(kv_t *db, const char *key, const char *value);
string_slice_t kv_get(kv_t *db, const char *key);
int kv_delete(kv_t *db, const char *key);
int kv_free(kv_t *db);

#endif
