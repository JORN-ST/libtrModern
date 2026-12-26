#include "libtrModern/backup.hpp"
#include "libtrModern/backup.h"
#include <string>
namespace trmodern {
std::expected<void, int> backup_save(std::string_view db_path) {
    std::string p(db_path);
    if (trm_backup_save(p.c_str()) != 0) return std::unexpected(-1);
    return {};
}
std::expected<int, int> backup_count(std::string_view db_path) {
    std::string p(db_path);
    int n = trm_backup_count(p.c_str());
    if (n < 0) return std::unexpected(-1);
    return n;
}
} // namespace trmodern
