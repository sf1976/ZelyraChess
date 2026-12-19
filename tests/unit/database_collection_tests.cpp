#include "database/database_collection.h"

#include <filesystem>
#include <iostream>
#include <string>
#include <unistd.h>

using zelyrachess::database::DatabaseCollection;

namespace {
int failures = 0;
void check(const char* label, bool passed) {
    std::cout << (passed ? "PASS: " : "FAIL: ") << label << '\n';
    if (!passed) ++failures;
}
}

int main() {
    const auto root = std::filesystem::temp_directory_path() /
        ("zelyra-db-collection-" + std::to_string(static_cast<long long>(::getpid())));
    std::error_code ec;
    std::filesystem::remove_all(root, ec);
    std::filesystem::create_directories(root);
    const auto first = root / "first.sqlite";
    const auto second = root / "second.sqlite";

    DatabaseCollection collection;
    check("collection starts empty", collection.size() == 0 && collection.selected() == nullptr);
    const auto firstOpen = collection.open(first, "Opening prep");
    auto* firstDb = collection.selected();
    bool firstSeeded = firstDb && !firstDb->executeSql("INSERT INTO database_metadata(key,value) VALUES ('owner','first')");
    const auto secondOpen = collection.open(second, "Tournament archive");
    auto* secondDb = collection.selected();
    bool secondSeeded = secondDb && !secondDb->executeSql("INSERT INTO database_metadata(key,value) VALUES ('owner','second')");
    check("two databases remain independently open and selectable", !firstOpen && !secondOpen && firstSeeded &&
          secondSeeded && collection.size() == 2 && collection.selected() == secondDb);
    check("selecting an already open database reuses its connection", collection.select(first) &&
          collection.selected() == firstDb && collection.size() == 2);
    check("opening an equivalent path selects without adding a duplicate", !collection.open(root / "." / "first.sqlite") && collection.size() == 2);
    const auto descriptors = collection.descriptors();
    check("database labels and paths are enumerable", descriptors.size() == 2 && descriptors[0].displayName == "Opening prep" &&
          descriptors[1].displayName == "Tournament archive");
    check("closing selected database selects a remaining database", collection.close(first) && collection.size() == 1 &&
          collection.selected() != nullptr && collection.selected()->path() == second);
    check("closing final database clears active selection", collection.close(second) && collection.size() == 0 &&
          collection.selected() == nullptr && !collection.selectedIndex());
    check("unknown database selection and close are harmless", !collection.select(first) && !collection.close(first));

    std::filesystem::remove_all(root, ec);
    return failures == 0 ? 0 : 1;
}
