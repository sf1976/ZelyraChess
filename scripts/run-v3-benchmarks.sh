#!/usr/bin/env bash
set -euo pipefail

BUILD_DIR="${1:-build/v2.6.0-release}"
GAMES="${2:-100000}"
RUNS="${3:-5}"

BIN="${BUILD_DIR}/benchmark_suite_v3"
if [[ ! -x "${BIN}" ]]; then
  echo "benchmark_suite_v3 binary not found at ${BIN}. Build with:"
  echo "  cmake --build ${BUILD_DIR} --target benchmark_suite_v3"
  exit 1
fi

echo "=== Host & Environment ==="
uname -srm
grep -m1 "PRETTY_NAME" /etc/os-release || true
lscpu | grep -E "Model name|CPU\(s\):|Thread|Core" || true
free -h | head -n 2 || true
echo ""

"${BIN}" --games "${GAMES}" --runs "${RUNS}"
