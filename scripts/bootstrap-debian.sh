#!/usr/bin/env bash
set -euo pipefail
packages=(build-essential cmake ninja-build pkg-config qt6-base-dev qt6-tools-dev qt6-l10n-tools qt6-svg-dev qt6-multimedia-dev libsqlite3-dev libssl-dev libzip-dev libxkbcommon-dev)
case "${1:---check}" in
  --check)
    if (($# > 1)); then printf '%s\n' 'Usage: bootstrap-debian.sh [--check|--install]' >&2; exit 2; fi
    missing=()
    for package in "${packages[@]}"; do
      if ! dpkg-query -W -f='${db:Status-Status}' "$package" 2>/dev/null | grep -qx installed; then missing+=("$package"); fi
    done
    if ((${#missing[@]})); then printf 'Missing packages: %s\n' "${missing[*]}"; exit 1; fi
    printf '%s\n' 'All required Debian packages are installed.'
    ;;
  --install)
    if (($# != 1)); then printf '%s\n' 'Usage: bootstrap-debian.sh [--check|--install]' >&2; exit 2; fi
    sudo apt-get update
    sudo apt-get install -y "${packages[@]}"
    ;;
  *) printf '%s\n' 'Usage: bootstrap-debian.sh [--check|--install]' >&2; exit 2 ;;
esac
