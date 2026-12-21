#!/usr/bin/env bash
set -Eeuo pipefail

usage() {
    printf '%s\n' 'Usage: update-from-github.sh vMAJOR.MINOR.PATCH[.BUGFIX] [install-prefix]' >&2
}

if (($# < 1 || $# > 2)); then usage; exit 2; fi
tag=$1
if [[ ! "$tag" =~ ^v[0-9]+\.[0-9]+\.[0-9]+(\.[0-9]+)?$ ]]; then
    printf '%s\n' 'Only stable version tags in vMAJOR.MINOR.PATCH or vMAJOR.MINOR.PATCH.BUGFIX form are accepted.' >&2
    exit 2
fi

for tool in git cmake ninja; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        printf 'Required build tool is missing: %s\n' "$tool" >&2
        exit 127
    fi
done

prefix=${2:-"${HOME}/.local"}
prefix=$(mkdir -p -- "$prefix" && cd -- "$prefix" && pwd -P)
stage_root="$prefix/share/zelyrachess/update-staging"
mkdir -p -- "$stage_root"
stage=$(mktemp -d "$stage_root/$tag.XXXXXXXX")
applied=()
installed=0

rollback() {
    local result=$?
    trap - EXIT
    if ((result != 0 && installed)); then
        printf '%s\n' 'Update installation failed; restoring the previous local files.' >&2
        for ((index=${#applied[@]} - 1; index >= 0; --index)); do
            relative=${applied[index]}
            target="$prefix/$relative"
            backup="$stage/backup/$relative"
            if [[ -e "$backup" || -L "$backup" ]]; then
                mkdir -p -- "$(dirname -- "$target")"
                mv -f -- "$backup" "$target" || printf 'Could not restore %s\n' "$target" >&2
            else
                rm -f -- "$target" || printf 'Could not remove incomplete file %s\n' "$target" >&2
            fi
        done
    fi
    rm -rf -- "$stage"
    exit "$result"
}
trap rollback EXIT

printf 'Downloading source tag %s from the official ZelyraChess repository…\n' "$tag"
git -c advice.detachedHead=false clone --depth 1 --single-branch --branch "$tag" \
    https://github.com/sf1976/ZelyraChess.git "$stage/source"
checked_out_tag=$(git -C "$stage/source" describe --tags --exact-match HEAD)
if [[ "$checked_out_tag" != "$tag" ]]; then
    printf '%s\n' 'The downloaded source does not match the requested release tag.' >&2
    exit 1
fi

printf '%s\n' 'Configuring the release build…'
cmake -S "$stage/source" -B "$stage/build" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_TESTING=OFF \
    -DZELYRACHESS_BUILD_GUI=ON \
    -DCMAKE_INSTALL_PREFIX="$stage/install"
printf '%s\n' 'Building ZelyraChess…'
cmake --build "$stage/build" --parallel 2 --target zelyrachess
printf '%s\n' 'Preparing the user-local installation…'
cmake --install "$stage/build" --prefix "$stage/install"

mapfile -d '' staged_files < <(find "$stage/install" -type f -print0 | sort -z)
if ((${#staged_files[@]} == 0)); then
    printf '%s\n' 'The release build produced no installable files.' >&2
    exit 1
fi
installed=1
for source in "${staged_files[@]}"; do
    relative=${source#"$stage/install/"}
    if [[ "$relative" == "$source" || "$relative" == /* || "/$relative/" == *"/../"* ]]; then
        printf '%s\n' 'The release build produced an unsafe installation path.' >&2
        exit 1
    fi
    target="$prefix/$relative"
    backup="$stage/backup/$relative"
    if [[ -d "$target" && ! -L "$target" ]]; then
        printf 'Installation target is a directory: %s\n' "$target" >&2
        exit 1
    fi
    mkdir -p -- "$(dirname -- "$target")"
    if [[ -e "$target" || -L "$target" ]]; then
        mkdir -p -- "$(dirname -- "$backup")"
        cp -a -- "$target" "$backup"
    fi
    applied+=("$relative")
    mv -f -- "$source" "$target"
done

installed_version=$("$prefix/bin/zelyrachess" --version 2>/dev/null || true)
if [[ "$installed_version" != "ZelyraChess ${tag#v}" ]]; then
    printf 'Installed executable reported an unexpected version: %s\n' "${installed_version:-<no version>}" >&2
    exit 1
fi

installed=0
printf 'Installed ZelyraChess %s under %s (executable: %s/bin/zelyrachess)\n' "$tag" "$prefix" "$prefix"
trap - EXIT
rm -rf -- "$stage"
