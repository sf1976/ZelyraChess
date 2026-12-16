#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
fuzz_cxx=$(command -v "${ZELYRACHESS_FUZZ_CXX:-clang++}")
fuzz_id=$(printf '%s' "$fuzz_cxx" | sha256sum | cut -c1-12)
fuzz_build="build/fuzz-$fuzz_id"
cmake -S . -B "$fuzz_build" -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_COMPILER="$fuzz_cxx" \
  -DZELYRACHESS_BUILD_GUI=OFF -DBUILD_TESTING=OFF -DZELYRACHESS_BUILD_FUZZERS=ON
cmake --build "$fuzz_build" --target pgn_fuzzer
fuzz_run=$(mktemp -d "$fuzz_build/pgn-run-XXXXXX")
mkdir -p "$fuzz_run/corpus" "$fuzz_run/artifacts"
cp tests/fuzz/corpus/pgn/* "$fuzz_run/corpus/"
printf 'PGN fuzz run: %s\n' "$fuzz_run"
"$fuzz_build/pgn_fuzzer" -seed=20560 -max_total_time=30 -runs=50000 -timeout=2 \
  -rss_limit_mb=1024 -max_len=16384 -print_final_stats=1 \
  -artifact_prefix="$fuzz_run/artifacts/" "$fuzz_run/corpus" 2>&1 | tee "$fuzz_run/fuzz.log"
