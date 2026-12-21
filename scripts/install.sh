#!/usr/bin/env bash
set -euo pipefail
if (($# > 1)); then printf '%s\n' 'Usage: install.sh [prefix]' >&2; exit 2; fi
cd "$(dirname "$0")/.."
prefix="${1:-$HOME/.local}"
cmake --install build/zelyra-release --prefix "$prefix"
if command -v update-desktop-database >/dev/null 2>&1 && [[ -d "$prefix/share/applications" ]]; then
    update-desktop-database -q "$prefix/share/applications" || true
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1 && [[ -d "$prefix/share/icons/hicolor" ]]; then
    gtk-update-icon-cache -q -t -f "$prefix/share/icons/hicolor" || true
fi
