#!/usr/bin/env bash
set -euo pipefail

if (($# != 3)); then
    printf '%s\n' 'Usage: package-appimage.sh <release-build> <linuxdeploy.AppImage> <output-directory>' >&2
    exit 2
fi

build_dir=$(realpath "$1")
linuxdeploy=$(realpath "$2")
mkdir -p "$3"
output=$(realpath "$3")
stage=$(mktemp -d "$output/.appimage-XXXXXX")
trap 'rm -rf -- "$stage"' EXIT

appdir="$stage/AppDir"
cmake --install "$build_dir" --prefix "$appdir/usr"
version=$("$appdir/usr/bin/zelyrachess" --version)
version=${version#ZelyraChess }
export VERSION="$version"
export APPIMAGE_EXTRACT_AND_RUN=1

# QStandardPaths must see the updater and other data bundled under usr/share.
mkdir -p "$appdir/apprun-hooks"
cat > "$appdir/apprun-hooks/zelyrachess-data.sh" <<'HOOK'
export XDG_DATA_DIRS="$APPDIR/usr/share:${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
HOOK

qt_plugins=$("${QMAKE:-qmake6}" -query QT_INSTALL_PLUGINS)
qt_prefixes=${QT_LICENSE_PREFIXES:-${QT_LICENSE_PREFIX:-$("${QMAKE:-qmake6}" -query QT_INSTALL_PREFIX)}}
extra_plugins=()
for plugin in "$qt_plugins"/platforms/libqoffscreen.so "$qt_plugins"/platforms/libqwayland.so \
    "$qt_plugins"/platforms/libqwayland-generic.so "$qt_plugins"/wayland-shell-integration/libxdg-shell.so; do
    [[ -f "$plugin" ]] || continue
    relative=${plugin#"$qt_plugins"/}
    install -D "$plugin" "$appdir/usr/plugins/$relative"
    extra_plugins+=(--deploy-deps-only "$appdir/usr/plugins/$relative")
done

# linuxdeploy copies Qt runtime libraries but does not reliably include the
# Debian copyright files that describe their license alternatives and bundled
# third-party code. Keep those notices with the Qt libraries in the AppImage.
qt_license_dir="$appdir/usr/share/doc/zelyrachess/qt6"
IFS=: read -r -a qt_license_prefixes <<< "$qt_prefixes"
for qt_license_prefix in "${qt_license_prefixes[@]}"; do
    for copyright_file in "$qt_license_prefix"/share/doc/libqt6*/copyright "$qt_license_prefix"/share/doc/qt6-*/copyright; do
        [[ -f "$copyright_file" ]] || continue
        package=$(basename "$(dirname "$copyright_file")")
        install -D "$copyright_file" "$qt_license_dir/$package/copyright"
    done
done
lgpl_license=${LGPL_LICENSE_FILE:-/usr/share/common-licenses/LGPL-3}
if [[ -f "$lgpl_license" ]]; then
    install -D "$lgpl_license" "$appdir/usr/share/licenses/zelyrachess/LGPL-3.0.txt"
fi

if [[ -f "$appdir/usr/share/icons/hicolor/256x256/apps/zelyrachess.png" ]]; then
    cp "$appdir/usr/share/icons/hicolor/256x256/apps/zelyrachess.png" "$appdir/zelyrachess.png"
    cp "$appdir/usr/share/icons/hicolor/256x256/apps/zelyrachess.png" "$appdir/.DirIcon"
fi

cd "$output"
"$linuxdeploy" --appdir "$appdir" \
    --executable "$appdir/usr/bin/zelyrachess" \
    --desktop-file "$appdir/usr/share/applications/zelyrachess.desktop" \
    --icon-file "$appdir/usr/share/icons/hicolor/256x256/apps/zelyrachess.png" \
    "${extra_plugins[@]}" \
    --plugin qt --output appimage
