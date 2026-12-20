#pragma once

#include "core/chess/position.h"

#include <expected>
#include <span>

namespace zelyrachess::notation {

inline constexpr std::size_t epdMaxBytes = 1024 * 1024;
inline constexpr std::size_t epdMaxLines = 1000;
inline constexpr std::size_t epdMaxLineBytes = 4096;

struct EpdRecord {
    chess::Position position;
    std::vector<chess::Move> bestMoves;
    std::vector<chess::Move> avoidMoves;
    std::optional<std::string> id;
    std::optional<std::string> comment;
};

struct EpdError {
    enum class Reason { Limit, Empty, Position, Operation, Unsupported, Duplicate, Operand, Move } reason;
    std::size_t line = 0;
};

[[nodiscard]] std::expected<EpdRecord, EpdError::Reason> parseEpdRecord(std::string_view text);
[[nodiscard]] std::expected<std::vector<EpdRecord>, EpdError> parseEpd(std::string_view text);
[[nodiscard]] std::optional<std::string> formatEpdRecord(const EpdRecord& record);
[[nodiscard]] std::optional<std::string> formatEpd(std::span<const EpdRecord> records);
[[nodiscard]] std::optional<std::string> formatPositionTestCsv(std::span<const EpdRecord> records);

} // namespace zelyrachess::notation
