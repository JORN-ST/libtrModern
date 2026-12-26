#include "libtrModern/codec.hpp"

#include "libtrModern/codec.h"
namespace trmodern {
std::expected<Message, int> parse(std::span<const char> xml) {
  trm_message_t raw;
  if (trm_codec_parse(xml.data(), xml.size(), &raw)) return std::unexpected(-1);
  Message m;
  m.rpc = static_cast<Rpc>(raw.rpc);
  m.id = raw.id;
  for (size_t i = 0; i < raw.name_count; ++i) m.names.emplace_back(raw.names[i], raw.name_lens[i]);
  return m;
}
std::expected<std::string, int> write_inform_response(std::string_view id) {
  if (id.size() > 63 || id.find('\0') != std::string_view::npos) return std::unexpected(-1);
  char buf[1024];
  std::string value(id.empty() ? "1" : id);
  int n = trm_codec_write_inform_response(buf, sizeof(buf), value.c_str());
  if (n < 0) return std::unexpected(-1);
  return std::string(buf, n);
}
}  // namespace trmodern
