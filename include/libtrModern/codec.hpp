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
  std::vector<std::string_view> names;  ///< Raw XML text.
};
/// Parse one envelope. Keep xml alive and unchanged while using the returned names.
/// Returns unexpected(-1) when the C parser rejects the input.
std::expected<Message, int> parse(std::span<const char> xml);
/// Reuse caller-owned scratch space. Use separate storage for concurrent calls.
std::expected<Message, int> parse_with_workspace(std::span<const char> xml, trm_message_t& raw);
/// Write an InformResponse. Empty ID selects "1". Invalid IDs return unexpected(-1).
std::expected<std::string, int> write_inform_response(std::string_view id);
}  // namespace trmodern
