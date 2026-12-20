#pragma once

#include "engine/uci/engine_registry.h"
#include "training/studio.h"

#include <atomic>
#include <expected>

namespace zelyrachess::training {

struct Probe {
    std::optional<chess::Move> best;
    std::vector<Candidate> candidates;
    std::optional<analysis::Evaluation> score;
    std::optional<int> appliedElo;
    QString engine;
};

struct PracticeAnswer {
    Probe response;
    std::optional<chess::Move> suggestion;
    analysis::MoveQuality quality = analysis::MoveQuality::Unknown;
};

[[nodiscard]] std::expected<Probe, QString> analyzeForTraining(const engine::EngineProfile& profile,
    const chess::Position& position, const std::atomic_bool& stop);
[[nodiscard]] std::expected<Exercise, QString> reviewGameMove(const engine::EngineProfile& profile,
    const chess::Position& before, const chess::Move& move, unsigned ply, const std::atomic_bool& stop);
[[nodiscard]] std::expected<PracticeAnswer, QString> practiceTurn(const engine::EngineProfile& profile,
    const chess::Position& position, std::optional<chess::Position> before,
    std::optional<int> elo, const std::atomic_bool& stop, bool evaluateOnly = false);

} // namespace zelyrachess::training
