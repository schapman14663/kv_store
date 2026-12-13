#include "helper_funcs.h"
#include <string.h>

string_slice_t convert_string(const char *string) {
  if (string == NULL) {
    return (string_slice_t){.data = NULL, .length = 0};
  }

  return (string_slice_t){.data = string, .length = strlen(string)};
}
