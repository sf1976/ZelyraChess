#!/usr/bin/env bash
set -euo pipefail
if (($# > 1)); then printf '%s\n' 'Usage: install.sh [prefix]' >&2; exit 2; fi
cd "$(dirname "$0")/.."
cmake --install build/zelyra-release --prefix "${1:-$HOME/.local}"
