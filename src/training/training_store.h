#pragma once

#include "training/studio.h"

#include <QString>

#include <expected>

namespace zelyrachess::training {
inline constexpr std::size_t trainingLibraryLimit = 512;

struct Profile {
    QString name;
    unsigned dailyGoal = 6;
    unsigned targetSeconds = 30;
    std::vector<Exercise> library;
    std::vector<Attempt> history;
    unsigned revision = 0;
};

[[nodiscard]] std::expected<Profile, QString> loadProfile(const QString& path);
[[nodiscard]] std::expected<Profile, QString> saveProfile(const QString& path, Profile profile);
[[nodiscard]] std::expected<notation::PgnGame, QString> loadTrainingPgn(const QString& path);
[[nodiscard]] std::string exerciseId(const Exercise& exercise);

} // namespace zelyrachess::training
