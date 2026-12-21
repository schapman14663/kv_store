#include "kv.h"
#include "helper_funcs.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static const char TOMBSTONE;
static const int minimum_db_capacity = 8;
static const float upper_threshold = 0.7;
static const float lower_threshold = 0.2;
// fn hash
// params:
//   - val: character pointer for a value we
//   want to hash
//   - capacity: the size of the database
// returns: a number that is smaller than the
// size of the database
// djb2 hashing
size_t hash(const string_slice_t val, size_t capacity) {
  size_t hash = 5381;

  for (size_t i = 0; i < val.length; i++) {
    unsigned char c = (unsigned char)val.data[i];
    hash = ((hash << 5) + hash) + c;
  }
  // bitwise replacement for % operation that works
  // now that the capacity is always a power of 2
  return (hash & (capacity - 1));
}

// fn kv_resize
//  params:
//  - database: the database we need to resize
// returns: a database
static kv_t *kv_resize(kv_t *db) {

  kv_entry_t *old_table = db->entries;
  size_t old_cap = db->capacity;

  // Probably room to fine tune this, but generally want
  // to not double the store unneccesasrily.

  if (db->count >= upper_threshold * db->capacity) {
    db->capacity = old_cap * 2;
  } else if ((db->count <= lower_threshold * db->capacity) &&
             db->capacity > minimum_db_capacity) {
    db->capacity = old_cap / 2;
  } else {
    db->capacity = old_cap;
  }

  if (db->capacity < minimum_db_capacity) {
    db->capacity = minimum_db_capacity;
  }

  db->entries = calloc(db->capacity, sizeof(kv_entry_t));
  if (db->entries == NULL) {
    db->entries = old_table;
    db->capacity = old_cap;
    return NULL;
  }
  db->count = 0;
  db->tombstone_count = 0;

  for (size_t i = 0; i < old_cap; i++) {

    kv_entry_t *entry = &old_table[i];

    // make sure we are only rehashing actual entries
    if (entry->key.data && entry->key.data != &TOMBSTONE) {
      size_t new_idx = hash(entry->key, db->capacity);
      for (size_t j = 0; j < db->capacity; j++) {
        size_t realloc_idx = ((new_idx + j) & (db->capacity - 1));

        kv_entry_t *new_entry = &db->entries[realloc_idx];

        if (new_entry->key.data == NULL) {
          new_entry->key = entry->key;
          new_entry->value = entry->value;
          db->count++;
          break;
        }
      }
    }
  }
  free(old_table);
  return db;
}

// fn kv_put
// params:
//   - db: a pointer to the database
//   - key: a pointer to the key value
//   - value: a pointer to the value itself
// returns: 0 on success
// returns -1, returns -2 on full database.
int kv_put(kv_t *db, const char *key, const char *value) {
  if (!db || !key || !value)
    return -1;

  // resize database when approaching max capacity
  if ((db->count + db->tombstone_count) >= upper_threshold * db->capacity) {
    if (!kv_resize(db)) {
      return -1;
    }
  }

  string_slice_t slice_key = convert_string(key);
  size_t idx = hash(slice_key, db->capacity);

  kv_entry_t *target = NULL;

  for (size_t i = 0; i < db->capacity; i++) {
    size_t real_idx = (idx + i) % db->capacity;

    kv_entry_t *entry = &db->entries[real_idx];

    // if a tombstone is found before a key, take a note of it and
    // keep probing.
    if (entry->key.data == &TOMBSTONE && !target) {
      target = entry;
    }

    // if key already set, update value
    if (entry->key.data && entry->key.data != &TOMBSTONE &&
        !string_compare(slice_key, entry->key)) {
      string_slice_t new_value = copy_string(value);
      if (new_value.data == NULL || new_value.length == 0) {
        return -1;
      }
      // TODO: check how to free these string slices
      string_free(&entry->value);
      entry->value = new_value;
      return 0;
    }

    // arrive in slot that is empty
    if (entry->key.data == NULL) {
      if (!target) {
        target = entry;
      }
      break;
    }
  }

  if (target) {
    string_slice_t new_key = copy_string(key);
    string_slice_t new_value = copy_string(value);
    if (new_key.data == NULL || new_key.length == 0 || new_value.data == NULL ||
        new_value.length == 0) {
      // TODO: check how to actually free this
      string_free(&new_key);
      string_free(&new_value);
      return -1;
    }
    if (target->key.data == (char *)&TOMBSTONE) {
      db->tombstone_count--;
    }
    target->key = new_key;
    target->value = new_value;
    db->count++;
    return 0;
  }
  // database is full
  return -2;
}

// fn kv_get
// params:
//  - database: the database we need the pair from.
//  - key: the key for the kv pair we're looking for.
// returns: the value associated with the key.
string_slice_t kv_get(kv_t *db, const char *key) {
  string_slice_t null_entry = {.data = NULL, .length = 0};

  if (!db || !key)
    return null_entry;

  string_slice_t slice_key = convert_string(key);
  size_t start_idx = hash(slice_key, db->capacity);

  for (size_t i = 0; i < db->capacity; i++) {

    size_t real_idx = (start_idx + i) % db->capacity;

    kv_entry_t *entry = &db->entries[real_idx];

    if (entry->key.data && entry->key.data != &TOMBSTONE &&
        string_compare(slice_key, entry->key) == 0) {
      return entry->value;
    }

    if (entry->key.data == NULL) {
      return null_entry;
    }
  }
  return null_entry;
}

// fn kv_delete
// params:
//  - database: the database we are interacting with
//  - key: the key to delete
// returns: confirmation that the entry has been deleted
// and a tombstone has been created in its place.
int kv_delete(kv_t *db, const char *key) {
  if (!db || !key)
    return -1;

  string_slice_t slice_key = convert_string(key);
  size_t start_idx = hash(slice_key, db->capacity);

  for (size_t i = 0; i < db->capacity; i++) {

    size_t real_idx = (start_idx + i) % db->capacity;
    kv_entry_t *entry = &db->entries[real_idx];

    if (entry->key.data && entry->key.data != &TOMBSTONE &&
        string_compare(slice_key, entry->key) == 0) {
      string_free(&entry->key);
      string_free(&entry->value);
      db->count--;
      db->tombstone_count++;
      entry->key.data = (char *)&TOMBSTONE;
      entry->key.length = 0;
      entry->value.data = NULL;
      entry->value.length = 0;
      if ((db->count < lower_threshold * db->capacity) &&
          db->capacity > minimum_db_capacity) {
        kv_resize(db);
      }
      return 0;
    }

    if (entry->key.data == NULL) {
      return -1;
    }
  }
  return -1;
}

// fn kv_free
// params:
//   - database: the database being deleted
// returns: confirmation of deletion of table
int kv_free(kv_t *db) {
  if (!db)
    return -1;

  for (size_t i = 0; i < db->capacity; i++) {

    kv_entry_t *entry = &db->entries[i];

    if (entry->key.data && entry->key.data != &TOMBSTONE) {
      string_free(&entry->value);
      string_free(&entry->key);
      entry->value.data = NULL;
      entry->value.length = 0;
      entry->key.data = NULL;
      entry->key.length = 0;
      db->count--;
    }
  }
  free(db->entries);
  free(db);
  return 0;
}

// fn kv_init
// params:
//   - capacity: the maximum (unused) size
//   of the database.
// returns: a database
kv_t *kv_init(size_t capacity) {
  if (capacity == 0 || capacity > (SIZE_MAX >> 1) + 1) {
    return NULL;
  }

  // Force capacity into a power of 2
  if (capacity < minimum_db_capacity) {
    capacity = minimum_db_capacity;
  } else {
    capacity--;
    capacity |= capacity >> 1;
    capacity |= capacity >> 2;
    capacity |= capacity >> 4;
    capacity |= capacity >> 8;
    capacity |= capacity >> 16;
    capacity |= capacity >> 32;
    capacity++;
  }

  kv_t *table = malloc(sizeof(kv_t));
  if (table == NULL) {
    return NULL;
  }

  table->capacity = capacity;
  table->count = 0;
  table->tombstone_count = 0;

  table->entries = calloc(capacity, sizeof(kv_entry_t));
  if (table->entries == NULL) {
    free(table);
    return NULL;
  }
  return table;
}
