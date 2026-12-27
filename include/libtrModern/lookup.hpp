#pragma once
#include <string_view>

#include "libtrModern/lookup.h"

namespace trmodern {
/// Exact lookup. Returns SIZE_MAX for a missing path.
inline std::size_t find_param(std::string_view path) noexcept {
  return trm_param_find(path.data(), path.size());
}
}  // namespace trmodern
