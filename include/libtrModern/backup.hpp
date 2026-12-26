#pragma once
#include <expected>
#include <string_view>
namespace trmodern {
std::expected<void, int> backup_save(std::string_view db_path);
std::expected<int, int> backup_count(std::string_view db_path);
}  // namespace trmodern
