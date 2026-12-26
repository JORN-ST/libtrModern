#pragma once
#include <cstddef>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>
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
struct Message {
  Rpc rpc = Rpc::Unknown;
  std::string id;
  std::vector<std::string_view> names;  // widoki w bufor, zero kopii
};
std::expected<Message, int> parse(std::span<const char> xml);
std::expected<std::string, int> write_inform_response(std::string_view id);
}  // namespace trmodern
