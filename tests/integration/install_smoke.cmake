if(IS_ABSOLUTE "${INSTALL_BINDIR}" OR IS_ABSOLUTE "${INSTALL_DATADIR}")
  message(FATAL_ERROR "Install smoke test requires relative CMake install directories")
endif()
set(prefix "${BUILD_DIR}/install-smoke")
execute_process(COMMAND "${CMAKE_COMMAND}" --install "${BUILD_DIR}" --prefix "${prefix}"
  RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "Installation failed: ${error}\n${output}")
endif()
foreach(file "${INSTALL_BINDIR}/zelyrachess" "${INSTALL_DATADIR}/applications/zelyrachess.desktop"
    "${INSTALL_DATADIR}/icons/hicolor/scalable/apps/zelyrachess.svg"
    "${INSTALL_DATADIR}/icons/hicolor/16x16/apps/zelyrachess.png"
    "${INSTALL_DATADIR}/icons/hicolor/24x24/apps/zelyrachess.png"
    "${INSTALL_DATADIR}/icons/hicolor/32x32/apps/zelyrachess.png"
    "${INSTALL_DATADIR}/icons/hicolor/48x48/apps/zelyrachess.png"
    "${INSTALL_DATADIR}/icons/hicolor/64x64/apps/zelyrachess.png"
    "${INSTALL_DATADIR}/icons/hicolor/128x128/apps/zelyrachess.png"
    "${INSTALL_DATADIR}/icons/hicolor/256x256/apps/zelyrachess.png"
    "${INSTALL_DATADIR}/icons/hicolor/512x512/apps/zelyrachess.png"
    "${INSTALL_DATADIR}/pixmaps/zelyrachess.png"
    "${INSTALL_DATADIR}/zelyrachess/translations/zelyrachess_de.qm"
    "${INSTALL_DATADIR}/metainfo/eu.zelyra.ZelyraChess.metainfo.xml"
    "${INSTALL_DATADIR}/doc/zelyrachess/copyright"
    "${INSTALL_DATADIR}/licenses/zelyrachess/LICENSE" "${INSTALL_DATADIR}/licenses/zelyrachess/THIRD_PARTY_LICENSES.md"
    "${INSTALL_DATADIR}/licenses/zelyrachess/COPYING.txt"
    "${INSTALL_DATADIR}/licenses/zelyrachess/COPYING-GPL-2.0.txt"
    "${INSTALL_DATADIR}/zelyrachess/openings/lichess/manifest.json"
    "${INSTALL_DATADIR}/zelyrachess/openings/default.bin"
    "${INSTALL_DATADIR}/zelyrachess/openings/default-book-manifest.json"
    "${INSTALL_DATADIR}/zelyrachess/tablebases/syzygy-3-4/manifest.json"
    "${INSTALL_DATADIR}/zelyrachess/tablebases/syzygy-3-4/README.md"
    "${INSTALL_DATADIR}/zelyrachess/scripts/update-from-github.sh"
    "${INSTALL_DATADIR}/zelyrachess/packages/data-sources.json"
    "${INSTALL_DATADIR}/zelyrachess/packages/package-manifest-v1.schema.json"
    "${INSTALL_DATADIR}/zelyrachess/packages/package-publisher-key-v1.schema.json"
    "${INSTALL_DATADIR}/zelyrachess/packages/zelyrachess-official-publisher.zkey"
    "${INSTALL_DATADIR}/zelyrachess/packages/package-catalog-v1.schema.json")
  if(NOT EXISTS "${prefix}/${file}")
    message(FATAL_ERROR "Missing installed file: ${file}")
  endif()
endforeach()

set(tablebase_dir "${prefix}/${INSTALL_DATADIR}/zelyrachess/tablebases/syzygy-3-4")
file(GLOB wdl_files LIST_DIRECTORIES false "${tablebase_dir}/*.rtbw")
file(GLOB dtz_files LIST_DIRECTORIES false "${tablebase_dir}/*.rtbz")
list(LENGTH wdl_files wdl_count)
list(LENGTH dtz_files dtz_count)
if(NOT wdl_count EQUAL 35 OR NOT dtz_count EQUAL 35)
  message(FATAL_ERROR "Installed Syzygy data must contain 35 WDL and 35 DTZ files; found ${wdl_count} and ${dtz_count}")
endif()

file(READ "${prefix}/${INSTALL_DATADIR}/zelyrachess/openings/default-book-manifest.json" opening_manifest)
string(JSON expected_opening_hash GET "${opening_manifest}" sha256)
file(SHA256 "${prefix}/${INSTALL_DATADIR}/zelyrachess/openings/default.bin" installed_opening_hash)
if(NOT installed_opening_hash STREQUAL expected_opening_hash)
  message(FATAL_ERROR "Installed default opening book does not match its manifest")
endif()

file(READ "${tablebase_dir}/manifest.json" tablebase_manifest)
string(JSON tablebase_count LENGTH "${tablebase_manifest}" files)
if(NOT tablebase_count EQUAL 70)
  message(FATAL_ERROR "Installed Syzygy manifest must contain 70 files; found ${tablebase_count}")
endif()
math(EXPR tablebase_last_index "${tablebase_count} - 1")
foreach(index RANGE 0 ${tablebase_last_index})
  string(JSON tablebase_path GET "${tablebase_manifest}" files ${index} path)
  string(JSON expected_tablebase_hash GET "${tablebase_manifest}" files ${index} sha256)
  file(SHA256 "${tablebase_dir}/${tablebase_path}" installed_tablebase_hash)
  if(NOT installed_tablebase_hash STREQUAL expected_tablebase_hash)
    message(FATAL_ERROR "Installed Syzygy file does not match its manifest: ${tablebase_path}")
  endif()
endforeach()

file(SHA256 "${BUILD_DIR}/translations/zelyrachess_de.qm" source_hash)
file(SHA256 "${prefix}/${INSTALL_DATADIR}/zelyrachess/translations/zelyrachess_de.qm" installed_hash)
if(NOT source_hash STREQUAL installed_hash)
  message(FATAL_ERROR "Installed translation differs from build output")
endif()
execute_process(COMMAND "${prefix}/${INSTALL_BINDIR}/zelyrachess" --version
  RESULT_VARIABLE version_result OUTPUT_VARIABLE version_output ERROR_VARIABLE version_error)
if(NOT version_result EQUAL 0)
  message(FATAL_ERROR "Installed binary --version failed: ${version_error}")
endif()
string(STRIP "${version_output}" version_output)
if(NOT version_output MATCHES "^ZelyraChess [0-9]+\\.[0-9]+\\.[0-9]+(\\.[0-9]+)?$")
  message(FATAL_ERROR "Unexpected --version output: '${version_output}'")
endif()
