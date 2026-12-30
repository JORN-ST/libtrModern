#pragma once
#include <expected>
#include <string>
#include <string_view>
namespace trmodern {
std::expected<void, int> model_set(std::string_view path, std::string_view value);
std::expected<std::string, int> model_get(std::string_view path);
void model_reset();
}  // namespace trmodern
