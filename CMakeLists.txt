cmake_minimum_required(VERSION 3.25)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" ZELYRACHESS_PROJECT_VERSION LIMIT_COUNT 1)
if(NOT ZELYRACHESS_PROJECT_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+(\\.[0-9]+)?$")
  message(FATAL_ERROR "VERSION must contain MAJOR.MINOR.PATCH and an optional fourth patch component")
endif()
project(ZelyraChess VERSION "${ZELYRACHESS_PROJECT_VERSION}" LANGUAGES C CXX)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(CTest)
include(GNUInstallDirs)
option(ZELYRACHESS_BUILD_FUZZERS "Build coverage-guided fuzz targets (Clang only)" OFF)
if(ZELYRACHESS_BUILD_FUZZERS)
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "Coverage-guided fuzzing requires Clang and libFuzzer")
  endif()
  add_executable(fen_fuzzer tests/fuzz/fen_fuzzer.cpp src/core/chess/position.cpp)
  target_include_directories(fen_fuzzer PRIVATE src)
  target_compile_options(fen_fuzzer PRIVATE -Wall -Wextra -Wpedantic -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
  target_link_options(fen_fuzzer PRIVATE -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all)
  add_executable(session_fuzzer tests/fuzz/session_fuzzer.cpp src/core/chess/position.cpp src/core/game/game.cpp src/core/game/session.cpp src/core/notation/uci.cpp src/core/notation/san.cpp)
  target_include_directories(session_fuzzer PRIVATE src)
  target_compile_options(session_fuzzer PRIVATE -Wall -Wextra -Wpedantic -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
  target_link_options(session_fuzzer PRIVATE -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all)
  add_executable(pgn_fuzzer tests/fuzz/pgn_fuzzer.cpp src/core/chess/position.cpp src/core/notation/san.cpp src/core/notation/pgn.cpp)
  target_include_directories(pgn_fuzzer PRIVATE src)
  target_compile_options(pgn_fuzzer PRIVATE -Wall -Wextra -Wpedantic -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
  target_link_options(pgn_fuzzer PRIVATE -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all)
endif()
option(ZELYRACHESS_SANITIZERS "Enable address and undefined-behavior sanitizers" OFF)
if(ZELYRACHESS_SANITIZERS)
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    message(FATAL_ERROR "Sanitizers require GCC or Clang")
  endif()
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()
find_package(Threads REQUIRED)
add_library(zelyrachess_core src/core/chess/position.cpp src/core/chess/position_key.cpp src/core/game/game.cpp src/core/game/session.cpp src/core/game/time_control.cpp src/core/notation/uci.cpp src/core/notation/san.cpp src/core/notation/pgn.cpp src/core/notation/game_pgn.cpp src/analysis/move_quality.cpp)
target_sources(zelyrachess_core PRIVATE src/core/game/game_preset.cpp src/core/notation/epd.cpp)
target_include_directories(zelyrachess_core PUBLIC src)
target_compile_options(zelyrachess_core PRIVATE -Wall -Wextra -Wpedantic)
add_library(zelyrachess_fathom STATIC
  src/third_party/fathom/tbprobe.c
  src/third_party/fathom/tbprobe.h
  src/third_party/fathom/tbconfig.h
  src/third_party/fathom/stdendian.h)
target_include_directories(zelyrachess_fathom PUBLIC src/third_party/fathom)
target_link_libraries(zelyrachess_fathom PUBLIC Threads::Threads)
add_library(zelyrachess_tablebase src/tablebase/syzygy.cpp src/tablebase/syzygy.h)
target_include_directories(zelyrachess_tablebase PUBLIC src)
target_link_libraries(zelyrachess_tablebase PUBLIC zelyrachess_core zelyrachess_fathom)
target_compile_options(zelyrachess_tablebase PRIVATE -Wall -Wextra -Wpedantic)
add_library(zelyrachess_opening src/opening/opening_catalog.cpp src/opening/opening_catalog.h
  src/opening/polyglot_book.cpp src/opening/polyglot_book.h src/opening/polyglot_random.h
  src/opening/repertoire.cpp src/opening/repertoire.h
  src/opening/book_workspace.cpp src/opening/book_workspace.h)
target_include_directories(zelyrachess_opening PUBLIC src)
target_link_libraries(zelyrachess_opening PUBLIC zelyrachess_core)
target_compile_options(zelyrachess_opening PRIVATE -Wall -Wextra -Wpedantic)
add_executable(zelyrachess_generate_default_opening_book EXCLUDE_FROM_ALL tools/generate-default-opening-book.cpp)
target_link_libraries(zelyrachess_generate_default_opening_book PRIVATE zelyrachess_opening)
target_compile_options(zelyrachess_generate_default_opening_book PRIVATE -Wall -Wextra -Wpedantic)
add_custom_target(regenerate_default_opening_book
  COMMAND $<TARGET_FILE:zelyrachess_generate_default_opening_book>
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/openings/default.bin"
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/openings/lichess/a.tsv"
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/openings/lichess/b.tsv"
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/openings/lichess/c.tsv"
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/openings/lichess/d.tsv"
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/openings/lichess/e.tsv"
  DEPENDS zelyrachess_generate_default_opening_book
  VERBATIM)
add_library(zelyrachess_tournament
  src/tournament/tournament_plan.cpp src/tournament/tournament_plan.h
  src/tournament/statistics.cpp src/tournament/statistics.h)
target_include_directories(zelyrachess_tournament PUBLIC src)
target_compile_options(zelyrachess_tournament PRIVATE -Wall -Wextra -Wpedantic)
add_library(zelyrachess_training src/training/studio.cpp src/training/studio.h)
set(training_puzzles "${CMAKE_CURRENT_SOURCE_DIR}/resources/training/lichess-500-tactics.epd")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${training_puzzles}")
file(READ "${training_puzzles}" ZELYRACHESS_TRAINING_PUZZLES)
configure_file(cmake/training_puzzles.h.in "${CMAKE_CURRENT_BINARY_DIR}/generated/training_puzzles.h" @ONLY)
target_include_directories(zelyrachess_training PUBLIC src PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_link_libraries(zelyrachess_training PUBLIC zelyrachess_core)
target_compile_options(zelyrachess_training PRIVATE -Wall -Wextra -Wpedantic)
find_package(SQLite3 3.35 REQUIRED)
find_package(OpenSSL 3.0 REQUIRED COMPONENTS Crypto)
set(ZELYRACHESS_DB_MIGRATION_FILES
  "${CMAKE_CURRENT_SOURCE_DIR}/database/upgrades/0001_initial.sql"
  "${CMAKE_CURRENT_SOURCE_DIR}/database/upgrades/0002_import_lookup_indexes.sql"
  "${CMAKE_CURRENT_SOURCE_DIR}/database/upgrades/0003_position_index.sql"
  "${CMAKE_CURRENT_SOURCE_DIR}/database/upgrades/0004_saved_filters.sql"
  "${CMAKE_CURRENT_SOURCE_DIR}/database/upgrades/0005_pending_position_index.sql"
  "${CMAKE_CURRENT_SOURCE_DIR}/database/upgrades/0006_pgn_import_progress.sql"
  "${CMAKE_CURRENT_SOURCE_DIR}/database/upgrades/0007_pgn_parser_revision.sql"
  "${CMAKE_CURRENT_SOURCE_DIR}/database/upgrades/0008_scid_database_extensions.sql")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${ZELYRACHESS_DB_MIGRATION_FILES})
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/database/upgrades/0001_initial.sql" ZELYRACHESS_DB_MIGRATION_0001)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/database/upgrades/0002_import_lookup_indexes.sql" ZELYRACHESS_DB_MIGRATION_0002)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/database/upgrades/0003_position_index.sql" ZELYRACHESS_DB_MIGRATION_0003)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/database/upgrades/0004_saved_filters.sql" ZELYRACHESS_DB_MIGRATION_0004)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/database/upgrades/0005_pending_position_index.sql" ZELYRACHESS_DB_MIGRATION_0005)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/database/upgrades/0006_pgn_import_progress.sql" ZELYRACHESS_DB_MIGRATION_0006)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/database/upgrades/0007_pgn_parser_revision.sql" ZELYRACHESS_DB_MIGRATION_0007)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/database/upgrades/0008_scid_database_extensions.sql" ZELYRACHESS_DB_MIGRATION_0008)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
configure_file(cmake/database_migrations.h.in
  "${CMAKE_CURRENT_BINARY_DIR}/generated/database_migrations.h" @ONLY)
add_library(zelyrachess_database src/database/database.cpp src/database/database.h src/database/database_collection.cpp src/database/database_collection.h src/database/database_maintenance.cpp src/database/database_maintenance.h src/database/duplicate_detector.cpp src/database/duplicate_detector.h src/database/player_encyclopedia.cpp src/database/player_encyclopedia.h src/database/engine_analysis.cpp src/database/engine_analysis.h src/database/pgn_import.cpp src/database/pgn_import.h src/database/game_search.cpp src/database/game_search.h src/database/position_search.cpp src/database/position_search.h src/database/shared_games_store.cpp src/database/shared_games_store.h)
target_include_directories(zelyrachess_database PUBLIC src PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_link_libraries(zelyrachess_database PUBLIC SQLite::SQLite3 OpenSSL::Crypto PRIVATE zelyrachess_core)
target_compile_options(zelyrachess_database PRIVATE -Wall -Wextra -Wpedantic)
add_library(zelyrachess_opening_analysis src/analysis/opponent_preparation.cpp src/analysis/opponent_preparation.h)
target_include_directories(zelyrachess_opening_analysis PUBLIC src)
target_link_libraries(zelyrachess_opening_analysis PUBLIC zelyrachess_opening PRIVATE zelyrachess_database)
target_compile_options(zelyrachess_opening_analysis PRIVATE -Wall -Wextra -Wpedantic)
option(ZELYRACHESS_BUILD_GUI "Build the Qt desktop application" ON)
set(ZELYRACHESS_PAYPAL_ME_URL "https://paypal.me/siedelmann" CACHE STRING
  "PayPal.Me link for voluntary support; set empty to disable support UI")
if(NOT ZELYRACHESS_PAYPAL_ME_URL STREQUAL "" AND
   NOT ZELYRACHESS_PAYPAL_ME_URL MATCHES "^https://paypal\\.me/[A-Za-z0-9._-]+/?$")
  message(FATAL_ERROR "ZELYRACHESS_PAYPAL_ME_URL must be empty or a single HTTPS PayPal.Me profile URL")
endif()
if(ZELYRACHESS_BUILD_GUI)
  find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Svg Concurrent Network)
  find_package(Qt6 "${Qt6_VERSION}" EXACT QUIET COMPONENTS Multimedia)
  if(NOT TARGET Qt6::Multimedia)
    message(FATAL_ERROR
      "Qt Multimedia for Qt ${Qt6_VERSION} is required for ZelyraChess game sounds.\n"
      "On Debian or Ubuntu, install the development package before retrying the update:\n"
      "  sudo apt update\n"
      "  sudo apt install qt6-multimedia-dev\n"
      "For a separate Qt SDK, install its matching Qt Multimedia module.")
  endif()
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(LIBZIP REQUIRED IMPORTED_TARGET libzip>=1.7)
  set(ZELYRACHESS_OFFICIAL_KEY_FILE "${CMAKE_CURRENT_SOURCE_DIR}/config/zelyrachess-official-publisher.zkey")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ZELYRACHESS_OFFICIAL_KEY_FILE}")
  file(READ "${ZELYRACHESS_OFFICIAL_KEY_FILE}" ZELYRACHESS_OFFICIAL_PACKAGE_KEY)
  string(JSON ZELYRACHESS_OFFICIAL_PACKAGE_KEY_ID GET "${ZELYRACHESS_OFFICIAL_PACKAGE_KEY}" keyId)
  string(JSON ZELYRACHESS_OFFICIAL_PACKAGE_PUBLIC_KEY GET "${ZELYRACHESS_OFFICIAL_PACKAGE_KEY}" publicKey)
  configure_file(cmake/official_publisher_config.h.in generated/official_publisher_config.h @ONLY)
  add_library(zelyrachess_packages
    src/packages/package_manifest.cpp
    src/packages/package_manifest.h
    src/packages/package_archive.cpp
    src/packages/package_archive.h
    src/packages/package_trust_store.cpp
    src/packages/package_trust_store.h
    src/packages/package_catalog.cpp
    src/packages/package_catalog.h)
  target_include_directories(zelyrachess_packages PUBLIC src PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
  target_link_libraries(zelyrachess_packages PUBLIC Qt6::Core PRIVATE OpenSSL::Crypto PkgConfig::LIBZIP)
  target_compile_options(zelyrachess_packages PRIVATE -Wall -Wextra -Wpedantic)
  if(ZELYRACHESS_BUILD_FUZZERS)
    add_executable(package_catalog_fuzzer tests/fuzz/package_catalog_fuzzer.cpp
      src/packages/package_catalog.cpp src/packages/package_manifest.cpp src/packages/package_trust_store.cpp)
    target_include_directories(package_catalog_fuzzer PRIVATE src "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_link_libraries(package_catalog_fuzzer PRIVATE Qt6::Core OpenSSL::Crypto)
    target_compile_options(package_catalog_fuzzer PRIVATE -Wall -Wextra -Wpedantic
      -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    target_link_options(package_catalog_fuzzer PRIVATE -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all)
  endif()
  add_library(zelyrachess_package_install
    src/packages/package_install.cpp src/packages/package_install.h
    src/packages/package_store.cpp src/packages/package_store.h
    src/packages/package_download.cpp src/packages/package_download.h
    src/packages/library_catalog.cpp src/packages/library_catalog.h
    src/tablebase/optional_package.cpp src/tablebase/optional_package.h)
  target_include_directories(zelyrachess_package_install PUBLIC src)
  target_link_libraries(zelyrachess_package_install PUBLIC zelyrachess_packages zelyrachess_database Qt6::Core Qt6::Network
    PRIVATE PkgConfig::LIBZIP)
  target_compile_options(zelyrachess_package_install PRIVATE -Wall -Wextra -Wpedantic)
  add_library(zelyrachess_engine
    src/analysis/analysis_cache.cpp src/analysis/analysis_cache.h
    src/engine/uci/database_analysis_plan.cpp src/engine/uci/database_analysis_plan.h
    src/engine/uci/database_batch_analyzer.cpp src/engine/uci/database_batch_analyzer.h
    src/engine/uci/uci_process.cpp src/engine/uci/uci_process.h
    src/engine/uci/analysis_manager.cpp src/engine/uci/analysis_manager.h
    src/engine/uci/analysis_queue.cpp src/engine/uci/analysis_queue.h
    src/engine/uci/engine_match.cpp src/engine/uci/engine_match.h
    src/engine/uci/uci_info.cpp src/engine/uci/uci_info.h
    src/engine/uci/engine_registry.h)
  set_target_properties(zelyrachess_engine PROPERTIES AUTOMOC ON)
  target_include_directories(zelyrachess_engine PUBLIC src)
  target_link_libraries(zelyrachess_engine PUBLIC zelyrachess_core zelyrachess_database Qt6::Core Qt6::Concurrent)
  target_compile_options(zelyrachess_engine PRIVATE -Wall -Wextra -Wpedantic)

  add_library(zelyrachess_advisors
    src/ui/opening/opening_sources.cpp src/ui/opening/opening_sources.h
    src/ui/opening/opening_dialog.cpp src/ui/opening/opening_dialog.h
    src/ui/tablebase/endgame_dialog.cpp src/ui/tablebase/endgame_dialog.h)
  set_target_properties(zelyrachess_advisors PROPERTIES AUTOMOC ON)
  target_include_directories(zelyrachess_advisors PUBLIC src)
  target_link_libraries(zelyrachess_advisors PUBLIC zelyrachess_opening zelyrachess_tablebase Qt6::Widgets Qt6::Network
    PRIVATE zelyrachess_database Qt6::Concurrent Qt6::Svg)
  target_compile_options(zelyrachess_advisors PRIVATE -Wall -Wextra -Wpedantic)
  add_library(zelyrachess_training_services
    src/training/training_store.cpp src/training/training_store.h
    src/training/coach_engine.cpp src/training/coach_engine.h)
  target_include_directories(zelyrachess_training_services PUBLIC src)
  target_link_libraries(zelyrachess_training_services PUBLIC zelyrachess_training zelyrachess_engine Qt6::Core)
  target_compile_options(zelyrachess_training_services PRIVATE -Wall -Wextra -Wpedantic)
  add_library(zelyrachess_engine_lab
    src/tournament/lab_session.cpp src/tournament/lab_session.h
    src/tournament/lab_runner.cpp src/tournament/lab_runner.h)
  target_include_directories(zelyrachess_engine_lab PUBLIC src)
  target_link_libraries(zelyrachess_engine_lab PUBLIC zelyrachess_tournament zelyrachess_core Qt6::Core PRIVATE zelyrachess_engine Threads::Threads)
  target_compile_options(zelyrachess_engine_lab PRIVATE -Wall -Wextra -Wpedantic)
  add_library(zelyrachess_lab_ui src/ui/tournament/lab_dialog.cpp src/ui/tournament/lab_dialog.h)
  set_target_properties(zelyrachess_lab_ui PROPERTIES AUTOMOC ON)
  target_include_directories(zelyrachess_lab_ui PUBLIC src)
  target_link_libraries(zelyrachess_lab_ui PUBLIC zelyrachess_engine_lab Qt6::Widgets PRIVATE Qt6::Concurrent)
  target_compile_options(zelyrachess_lab_ui PRIVATE -Wall -Wextra -Wpedantic)
  add_library(zelyrachess_training_ui src/ui/training/training_dialog.cpp src/ui/training/training_dialog.h)
  set_target_properties(zelyrachess_training_ui PROPERTIES AUTOMOC ON)
  target_include_directories(zelyrachess_training_ui PUBLIC src)
  target_link_libraries(zelyrachess_training_ui PUBLIC zelyrachess_training_services Qt6::Widgets PRIVATE Qt6::Concurrent Qt6::Svg)
  target_compile_options(zelyrachess_training_ui PRIVATE -Wall -Wextra -Wpedantic)
  file(RELATIVE_PATH ZELYRACHESS_INSTALLED_TRANSLATIONS_RELATIVE
    "${CMAKE_INSTALL_FULL_BINDIR}" "${CMAKE_INSTALL_FULL_DATADIR}/zelyrachess/translations")
  configure_file(cmake/runtime_paths.h.in "${CMAKE_CURRENT_BINARY_DIR}/generated/runtime_paths.h" @ONLY)
  configure_file(cmake/support_config.h.in "${CMAKE_CURRENT_BINARY_DIR}/generated/support_config.h" @ONLY)
  find_program(ZELYRACHESS_LRELEASE NAMES lrelease lrelease-qt6 HINTS "${QT6_INSTALL_PREFIX}/lib/qt6/bin" /usr/lib/qt6/bin REQUIRED)
  set(ZELYRACHESS_TRANSLATIONS)
  foreach(lang de fr es)
    set(_qm "${CMAKE_CURRENT_BINARY_DIR}/translations/zelyrachess_${lang}.qm")
    add_custom_command(OUTPUT "${_qm}"
      COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/translations"
      COMMAND "${ZELYRACHESS_LRELEASE}" "${CMAKE_CURRENT_SOURCE_DIR}/resources/translations/zelyrachess_${lang}.ts" -qm "${_qm}"
      DEPENDS "resources/translations/zelyrachess_${lang}.ts" VERBATIM)
    list(APPEND ZELYRACHESS_TRANSLATIONS "${_qm}")
  endforeach()
  add_custom_target(zelyrachess_translations ALL DEPENDS ${ZELYRACHESS_TRANSLATIONS})
  set(ZELYRACHESS_PIECES)
  foreach(color w b)
    foreach(piece K Q R B N P)
      foreach(directory "" "cburnett/" "merida/")
        list(APPEND ZELYRACHESS_PIECES "${CMAKE_CURRENT_SOURCE_DIR}/resources/pieces/${directory}${color}${piece}.svg")
      endforeach()
    endforeach()
  endforeach()
  function(zelyrachess_add_piece_resources target)
    qt_add_resources(${target} zelyrachess_pieces PREFIX "/zelyrachess"
      BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources" FILES ${ZELYRACHESS_PIECES})
  endfunction()
  set(ZELYRACHESS_OPENING_DATA)
  foreach(part a b c d e)
    list(APPEND ZELYRACHESS_OPENING_DATA "${CMAKE_CURRENT_SOURCE_DIR}/resources/openings/lichess/${part}.tsv")
  endforeach()
  function(zelyrachess_add_opening_resources target)
    qt_add_resources(${target} zelyrachess_openings PREFIX "/zelyrachess/openings"
      BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources/openings/lichess" FILES ${ZELYRACHESS_OPENING_DATA})
    qt_add_resources(${target} zelyrachess_default_opening_book PREFIX "/zelyrachess/openings"
      BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources/openings"
      FILES "${CMAKE_CURRENT_SOURCE_DIR}/resources/openings/default.bin"
            "${CMAKE_CURRENT_SOURCE_DIR}/resources/openings/default-book-manifest.json")
  endfunction()
  function(zelyrachess_add_default_layout_resource target)
    qt_add_resources(${target} zelyrachess_default_layout PREFIX "/zelyrachess/config"
      BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources/config"
      FILES "${CMAKE_CURRENT_SOURCE_DIR}/resources/config/default-docks-v2.bin")
  endfunction()
  function(zelyrachess_add_package_config_resource target)
    qt_add_resources(${target} zelyrachess_package_config PREFIX "/zelyrachess/packages"
      BASE "${CMAKE_CURRENT_SOURCE_DIR}/config"
      FILES "${CMAKE_CURRENT_SOURCE_DIR}/config/data-sources.json")
  endfunction()
  add_executable(zelyrachess src/app/main.cpp)
  target_sources(zelyrachess PRIVATE src/ui/library/game_search_dialog.cpp src/ui/library/position_search_dialog.cpp)
  zelyrachess_add_piece_resources(zelyrachess)
  zelyrachess_add_opening_resources(zelyrachess)
  zelyrachess_add_default_layout_resource(zelyrachess)
  zelyrachess_add_package_config_resource(zelyrachess)
  qt_add_resources(zelyrachess zelyrachess_syzygy_package PREFIX "/zelyrachess/tablebases/syzygy-5"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources/tablebases/syzygy-5"
    FILES
      "${CMAKE_CURRENT_SOURCE_DIR}/resources/tablebases/syzygy-5/package-descriptor.json"
      "${CMAKE_CURRENT_SOURCE_DIR}/resources/tablebases/syzygy-5/source-manifest.json")
  add_dependencies(zelyrachess zelyrachess_translations)
  target_include_directories(zelyrachess PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
  target_compile_definitions(zelyrachess PRIVATE ZELYRACHESS_UPDATE_SCRIPT_SOURCE="${CMAKE_CURRENT_SOURCE_DIR}/scripts/update-from-github.sh")
  target_compile_definitions(zelyrachess PRIVATE ZELYRACHESS_BUILTIN_SYZYGY_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/resources/tablebases/syzygy-3-4")

  target_link_libraries(zelyrachess PRIVATE zelyrachess_advisors zelyrachess_core zelyrachess_tablebase zelyrachess_opening zelyrachess_opening_analysis zelyrachess_engine zelyrachess_packages zelyrachess_package_install zelyrachess_database PkgConfig::LIBZIP Qt6::Widgets Qt6::Svg Qt6::Concurrent Qt6::Network)
  target_compile_definitions(zelyrachess PRIVATE ZELYRACHESS_GAME_AUDIO)
  target_link_libraries(zelyrachess PRIVATE Qt6::Multimedia)
  qt_add_resources(zelyrachess zelyrachess_sounds PREFIX "/zelyrachess/sounds"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources/sounds"
    FILES resources/sounds/move.wav resources/sounds/capture.wav
          resources/sounds/check.wav resources/sounds/checkmate.wav)
  qt_add_resources(zelyrachess zelyrachess_icons PREFIX "/zelyrachess/icons"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons"
    FILES
      resources/icons/zelyrachess.svg
      resources/icons/spin-up-light.svg
      resources/icons/spin-down-light.svg
      resources/icons/spin-up-dark.svg
      resources/icons/spin-down-dark.svg
      resources/icons/hicolor/16x16/apps/zelyrachess.png
      resources/icons/hicolor/24x24/apps/zelyrachess.png
      resources/icons/hicolor/32x32/apps/zelyrachess.png
      resources/icons/hicolor/48x48/apps/zelyrachess.png
      resources/icons/hicolor/64x64/apps/zelyrachess.png
      resources/icons/hicolor/128x128/apps/zelyrachess.png
      resources/icons/hicolor/256x256/apps/zelyrachess.png
      resources/icons/hicolor/512x512/apps/zelyrachess.png)
  target_sources(zelyrachess PRIVATE src/ui/board/position_tests_dialog.cpp src/ui/board/workspace_controller.cpp)
  target_link_libraries(zelyrachess PRIVATE zelyrachess_lab_ui zelyrachess_training_ui)
  if(BUILD_TESTING)
    add_test(NAME application_version COMMAND zelyrachess --version)
    set_tests_properties(application_version PROPERTIES
      PASS_REGULAR_EXPRESSION "ZelyraChess ${PROJECT_VERSION}")
  endif()
  install(TARGETS zelyrachess RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
  install(FILES ${ZELYRACHESS_TRANSLATIONS} DESTINATION "${CMAKE_INSTALL_DATADIR}/zelyrachess/translations")
  install(FILES packaging/linux/zelyrachess.desktop DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
  install(FILES packaging/linux/eu.zelyra.ZelyraChess.metainfo.xml DESTINATION "${CMAKE_INSTALL_DATADIR}/metainfo")
  install(FILES packaging/linux/copyright DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/zelyrachess")
  install(FILES resources/icons/zelyrachess.svg DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps")
  foreach(_icon_size 16 24 32 48 64 128 256 512)
    install(FILES "resources/icons/hicolor/${_icon_size}x${_icon_size}/apps/zelyrachess.png"
      DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/${_icon_size}x${_icon_size}/apps")
  endforeach()
  install(FILES resources/icons/hicolor/256x256/apps/zelyrachess.png
    DESTINATION "${CMAKE_INSTALL_DATADIR}/pixmaps")
  install(FILES LICENSE THIRD_PARTY_LICENSES.md
    resources/openings/lichess/COPYING.txt resources/pieces/COPYING-GPL-2.0.txt
    DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/zelyrachess")
  install(FILES resources/openings/lichess/manifest.json
    DESTINATION "${CMAKE_INSTALL_DATADIR}/zelyrachess/openings/lichess")
  install(FILES resources/openings/default.bin resources/openings/default-book-manifest.json
    DESTINATION "${CMAKE_INSTALL_DATADIR}/zelyrachess/openings")
  install(DIRECTORY resources/tablebases/syzygy-3-4/
    DESTINATION "${CMAKE_INSTALL_DATADIR}/zelyrachess/tablebases/syzygy-3-4"
    FILES_MATCHING PATTERN "*.rtbw" PATTERN "*.rtbz" PATTERN "manifest.json" PATTERN "README.md")
  install(PROGRAMS scripts/update-from-github.sh
    DESTINATION "${CMAKE_INSTALL_DATADIR}/zelyrachess/scripts")
  install(FILES config/data-sources.json config/package-manifest-v1.schema.json
    config/package-publisher-key-v1.schema.json config/zelyrachess-official-publisher.zkey
    config/package-catalog-v1.schema.json
    DESTINATION "${CMAKE_INSTALL_DATADIR}/zelyrachess/packages")
  set(CPACK_GENERATOR "DEB")
  set(CPACK_PACKAGE_NAME "zelyrachess")
  set(CPACK_PACKAGE_VENDOR "ZelyraChess")
  set(CPACK_PACKAGE_CONTACT "Stefan Siedelmann <stefan@siedelmann.com>")
  set(CPACK_PACKAGE_HOMEPAGE_URL "https://zelyra.eu/software/zelyrachess")
  set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Offline chess studio for Linux")
  set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
  set(CPACK_DEBIAN_PACKAGE_SECTION "games")
  set(CPACK_DEBIAN_PACKAGE_DEPENDS
    "libc6 (>= 2.41), libstdc++6 (>= 14), libqt6widgets6 (>= 6.8.2), libqt6concurrent6 (>= 6.8.2), libqt6network6 (>= 6.8.2), libqt6svg6 (>= 6.8.2), qt6-svg-plugins (>= 6.8.2), qt6-qpa-plugins (>= 6.8.2), libssl3t64, libsqlite3-0, libzip5, ca-certificates, stockfish, fairy-stockfish, ethereal-chess, gnuchess, toga2, glaurung")
  string(APPEND CPACK_DEBIAN_PACKAGE_DEPENDS ", libqt6multimedia6 (>= 6.8.2)")
  set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "qt6-wayland, libsecret-tools")
  set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA
    "${CMAKE_CURRENT_SOURCE_DIR}/packaging/linux/postinst;${CMAKE_CURRENT_SOURCE_DIR}/packaging/linux/postrm")
  set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
  include(CPack)
  target_compile_options(zelyrachess PRIVATE -Wall -Wextra -Wpedantic)
endif()
if(BUILD_TESTING)
  add_executable(training_tests tests/unit/training_tests.cpp)
  target_link_libraries(training_tests PRIVATE zelyrachess_training)
  target_compile_options(training_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME training_tests COMMAND training_tests)
  set_tests_properties(training_tests PROPERTIES TIMEOUT 20)
  add_executable(tournament_plan_tests tests/unit/tournament_plan_tests.cpp)
  target_link_libraries(tournament_plan_tests PRIVATE zelyrachess_tournament)
  target_compile_options(tournament_plan_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME tournament_plan_tests COMMAND tournament_plan_tests)
  set_tests_properties(tournament_plan_tests PROPERTIES TIMEOUT 10)
  add_executable(tournament_statistics_tests tests/unit/tournament_statistics_tests.cpp)
  target_link_libraries(tournament_statistics_tests PRIVATE zelyrachess_tournament)
  target_compile_options(tournament_statistics_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME tournament_statistics_tests COMMAND tournament_statistics_tests)

  add_executable(tablebase_tests tests/unit/tablebase_tests.cpp)
  target_link_libraries(tablebase_tests PRIVATE zelyrachess_tablebase)
  target_compile_definitions(tablebase_tests PRIVATE ZELYRACHESS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
  target_compile_options(tablebase_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME tablebase_tests COMMAND tablebase_tests)
  set_tests_properties(tablebase_tests PROPERTIES TIMEOUT 30)
  add_executable(database_tests tests/unit/database_tests.cpp)
  target_link_libraries(database_tests PRIVATE zelyrachess_database)
  add_executable(pgn_import_tests tests/unit/pgn_import_tests.cpp)
  target_link_libraries(pgn_import_tests PRIVATE zelyrachess_database)
  target_compile_definitions(pgn_import_tests PRIVATE ZELYRACHESS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
  target_compile_options(pgn_import_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME pgn_import_tests COMMAND pgn_import_tests)
  set_tests_properties(pgn_import_tests PROPERTIES TIMEOUT 60)
  add_executable(pgn_import_benchmark tests/performance/pgn_import_benchmark.cpp)
  target_link_libraries(pgn_import_benchmark PRIVATE zelyrachess_database)
  target_compile_options(pgn_import_benchmark PRIVATE -Wall -Wextra -Wpedantic)
  add_executable(database_search_benchmark tests/performance/database_search_benchmark.cpp)
  target_link_libraries(database_search_benchmark PRIVATE zelyrachess_database)
  target_compile_options(database_search_benchmark PRIVATE -Wall -Wextra -Wpedantic)
  add_executable(benchmark_suite_v3 tests/performance/benchmark_suite_v3.cpp)
  target_link_libraries(benchmark_suite_v3 PRIVATE zelyrachess_database zelyrachess_core)
  target_compile_options(benchmark_suite_v3 PRIVATE -Wall -Wextra -Wpedantic)
  add_executable(game_search_tests tests/unit/game_search_tests.cpp)
  target_link_libraries(game_search_tests PRIVATE zelyrachess_database)
  target_compile_options(game_search_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME game_search_tests COMMAND game_search_tests)
  set_tests_properties(game_search_tests PROPERTIES TIMEOUT 20)
  add_executable(database_collection_tests tests/unit/database_collection_tests.cpp)
  target_link_libraries(database_collection_tests PRIVATE zelyrachess_database)
  target_compile_options(database_collection_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME database_collection_tests COMMAND database_collection_tests)
  set_tests_properties(database_collection_tests PROPERTIES TIMEOUT 20)
  target_compile_definitions(database_tests PRIVATE ZELYRACHESS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
  target_compile_options(database_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME database_tests COMMAND database_tests)
  set_tests_properties(database_tests PROPERTIES TIMEOUT 20)
  add_executable(fen_mutation_tests tests/fuzz/fen_mutation_tests.cpp)
  target_link_libraries(fen_mutation_tests PRIVATE zelyrachess_core)
  target_compile_options(fen_mutation_tests PRIVATE -Wall -Wextra -Wpedantic)
  if(ZELYRACHESS_BUILD_GUI)
    find_program(ZELYRACHESS_BASH_EXECUTABLE NAMES bash REQUIRED)
    add_test(NAME github_updater_script_syntax
      COMMAND "${ZELYRACHESS_BASH_EXECUTABLE}" -n "${CMAKE_CURRENT_SOURCE_DIR}/scripts/update-from-github.sh")
    add_test(NAME github_updater_rejects_untrusted_tag
      COMMAND "${ZELYRACHESS_BASH_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/update-from-github.sh" "v1.2.3;touch /tmp/zelyrachess-injection")
    set_tests_properties(github_updater_rejects_untrusted_tag PROPERTIES WILL_FAIL TRUE)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Test)
    add_executable(opening_advisors_tests tests/integration/opening_advisors_tests.cpp)
    set_target_properties(opening_advisors_tests PROPERTIES AUTOMOC ON)
    target_compile_definitions(opening_advisors_tests PRIVATE ZELYRACHESS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(opening_advisors_tests PRIVATE zelyrachess_advisors zelyrachess_database Qt6::Test)
    zelyrachess_add_piece_resources(opening_advisors_tests)
    target_compile_options(opening_advisors_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME opening_advisors_tests COMMAND opening_advisors_tests)
    set_tests_properties(opening_advisors_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 20)
    add_executable(support_dialog_tests tests/unit/support_dialog_tests.cpp)
    set_target_properties(support_dialog_tests PROPERTIES AUTOMOC ON)
    target_include_directories(support_dialog_tests PRIVATE src "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_link_libraries(support_dialog_tests PRIVATE Qt6::Widgets Qt6::Test)
    target_compile_options(support_dialog_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME support_dialog_tests COMMAND support_dialog_tests)
    set_tests_properties(support_dialog_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 20)
    add_executable(package_manifest_tests tests/unit/package_manifest_tests.cpp)
    target_link_libraries(package_manifest_tests PRIVATE zelyrachess_package_install OpenSSL::Crypto PkgConfig::LIBZIP)
    target_compile_definitions(package_manifest_tests PRIVATE ZELYRACHESS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_options(package_manifest_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME package_manifest_tests COMMAND package_manifest_tests)
    set_tests_properties(package_manifest_tests PROPERTIES TIMEOUT 20)
    add_executable(package_catalog_tests tests/unit/package_catalog_tests.cpp)
    set_target_properties(package_catalog_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(package_catalog_tests PRIVATE zelyrachess_packages Qt6::Test)
    target_compile_definitions(package_catalog_tests PRIVATE
      ZELYRACHESS_PACKAGE_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/packages")
    target_compile_options(package_catalog_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME package_catalog_tests COMMAND package_catalog_tests)
    set_tests_properties(package_catalog_tests PROPERTIES TIMEOUT 10)
    add_executable(package_download_tests tests/unit/package_download_tests.cpp)
    set_target_properties(package_download_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(package_download_tests PRIVATE zelyrachess_package_install Qt6::Test)
    target_compile_definitions(package_download_tests PRIVATE
      ZELYRACHESS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_options(package_download_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME package_download_tests COMMAND package_download_tests)
    set_tests_properties(package_download_tests PROPERTIES TIMEOUT 90)
    add_executable(tablebase_package_tests tests/unit/tablebase_package_tests.cpp)
    target_compile_definitions(tablebase_package_tests PRIVATE ZELYRACHESS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(tablebase_package_tests PRIVATE zelyrachess_package_install PkgConfig::LIBZIP)
    target_compile_options(tablebase_package_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME tablebase_package_tests COMMAND tablebase_package_tests)
    set_tests_properties(tablebase_package_tests PROPERTIES TIMEOUT 30)
    add_executable(uci_info_tests tests/unit/uci_info_tests.cpp)
    target_link_libraries(uci_info_tests PRIVATE zelyrachess_engine)
    target_compile_options(uci_info_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME uci_info_tests COMMAND uci_info_tests)
    add_executable(engine_registry_tests tests/unit/engine_registry_tests.cpp)
    target_link_libraries(engine_registry_tests PRIVATE Qt6::Core)
    target_include_directories(engine_registry_tests PRIVATE src)
    target_compile_options(engine_registry_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME engine_registry_tests COMMAND engine_registry_tests)
    add_executable(fake_uci_engine tests/fakes/fake_uci_engine.cpp)
    # ASan-instrumented engine fixtures cannot start inside a bounded RLIMIT_AS.
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT ZELYRACHESS_SANITIZERS)
      add_executable(engine_lab_tests tests/integration/engine_lab_tests.cpp)
      target_link_libraries(engine_lab_tests PRIVATE zelyrachess_engine_lab)
      target_compile_options(engine_lab_tests PRIVATE -Wall -Wextra -Wpedantic)
      add_dependencies(engine_lab_tests fake_uci_engine)
      add_test(NAME engine_lab_tests COMMAND engine_lab_tests)
      set_tests_properties(engine_lab_tests PROPERTIES
        ENVIRONMENT "ZELYRACHESS_LAB_UCI_FIXTURE=$<TARGET_FILE:fake_uci_engine>"
        SKIP_RETURN_CODE 77 TIMEOUT 60)
    endif()

    target_compile_options(fake_uci_engine PRIVATE -Wall -Wextra -Wpedantic)
    add_executable(training_integration_tests tests/integration/training_integration_tests.cpp)
    set_target_properties(training_integration_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(training_integration_tests PRIVATE zelyrachess_training_ui Qt6::Svg Qt6::Test)
    target_compile_options(training_integration_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_dependencies(training_integration_tests fake_uci_engine)
    zelyrachess_add_piece_resources(training_integration_tests)
    add_test(NAME training_integration_tests COMMAND training_integration_tests)
    set_tests_properties(training_integration_tests PROPERTIES
      ENVIRONMENT "QT_QPA_PLATFORM=offscreen;ZELYRACHESS_TRAINING_FIXTURE=$<TARGET_FILE:fake_uci_engine>"
      TIMEOUT 60)

    add_executable(uci_process_tests tests/integration/uci_process_tests.cpp)
    set_target_properties(uci_process_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(uci_process_tests PRIVATE zelyrachess_engine Qt6::Test)
    target_compile_options(uci_process_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME uci_process_tests COMMAND uci_process_tests $<TARGET_FILE:fake_uci_engine>)
    set_tests_properties(uci_process_tests PROPERTIES TIMEOUT 20)
    add_executable(engine_match_tests tests/integration/engine_match_tests.cpp)
    set_target_properties(engine_match_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(engine_match_tests PRIVATE zelyrachess_engine Qt6::Test)
    target_compile_options(engine_match_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_dependencies(engine_match_tests fake_uci_engine)
    add_test(NAME engine_match_tests COMMAND engine_match_tests $<TARGET_FILE:fake_uci_engine>)
    set_tests_properties(engine_match_tests PROPERTIES TIMEOUT 20)
    add_executable(analysis_manager_tests tests/integration/analysis_manager_tests.cpp)
    set_target_properties(analysis_manager_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(analysis_manager_tests PRIVATE zelyrachess_engine Qt6::Test)
    target_compile_options(analysis_manager_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_dependencies(analysis_manager_tests fake_uci_engine)
    add_test(NAME analysis_manager_tests COMMAND analysis_manager_tests $<TARGET_FILE:fake_uci_engine>)
    set_tests_properties(analysis_manager_tests PROPERTIES TIMEOUT 20)
    add_executable(database_analysis_plan_tests tests/unit/database_analysis_plan_tests.cpp)
    set_target_properties(database_analysis_plan_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(database_analysis_plan_tests PRIVATE zelyrachess_engine Qt6::Test)
    target_compile_options(database_analysis_plan_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME database_analysis_plan_tests COMMAND database_analysis_plan_tests)
    set_tests_properties(database_analysis_plan_tests PROPERTIES TIMEOUT 20)
    add_executable(database_batch_analyzer_tests tests/integration/database_batch_analyzer_tests.cpp)
    set_target_properties(database_batch_analyzer_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(database_batch_analyzer_tests PRIVATE zelyrachess_engine Qt6::Test)
    target_compile_options(database_batch_analyzer_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_dependencies(database_batch_analyzer_tests fake_uci_engine)
    add_test(NAME database_batch_analyzer_tests COMMAND database_batch_analyzer_tests $<TARGET_FILE:fake_uci_engine>)
    set_tests_properties(database_batch_analyzer_tests PROPERTIES TIMEOUT 90)
    add_executable(board_tests tests/integration/board_tests.cpp)
    target_sources(board_tests PRIVATE src/ui/board/position_tests_dialog.cpp src/ui/board/workspace_controller.cpp)
    target_sources(board_tests PRIVATE src/ui/library/game_search_dialog.cpp src/ui/library/position_search_dialog.cpp)
    target_compile_definitions(board_tests PRIVATE ZELYRACHESS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_definitions(board_tests PRIVATE ZELYRACHESS_BUILTIN_SYZYGY_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/resources/tablebases/syzygy-3-4")
    add_dependencies(board_tests fake_uci_engine)
    zelyrachess_add_piece_resources(board_tests)
    zelyrachess_add_opening_resources(board_tests)
    zelyrachess_add_default_layout_resource(board_tests)
    zelyrachess_add_package_config_resource(board_tests)
    qt_add_resources(board_tests zelyrachess_test_syzygy_package PREFIX "/zelyrachess/tablebases/syzygy-5"
      BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources/tablebases/syzygy-5"
      FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/tablebases/syzygy-5/package-descriptor.json"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/tablebases/syzygy-5/source-manifest.json")
    set_target_properties(board_tests PROPERTIES AUTOMOC ON)
    add_dependencies(board_tests zelyrachess_translations)
    target_include_directories(board_tests PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")

    target_link_libraries(board_tests PRIVATE zelyrachess_advisors zelyrachess_core zelyrachess_tablebase zelyrachess_opening zelyrachess_opening_analysis zelyrachess_engine zelyrachess_package_install zelyrachess_lab_ui zelyrachess_training_ui PkgConfig::LIBZIP Qt6::Widgets Qt6::Svg Qt6::Concurrent Qt6::Network Qt6::Test)
    qt_add_resources(board_tests board_tests_spin_icons PREFIX "/zelyrachess/icons"
      BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons"
      FILES
        resources/icons/spin-up-light.svg
        resources/icons/spin-down-light.svg
        resources/icons/spin-up-dark.svg
        resources/icons/spin-down-dark.svg)
    target_compile_options(board_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME board_tests COMMAND board_tests)
    # This GUI integration suite runs under ASan/UBSan in CI too; keep a
    # generous timeout so sanitizer overhead does not kill a healthy run.
    set_tests_properties(board_tests PROPERTIES
      ENVIRONMENT "QT_QPA_PLATFORM=offscreen;ZELYRACHESS_FAKE_UCI_ENGINE=$<TARGET_FILE:fake_uci_engine>;XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/board-test-data;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/board-test-config"
      TIMEOUT 120)
    if(TEST engine_lab_tests)
      # Both GUI suites acquire the per-user engine laboratory runtime lock.
      set_tests_properties(board_tests engine_lab_tests PROPERTIES RESOURCE_LOCK zelyrachess_engine_lab)
    endif()
    add_test(NAME install_smoke COMMAND ${CMAKE_COMMAND}
      -DBUILD_DIR=${CMAKE_CURRENT_BINARY_DIR}
      -DINSTALL_BINDIR=${CMAKE_INSTALL_BINDIR}
      -DINSTALL_DATADIR=${CMAKE_INSTALL_DATADIR}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/install_smoke.cmake)
    set_tests_properties(install_smoke PROPERTIES TIMEOUT 30)
    find_program(DESKTOP_FILE_VALIDATE_EXECUTABLE NAMES desktop-file-validate)
    if(DESKTOP_FILE_VALIDATE_EXECUTABLE)
      add_test(NAME desktop_file_validate COMMAND ${DESKTOP_FILE_VALIDATE_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/packaging/linux/zelyrachess.desktop)
    endif()
  endif()
  add_executable(move_quality_tests tests/unit/move_quality_tests.cpp)
  target_link_libraries(move_quality_tests PRIVATE zelyrachess_core)
  target_compile_options(move_quality_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME move_quality_tests COMMAND move_quality_tests)
  add_test(NAME fen_mutation_tests COMMAND fen_mutation_tests)
  set_tests_properties(fen_mutation_tests PROPERTIES TIMEOUT 120 LABELS "fuzz")
  add_executable(parser_mutation_tests tests/fuzz/parser_mutation_tests.cpp)
  target_link_libraries(parser_mutation_tests PRIVATE zelyrachess_core)
  target_compile_options(parser_mutation_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME parser_mutation_tests COMMAND parser_mutation_tests)
  set_tests_properties(parser_mutation_tests PROPERTIES TIMEOUT 120 LABELS "fuzz")
  add_executable(position_tests tests/unit/position_tests.cpp)
  target_link_libraries(position_tests PRIVATE zelyrachess_core)
  target_compile_options(position_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME position_tests COMMAND position_tests)
  add_executable(position_key_tests tests/unit/position_key_tests.cpp)
  target_link_libraries(position_key_tests PRIVATE zelyrachess_core)
  target_compile_options(position_key_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME position_key_tests COMMAND position_key_tests)

  add_executable(opening_catalog_tests tests/unit/opening_catalog_tests.cpp)
  target_link_libraries(opening_catalog_tests PRIVATE zelyrachess_opening)
  target_compile_definitions(opening_catalog_tests PRIVATE ZELYRACHESS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
  target_compile_options(opening_catalog_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME opening_catalog_tests COMMAND opening_catalog_tests)
  set_tests_properties(opening_catalog_tests PROPERTIES TIMEOUT 180)
  add_executable(polyglot_book_tests tests/unit/polyglot_book_tests.cpp)
  target_link_libraries(polyglot_book_tests PRIVATE zelyrachess_opening)
  target_compile_definitions(polyglot_book_tests PRIVATE ZELYRACHESS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
  target_compile_options(polyglot_book_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME polyglot_book_tests COMMAND polyglot_book_tests)
  set_tests_properties(polyglot_book_tests PROPERTIES TIMEOUT 20)
  add_executable(repertoire_tests tests/unit/repertoire_tests.cpp)
  target_link_libraries(repertoire_tests PRIVATE zelyrachess_opening)
  target_compile_options(repertoire_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME repertoire_tests COMMAND repertoire_tests)
  set_tests_properties(repertoire_tests PROPERTIES TIMEOUT 30)
  add_executable(opponent_preparation_tests tests/integration/opponent_preparation_tests.cpp)
  target_link_libraries(opponent_preparation_tests PRIVATE zelyrachess_opening_analysis)
  target_compile_options(opponent_preparation_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME opponent_preparation_tests COMMAND opponent_preparation_tests)
  set_tests_properties(opponent_preparation_tests PROPERTIES TIMEOUT 30)

  add_executable(opening_pgn_import_tests tests/integration/opening_pgn_import_tests.cpp)
  target_link_libraries(opening_pgn_import_tests PRIVATE zelyrachess_database zelyrachess_opening)
  target_compile_definitions(opening_pgn_import_tests PRIVATE ZELYRACHESS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
  target_compile_options(opening_pgn_import_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME opening_pgn_import_tests COMMAND opening_pgn_import_tests)
  set_tests_properties(opening_pgn_import_tests PROPERTIES TIMEOUT 180)

  add_executable(position_search_tests tests/unit/position_search_tests.cpp)
  target_link_libraries(position_search_tests PRIVATE zelyrachess_database)
  target_compile_options(position_search_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME position_search_tests COMMAND position_search_tests)
  set_tests_properties(position_search_tests PROPERTIES TIMEOUT 20)
  add_executable(shared_games_store_tests tests/unit/shared_games_store_tests.cpp)
  target_link_libraries(shared_games_store_tests PRIVATE zelyrachess_database)
  target_compile_options(shared_games_store_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME shared_games_store_tests COMMAND shared_games_store_tests)
  set_tests_properties(shared_games_store_tests PROPERTIES TIMEOUT 20)
  add_executable(move_tests tests/unit/move_tests.cpp)
  target_link_libraries(move_tests PRIVATE zelyrachess_core)
  target_compile_options(move_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME move_tests COMMAND move_tests)
  add_executable(san_tests tests/unit/san_tests.cpp)
  target_link_libraries(san_tests PRIVATE zelyrachess_core)
  target_compile_options(san_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME san_tests COMMAND san_tests)
  add_executable(pgn_tests tests/unit/pgn_tests.cpp)
  target_link_libraries(pgn_tests PRIVATE zelyrachess_core)
  target_compile_options(pgn_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME pgn_tests COMMAND pgn_tests)
  set_tests_properties(pgn_tests PROPERTIES TIMEOUT 120 LABELS "fuzz")
  if(ZELYRACHESS_BUILD_GUI)
    add_executable(pgn_share_tests tests/unit/pgn_share_tests.cpp)
    target_link_libraries(pgn_share_tests PRIVATE zelyrachess_core Qt6::Core Qt6::Network)
    target_compile_options(pgn_share_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME pgn_share_tests COMMAND pgn_share_tests)
    add_executable(extensions_and_ops_tests tests/integration/extensions_and_ops_tests.cpp)
    set_target_properties(extensions_and_ops_tests PROPERTIES AUTOMOC ON)
    target_compile_definitions(extensions_and_ops_tests PRIVATE ZELYRACHESS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(extensions_and_ops_tests PRIVATE zelyrachess_engine zelyrachess_core Qt6::Core Qt6::Network Qt6::Test)
    target_compile_options(extensions_and_ops_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME extensions_and_ops_tests COMMAND extensions_and_ops_tests)
    add_executable(phase_2_8_tests tests/integration/phase_2_8_tests.cpp)
    set_target_properties(phase_2_8_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(phase_2_8_tests PRIVATE zelyrachess_database zelyrachess_core Qt6::Core Qt6::Test)
    target_compile_options(phase_2_8_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME phase_2_8_tests COMMAND phase_2_8_tests)
    add_executable(phase_2_9_tests tests/integration/phase_2_9_tests.cpp)
    set_target_properties(phase_2_9_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(phase_2_9_tests PRIVATE zelyrachess_database zelyrachess_core Qt6::Core Qt6::Test)
    target_compile_options(phase_2_9_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME phase_2_9_tests COMMAND phase_2_9_tests)
    add_executable(phase_3_0_tests tests/integration/phase_3_0_tests.cpp)
    set_target_properties(phase_3_0_tests PROPERTIES AUTOMOC ON)
    target_compile_definitions(phase_3_0_tests PRIVATE ZELYRACHESS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_include_directories(phase_3_0_tests PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_link_libraries(phase_3_0_tests PRIVATE zelyrachess_database zelyrachess_core Qt6::Core Qt6::Test)
    target_compile_options(phase_3_0_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME phase_3_0_tests COMMAND phase_3_0_tests)
    add_executable(phase_3_1_tests tests/integration/phase_3_1_tests.cpp)
    set_target_properties(phase_3_1_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(phase_3_1_tests PRIVATE zelyrachess_core Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Test)
    target_compile_options(phase_3_1_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME phase_3_1_tests COMMAND phase_3_1_tests)
    set_tests_properties(phase_3_1_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    add_executable(phase_3_2_tests tests/integration/phase_3_2_tests.cpp)
    set_target_properties(phase_3_2_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(phase_3_2_tests PRIVATE zelyrachess_core Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Test)
    target_compile_options(phase_3_2_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME phase_3_2_tests COMMAND phase_3_2_tests)
    set_tests_properties(phase_3_2_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
  endif()
  add_executable(uci_tests tests/unit/uci_tests.cpp)
  target_link_libraries(uci_tests PRIVATE zelyrachess_core)
  target_compile_options(uci_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME uci_tests COMMAND uci_tests)
  add_executable(game_tests tests/unit/game_tests.cpp)
  target_link_libraries(game_tests PRIVATE zelyrachess_core)
  target_compile_options(game_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME game_tests COMMAND game_tests)
  foreach(test IN ITEMS game_preset_tests epd_tests)
    add_executable(${test} tests/unit/${test}.cpp)
    target_link_libraries(${test} PRIVATE zelyrachess_core)
    target_compile_options(${test} PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME ${test} COMMAND ${test})
  endforeach()
  add_executable(premove_tests tests/unit/premove_tests.cpp)
  target_link_libraries(premove_tests PRIVATE zelyrachess_core)
  target_compile_options(premove_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME premove_tests COMMAND premove_tests)
  add_executable(time_control_tests tests/unit/time_control_tests.cpp)
  target_link_libraries(time_control_tests PRIVATE zelyrachess_core)
  target_compile_options(time_control_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME time_control_tests COMMAND time_control_tests)
  add_executable(session_tests tests/unit/session_tests.cpp)
  target_link_libraries(session_tests PRIVATE zelyrachess_core)
  target_compile_options(session_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME session_tests COMMAND session_tests)
  add_executable(perft_tests tests/perft/perft_tests.cpp)
  target_link_libraries(perft_tests PRIVATE zelyrachess_core)
  target_compile_options(perft_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME perft_tests COMMAND perft_tests)
  find_package(Python3 QUIET COMPONENTS Interpreter)
  if(Python3_Interpreter_FOUND)
    add_test(NAME opening_source_integrity COMMAND ${Python3_EXECUTABLE}
      "${CMAKE_CURRENT_SOURCE_DIR}/scripts/validate-opening-data.py")
    add_test(NAME bundled_chess_data_integrity COMMAND ${Python3_EXECUTABLE}
      "${CMAKE_CURRENT_SOURCE_DIR}/scripts/validate-bundled-chess-data.py")
  endif()
  find_program(STOCKFISH_EXECUTABLE NAMES stockfish PATHS /usr/games)
  set(ZELYRACHESS_PYTHON_CHESS_PATH "" CACHE PATH "Optional directory containing the chess Python package for SAN differential tests")
  if(Python3_Interpreter_FOUND)
    execute_process(COMMAND ${CMAKE_COMMAND} -E env "PYTHONPATH=${ZELYRACHESS_PYTHON_CHESS_PATH}" ${Python3_EXECUTABLE} -c "import chess"
      RESULT_VARIABLE PYTHON_CHESS_MISSING OUTPUT_QUIET ERROR_QUIET)
  endif()
  if(Python3_Interpreter_FOUND AND (STOCKFISH_EXECUTABLE OR PYTHON_CHESS_MISSING EQUAL 0))
    add_executable(legal_moves_probe tests/integration/legal_moves_probe.cpp)
    target_link_libraries(legal_moves_probe PRIVATE zelyrachess_core)
    target_compile_options(legal_moves_probe PRIVATE -Wall -Wextra -Wpedantic)
  endif()
  if(Python3_Interpreter_FOUND AND STOCKFISH_EXECUTABLE)
    add_test(NAME stockfish_differential COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/stockfish_differential.py
      ${STOCKFISH_EXECUTABLE} $<TARGET_FILE:legal_moves_probe>)
    set_tests_properties(stockfish_differential PROPERTIES TIMEOUT 120 LABELS "integration")
  endif()
  if(Python3_Interpreter_FOUND AND PYTHON_CHESS_MISSING EQUAL 0)
    add_test(NAME san_differential COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/san_differential.py $<TARGET_FILE:legal_moves_probe>)
    set_tests_properties(san_differential PROPERTIES TIMEOUT 180 LABELS "integration" ENVIRONMENT "PYTHONPATH=${ZELYRACHESS_PYTHON_CHESS_PATH}")
  else()
    message(STATUS "python-chess unavailable: optional SAN differential test not registered")
  endif()
  if(CMAKE_BUILD_TYPE STREQUAL "Release")
    add_test(NAME perft_deep COMMAND perft_tests --deep)
    set_tests_properties(perft_deep PROPERTIES LABELS "perft;slow" TIMEOUT 600)
  endif()
endif()
