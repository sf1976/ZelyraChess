#pragma once

#include "database/database.h"

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace zelyrachess::database {

struct DatabaseDescriptor {
    std::filesystem::path path;
    std::string displayName;
};

// Owns independently opened SQLite databases and tracks the selected connection.
// Descriptors are session-scoped; persistence belongs to the application settings layer.
class DatabaseCollection final {
public:
    [[nodiscard]] std::optional<DatabaseError> open(const std::filesystem::path& path,
                                                    std::string displayName = {});
    [[nodiscard]] bool select(const std::filesystem::path& path);
    [[nodiscard]] bool close(const std::filesystem::path& path);
    void closeAll() noexcept;
    [[nodiscard]] std::size_t size() const noexcept { return entries_.size(); }
    [[nodiscard]] std::optional<std::size_t> selectedIndex() const noexcept { return selected_; }
    [[nodiscard]] Database* selected() noexcept;
    [[nodiscard]] const Database* selected() const noexcept;
    [[nodiscard]] std::vector<DatabaseDescriptor> descriptors() const;

private:
    struct Entry {
        DatabaseDescriptor descriptor;
        std::unique_ptr<Database> database;
    };
    [[nodiscard]] std::optional<std::size_t> find(const std::filesystem::path& path) const;
    std::vector<Entry> entries_;
    std::optional<std::size_t> selected_;
};

} // namespace zelyrachess::database
