#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace zelyrachess::database {

struct SharedGameRecord {
    std::int64_t id = 0;
    std::string pgn;
    std::string viewerUrl;
    std::int64_t sharedAtUnixMs = 0;
};

struct SharedGamesError {
    std::string message;
};

// Small, private per-user SQLite database; independent of imported game databases.
class SharedGamesStore final {
public:
    [[nodiscard]] static std::optional<SharedGamesError> save(
        const std::filesystem::path& path, std::string_view pgn, std::string_view viewerUrl);
    [[nodiscard]] static std::optional<SharedGamesError> list(
        const std::filesystem::path& path, std::vector<SharedGameRecord>& records);
    [[nodiscard]] static std::optional<SharedGamesError> remove(
        const std::filesystem::path& path, std::int64_t id);
};

} // namespace zelyrachess::database
