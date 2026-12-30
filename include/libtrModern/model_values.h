#ifndef LIBTRMODERN_MODEL_VALUES_H
#define LIBTRMODERN_MODEL_VALUES_H
#include <stddef.h>

#include "libtrModern/model_generated.h"
#ifdef __cplusplus
extern "C" {
#endif
/* CWMP fault codes (TR-069). */
#define TRM_FAULT_METHOD_NOT_SUPPORTED 9000
#define TRM_FAULT_REQUEST_DENIED 9001
#define TRM_FAULT_INTERNAL_ERROR 9002
#define TRM_FAULT_INVALID_ARGUMENTS 9003
#define TRM_FAULT_RESOURCES_EXCEEDED 9004
#define TRM_FAULT_INVALID_PARAMETER_NAME 9005
#define TRM_FAULT_INVALID_PARAMETER_TYPE 9006
#define TRM_FAULT_INVALID_PARAMETER_VALUE 9007
#define TRM_FAULT_NON_WRITABLE_PARAMETER 9008
#define TRM_FAULT_NOTIFICATION_REJECTED 9009
#define TRM_FAULT_DOWNLOAD_FAILURE 9010
#define TRM_FAULT_UPLOAD_FAILURE 9011
#define TRM_FAULT_FILE_TRANSFER_AUTH_FAILURE 9012
#define TRM_FAULT_UNSUPPORTED_PROTOCOL 9013
#define TRM_FAULT_FILE_TRANSFER_FAILURE 9015
#define TRM_FAULT_INVALID_FILE_TYPE 9016
#define TRM_VALUE_MAX_LEN 127
/* All model instances live in one static structure: no heap, no lazy
 * materialisation. Porting to a weaker CPU only needs enough RAM. */
typedef struct {
  char values[TRM_PARAM_COUNT][TRM_VALUE_MAX_LEN + 1];
  unsigned char is_set[TRM_PARAM_COUNT];
} trm_model_values_t;
extern trm_model_values_t trm_model;
void trm_model_reset(void);
/* Index into trm_params or -1. Binary search over the sorted table. */
int trm_model_find(const char* path);
/* Returns 0 or a CWMP fault code (9005/9006/9007/9008). */
int trm_model_set(const char* path, const char* value);
int trm_model_get(const char* path, char* out, size_t cap);
int trm_model_is_set(const char* path);
/* Validate a value against a TR-181 type name. 0 ok, 9006/9007 fault. */
int trm_validate_value(const char* type, const char* value);
#ifdef __cplusplus
}
#endif
#endif
