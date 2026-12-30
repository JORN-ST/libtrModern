#include "libtrModern/model_values.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
trm_model_values_t trm_model;
void trm_model_reset(void) { memset(&trm_model, 0, sizeof(trm_model)); }
int trm_model_find(const char* path) {
  if (!path) return -1;
  int lo = 0, hi = TRM_PARAM_COUNT - 1;
  while (lo <= hi) {
    int mid = lo + (hi - lo) / 2;
    int c = strcmp(path, trm_param_path((size_t)mid));
    if (c == 0) return mid;
    if (c < 0)
      hi = mid - 1;
    else
      lo = mid + 1;
  }
  return -1;
}
static int is_integer(const char* v, int allow_sign) {
  if (!v || !*v) return 0;
  if (*v == '-' || *v == '+') {
    if (!allow_sign) return 0;
    v++;
  }
  if (!*v) return 0;
  for (; *v; v++)
    if (!isdigit((unsigned char)*v)) return 0;
  return 1;
}
int trm_validate_value(const char* type, const char* value) {
  if (!type || !value) return TRM_FAULT_INVALID_PARAMETER_TYPE;
  if (strlen(value) > TRM_VALUE_MAX_LEN) return TRM_FAULT_INVALID_PARAMETER_VALUE;
  if (strcmp(type, "string") == 0 || strcmp(type, "hexBinary") == 0 ||
      strcmp(type, "base64") == 0 || strcmp(type, "dateTime") == 0)
    return 0;
  if (strcmp(type, "boolean") == 0)
    return (strcmp(value, "true") == 0 || strcmp(value, "false") == 0 || strcmp(value, "1") == 0 ||
            strcmp(value, "0") == 0)
               ? 0
               : TRM_FAULT_INVALID_PARAMETER_VALUE;
  if (strcmp(type, "int") == 0 || strcmp(type, "long") == 0)
    return is_integer(value, 1) ? 0 : TRM_FAULT_INVALID_PARAMETER_VALUE;
  if (strcmp(type, "unsignedInt") == 0 || strcmp(type, "unsignedLong") == 0)
    return is_integer(value, 0) ? 0 : TRM_FAULT_INVALID_PARAMETER_VALUE;
  return TRM_FAULT_INVALID_PARAMETER_TYPE;
}
int trm_model_set(const char* path, const char* value) {
  int i = trm_model_find(path);
  if (i < 0) return TRM_FAULT_INVALID_PARAMETER_NAME;
  if (trm_params[i].access != TRM_RW) return TRM_FAULT_NON_WRITABLE_PARAMETER;
  int rc = trm_validate_value(trm_param_type((size_t)i), value);
  if (rc != 0) return rc;
  strcpy(trm_model.values[i], value);
  trm_model.is_set[i] = 1;
  return 0;
}
int trm_model_get(const char* path, char* out, size_t cap) {
  int i = trm_model_find(path);
  if (i < 0) return TRM_FAULT_INVALID_PARAMETER_NAME;
  if (!out || cap == 0) return TRM_FAULT_INVALID_ARGUMENTS;
  size_t n = strlen(trm_model.values[i]);
  if (n + 1 > cap) return TRM_FAULT_RESOURCES_EXCEEDED;
  memcpy(out, trm_model.values[i], n + 1);
  return 0;
}
int trm_model_is_set(const char* path) {
  int i = trm_model_find(path);
  return i >= 0 && trm_model.is_set[i];
}
