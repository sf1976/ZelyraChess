#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace zelyrachess::database {

enum class StoredScoreType { Centipawns, Mate };

struct EngineAnalysisRecord {
    std::int64_t gameId = 0;
    std::uint32_t ply = 0;
    std::string positionFen;
    bool chess960 = false;
    std::string engineFingerprint;
    std::uint16_t depth = 0;
    std::uint8_t multiPv = 1;
    StoredScoreType scoreType = StoredScoreType::Centipawns;
    std::int32_t scoreWhite = 0;
    std::string principalVariationJson;
    std::string infoJson;
    std::string provenanceJson;
};

struct EngineAnalysisWriteReport {
    std::size_t recordsWritten = 0;
    std::string error;
};

struct EngineAnalysisReadReport {
    std::vector<EngineAnalysisRecord> records;
    std::string error;
};

struct EnginePlyComparison {
    std::uint32_t ply = 0;
    std::vector<EngineAnalysisRecord> bestPerEngine;
    std::int32_t maxScoreSpreadCp = 0;
};

class Database;

[[nodiscard]] EngineAnalysisReadReport loadEngineAnalysisForGame(const Database& database, std::int64_t gameId);
[[nodiscard]] std::vector<EnginePlyComparison> compareEngineAnalysesForGame(const Database& database, std::int64_t gameId);

} // namespace zelyrachess::database
