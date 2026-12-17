#include "database/database_collection.h"

#include <algorithm>
#include <utility>

namespace zelyrachess::database {
namespace {

bool pathsEqual(const std::filesystem::path& left, const std::filesystem::path& right) {
    std::error_code ec;
    if (std::filesystem::exists(left, ec) && !ec && std::filesystem::exists(right, ec) && !ec)
        return std::filesystem::equivalent(left, right, ec) && !ec;
    const auto absoluteLeft = std::filesystem::absolute(left, ec).lexically_normal();
    if (ec) return left.lexically_normal() == right.lexically_normal();
    const auto absoluteRight = std::filesystem::absolute(right, ec).lexically_normal();
    return ec ? absoluteLeft == right.lexically_normal() : absoluteLeft == absoluteRight;
}

} // namespace

std::optional<DatabaseError> DatabaseCollection::open(const std::filesystem::path& path, std::string displayName) {
    if (path.empty()) return DatabaseError{ErrorCode::InvalidPath, 0, "Database path is empty."};
    if (const auto existing = find(path)) {
        selected_ = *existing;
        if (!displayName.empty()) entries_[*existing].descriptor.displayName = std::move(displayName);
        return std::nullopt;
    }
    auto database = std::make_unique<Database>();
    if (const auto failure = database->open(path)) return failure;
    if (displayName.empty()) {
        displayName = path.filename().string();
        if (displayName.empty()) displayName = path.string();
    }
    entries_.push_back(Entry{DatabaseDescriptor{path, std::move(displayName)}, std::move(database)});
    selected_ = entries_.size() - 1;
    return std::nullopt;
}

bool DatabaseCollection::select(const std::filesystem::path& path) {
    const auto index = find(path);
    if (!index) return false;
    selected_ = *index;
    return true;
}

bool DatabaseCollection::close(const std::filesystem::path& path) {
    const auto index = find(path);
    if (!index) return false;
    const auto removed = *index;
    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(removed));
    if (entries_.empty()) selected_.reset();
    else if (!selected_) selected_ = std::min(removed, entries_.size() - 1);
    else if (*selected_ == removed) selected_ = std::min(removed, entries_.size() - 1);
    else if (*selected_ > removed) --*selected_;
    return true;
}

void DatabaseCollection::closeAll() noexcept {
    entries_.clear();
    selected_.reset();
}

Database* DatabaseCollection::selected() noexcept {
    return selected_ && *selected_ < entries_.size() ? entries_[*selected_].database.get() : nullptr;
}

const Database* DatabaseCollection::selected() const noexcept {
    return selected_ && *selected_ < entries_.size() ? entries_[*selected_].database.get() : nullptr;
}

std::vector<DatabaseDescriptor> DatabaseCollection::descriptors() const {
    std::vector<DatabaseDescriptor> result;
    result.reserve(entries_.size());
    for (const auto& entry : entries_) result.push_back(entry.descriptor);
    return result;
}

std::optional<std::size_t> DatabaseCollection::find(const std::filesystem::path& path) const {
    const auto it = std::find_if(entries_.begin(), entries_.end(), [&](const Entry& entry) {
        return pathsEqual(entry.descriptor.path, path);
    });
    if (it == entries_.end()) return std::nullopt;
    return static_cast<std::size_t>(std::distance(entries_.begin(), it));
}

} // namespace zelyrachess::database
