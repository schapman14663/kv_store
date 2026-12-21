#include "helper_funcs.h"
#include "kv.h"
#include <string.h>

int slice_len(const char *string) {
  int len = 0;
  while (*string++ != '\0') {
    len++;
  }
  return len;
}
string_slice_t convert_string(const char *string) {
  if (string == NULL) {
    return (string_slice_t){.data = NULL, .length = 0};
  }

  return (string_slice_t){.data = string, .length = slice_len(string)};
}

string_slice_t copy_string(const char *string) {
  string_slice_t converted_string = convert_string(string);
  if (converted_string.length == 0) {
    return (string_slice_t){.data = NULL, .length = 0};
  }

  void *safe_slice = malloc(converted_string.length);
  if (safe_slice == NULL) {
    return (string_slice_t){.data = NULL, .length = 0};
  }

  memcpy(safe_slice, converted_string.data, converted_string.length);

  return (string_slice_t){.data = safe_slice,
                          .length = converted_string.length};
}

int string_compare(string_slice_t str, string_slice_t entry) {
  if (str.data == NULL || entry.data == NULL || str.length != entry.length) {
    return -1;
  }
  if (entry.length == str.length) {
    return memcmp(entry.data, str.data, str.length);
  } else {
    return -1;
  }
}

void string_free(string_slice_t *str) {
  if (str == NULL) {
    return;
  }
  free((void *)str->data);
  str->data = NULL;
  str->length = 0;
}
