#ifndef HELPER_FUNCS_H
#define HELPER_FUNCS_H

#include <stdlib.h>

typedef struct StringSlice {
  const char *data;
  size_t length;
} string_slice_t;

string_slice_t convert_string(const char *string);
string_slice_t copy_string(const char *string);
int string_compare(string_slice_t str, string_slice_t entry);
void string_free(string_slice_t *str);

#endif
