#include "helper_funcs.h"
#include "kv.h"
#include <stdint.h>
#include <string.h>

size_t slice_len(const char *string) {
  size_t len = 0;
  while (*string++ != '\0') {
    len++;
  }
  return len;
}
string_slice_t convert_string(const char *string) {
  if (string == NULL) {
    return (string_slice_t){.data = NULL, .length = 0};
  }

  return (string_slice_t){.data = (uint8_t *)string,
                          .length = slice_len(string)};
}

string_slice_t copy_string(string_slice_t string) {
  if (string.data == NULL) {
    return (string_slice_t){.data = NULL, .length = 0};
  }

  size_t alloc_size = string.length > 0 ? string.length : 1;

  void *safe_slice = malloc(alloc_size);
  if (safe_slice == NULL) {
    return (string_slice_t){.data = NULL, .length = 0};
  }

  if (string.length > 0) {
    memcpy(safe_slice, string.data, string.length);
  }

  return (string_slice_t){.data = safe_slice, .length = string.length};
}

int string_compare(string_slice_t str, string_slice_t entry) {
  if (str.data == NULL || entry.data == NULL || str.length != entry.length) {
    return -1;
  }
  return str.length == 0 ? 0 : memcmp(entry.data, str.data, str.length);
}

void string_free(string_slice_t *str) {
  if (str == NULL) {
    return;
  }
  free((void *)str->data);
  str->data = NULL;
  str->length = 0;
}
