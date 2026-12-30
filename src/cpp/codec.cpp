#include "libtrModern/codec.hpp"

#include <memory>
#include <new>

#include "libtrModern/codec.h"
namespace trmodern {
std::expected<Message, int> parse(std::span<const char> xml) {
  if (xml.empty()) return std::unexpected(-1);
  std::unique_ptr<trm_message_t> workspace(new (std::nothrow) trm_message_t);
  if (!workspace) return std::unexpected(-1);
  return parse_with_workspace(xml, *workspace);
}
std::expected<Message, int> parse_with_workspace(std::span<const char> xml, trm_message_t& raw) {
  if (trm_codec_parse(xml.data(), xml.size(), &raw)) return std::unexpected(-1);
  Message m;
  m.rpc = static_cast<Rpc>(raw.rpc);
  m.id = raw.id;
  m.names.reserve(raw.name_count);
  for (size_t i = 0; i < raw.name_count; ++i) m.names.emplace_back(raw.names[i], raw.name_lens[i]);
  m.values.reserve(raw.value_count);
  for (size_t i = 0; i < raw.value_count; ++i)
    m.values.emplace_back(raw.values[i], raw.value_lens[i]);
  m.fault_code = raw.fault_code;
  m.fault_string = raw.fault_string;
  return m;
}
std::expected<std::string, int> write_inform_response(std::string_view id) {
  if (id.size() > 63 || id.find('\0') != std::string_view::npos) return std::unexpected(-1);
  char buf[768];  // Envelope plus 63 six-byte XML entities and NUL.
  std::string value(id.empty() ? "1" : id);
  int n = trm_codec_write_inform_response(buf, sizeof(buf), value.c_str());
  if (n < 0) return std::unexpected(-1);
  return std::string(buf, n);
}
std::expected<std::string, int> write_fault(std::string_view id, int code,
                                            std::string_view fault_string) {
  char buf[2048];
  int n = trm_codec_write_fault(buf, sizeof(buf), std::string(id).c_str(), code,
                                std::string(fault_string).c_str());
  if (n < 0) return std::unexpected(-1);
  return std::string(buf, static_cast<size_t>(n));
}
}  // namespace trmodern
