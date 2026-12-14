#include "helper_funcs.h"
#include <string.h>

string_slice_t convert_string(const char *string) {
  if (string == NULL) {
    return (string_slice_t){.data = NULL, .length = 0};
  }

  return (string_slice_t){.data = string, .length = strlen(string)};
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
