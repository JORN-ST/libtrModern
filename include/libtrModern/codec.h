/** @file
 * @brief Allocation-free CWMP envelope codec.
 */
#ifndef LIBTRMODERN_CODEC_H
#define LIBTRMODERN_CODEC_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/// RPC identified by the direct child of SOAP Body.
typedef enum {
  TRM_RPC_UNKNOWN = 0,
  TRM_RPC_INFORM,
  TRM_RPC_INFORM_RESPONSE,
  TRM_RPC_GET_PARAMETER_VALUES,
  TRM_RPC_GET_PARAMETER_VALUES_RESPONSE,
  TRM_RPC_SET_PARAMETER_VALUES,
  TRM_RPC_SET_PARAMETER_VALUES_RESPONSE,
  TRM_RPC_GET_PARAMETER_NAMES,
  TRM_RPC_REBOOT,
  TRM_RPC_FACTORY_RESET,
  TRM_RPC_DOWNLOAD,
  TRM_RPC_UPLOAD,
  TRM_RPC_TRANSFER_COMPLETE,
  TRM_RPC_GET_RPC_METHODS,
  TRM_RPC_FAULT
} trm_rpc_t;
/// Parsed message with an owned ID and borrowed parameter names.
typedef struct {
  trm_rpc_t rpc;
  char id[64];
  /// Borrowed slices. Use name_lens instead of strlen.
  const char* names[64];
  size_t name_lens[64];
  size_t name_count;
  /// Borrowed Set/GetParameterValues values, parallel to names.
  const char* values[64];
  size_t value_lens[64];
  size_t value_count;
  int fault_code;  ///< 9000-9019 for Fault, else 0.
  char fault_string[128];
} trm_message_t;
/**
 * @brief Read one envelope using local names without namespace URI validation.
 * @param[in] xml Input bytes. Keep unchanged while reading parameter names.
 * @param[in] len Byte length excluding any terminating NUL.
 * @param[out] out Message valid only on success.
 * @return 0 on success or -1 on invalid input, unsupported RPC or exceeded limits.
 * @note Maximum depth 32, 64 names and 63 bytes of decoded ID.
 */
int trm_codec_parse(const char* xml, size_t len, trm_message_t* out);
/**
 * @brief Write an InformResponse with an XML-escaped ID.
 * @param[out] buf Destination, valid only on success.
 * @param[in] cap Capacity including space for the terminating NUL.
 * @param[in] id NUL-terminated ID of up to 63 bytes without ASCII control
 * characters below 0x20. NULL selects "1".
 * @return Byte count excluding NUL, or -1 on invalid input or insufficient space.
 */
int trm_codec_write_inform_response(char* buf, size_t cap, const char* id);
/** Write a CWMP Fault (code 9000-9019). Returns length or -1. */
int trm_codec_write_fault(char* buf, size_t cap, const char* id, int code,
                          const char* fault_string);
#ifdef __cplusplus
}
#endif
#endif
