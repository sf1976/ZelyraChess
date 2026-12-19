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
    "${INSTALL_DATADIR}/icons/hicolor/scalable/apps/zelyrachess.svg" "${INSTALL_DATADIR}/zelyrachess/translations/zelyrachess_de.qm"
    "${INSTALL_DATADIR}/licenses/zelyrachess/LICENSE" "${INSTALL_DATADIR}/licenses/zelyrachess/THIRD_PARTY_LICENSES.md"
    "${INSTALL_DATADIR}/licenses/zelyrachess/COPYING.txt"
    "${INSTALL_DATADIR}/zelyrachess/openings/lichess/manifest.json"
    "${INSTALL_DATADIR}/zelyrachess/scripts/update-from-github.sh"
    "${INSTALL_DATADIR}/zelyrachess/packages/data-sources.json"
    "${INSTALL_DATADIR}/zelyrachess/packages/package-manifest-v1.schema.json"
    "${INSTALL_DATADIR}/zelyrachess/packages/package-publisher-key-v1.schema.json"
    "${INSTALL_DATADIR}/zelyrachess/packages/package-catalog-v1.schema.json")
  if(NOT EXISTS "${prefix}/${file}")
    message(FATAL_ERROR "Missing installed file: ${file}")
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
if(NOT version_output MATCHES "^ZelyraChess [0-9]+\\.[0-9]+\\.[0-9]+$")
  message(FATAL_ERROR "Unexpected --version output: '${version_output}'")
endif()
