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
int kv_put_slice(kv_t *db, string_slice_t key, string_slice_t value);
string_slice_t kv_get_slice(kv_t *db, string_slice_t key);
int kv_delete_slice(kv_t *db, string_slice_t key);
int kv_free(kv_t *db);

static inline int kv_put(kv_t *db, const char *key, const char *value) {
  return kv_put_slice(db, convert_string(key), convert_string(value));
}

static inline string_slice_t kv_get(kv_t *db, const char *key) {
  return kv_get_slice(db, convert_string(key));
}

static inline int kv_delete(kv_t *db, const char *key) {
  return kv_delete_slice(db, convert_string(key));
}

#endif
