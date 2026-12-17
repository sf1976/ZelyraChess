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

} // namespace zelyrachess::database
