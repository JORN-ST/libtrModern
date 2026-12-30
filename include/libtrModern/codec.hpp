/// @file
/// @brief C++23 interface to the CWMP envelope codec.
#pragma once
#include <cstddef>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "libtrModern/codec.h"
namespace trmodern {
enum class Rpc {
  Unknown,
  Inform,
  InformResponse,
  GetParameterValues,
  GetParameterValuesResponse,
  SetParameterValues,
  SetParameterValuesResponse,
  GetParameterNames,
  Reboot,
  FactoryReset,
  Download,
  Upload,
  TransferComplete,
  GetRpcMethods,
  Fault
};
/// Owns the decoded ID. Parameter views borrow the original XML buffer.
struct Message {
  Rpc rpc = Rpc::Unknown;
  std::string id;
  std::vector<std::string_view> names;   ///< Raw XML text.
  std::vector<std::string_view> values;  ///< Raw XML text, parallel to names.
  int fault_code = 0;
  std::string fault_string;
};
/// Parse one envelope. Keep xml alive and unchanged while using the returned names.
/// Returns unexpected(-1) when the C parser rejects the input.
std::expected<Message, int> parse(std::span<const char> xml);
/// Reuse caller-owned scratch space. Use separate storage for concurrent calls.
std::expected<Message, int> parse_with_workspace(std::span<const char> xml, trm_message_t& raw);
/// Write an InformResponse. Empty ID selects "1". Invalid IDs return unexpected(-1).
std::expected<std::string, int> write_inform_response(std::string_view id);
/// Write a CWMP Fault (code 9000-9019).
std::expected<std::string, int> write_fault(std::string_view id, int code,
                                            std::string_view fault_string);
}  // namespace trmodern
