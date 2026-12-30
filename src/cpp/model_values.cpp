#include "libtrModern/model_values.hpp"

#include "libtrModern/model_values.h"
namespace trmodern {
std::expected<void, int> model_set(std::string_view path, std::string_view value) {
  std::string p(path), v(value);
  int rc = trm_model_set(p.c_str(), v.c_str());
  if (rc != 0) return std::unexpected(rc);
  return {};
}
std::expected<std::string, int> model_get(std::string_view path) {
  char buf[TRM_VALUE_MAX_LEN + 1];
  int rc = trm_model_get(std::string(path).c_str(), buf, sizeof(buf));
  if (rc != 0) return std::unexpected(rc);
  return std::string(buf);
}
void model_reset() { trm_model_reset(); }
}  // namespace trmodern
