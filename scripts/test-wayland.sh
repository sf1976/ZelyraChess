#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if ! command -v weston >/dev/null; then
  printf '%s\n' 'Weston is required for the isolated Wayland test.' >&2
  exit 1
fi
if [[ ! -x build/zelyra-debug/board_tests ]]; then
  printf '%s\n' 'Build the debug preset before running this test.' >&2
  exit 1
fi
# Keep the Unix socket path short; isolated software compositor has no physical input seat.
wayland_run=$(mktemp -d "${TMPDIR:-/tmp}/zelyra-wayland-XXXXXX")
chmod 700 "$wayland_run"
env XDG_RUNTIME_DIR="$wayland_run" weston --backend=headless-backend.so --use-pixman \
  --socket=wayland-zelyra --idle-time=0 --width=1280 --height=900 \
  --log="$wayland_run/weston.log" &
weston_pid=$!
cleanup() { kill "$weston_pid" 2>/dev/null || true; wait "$weston_pid" 2>/dev/null || true; }
trap cleanup EXIT
for ((attempt=0; attempt<100; ++attempt)); do
  [[ -S "$wayland_run/wayland-zelyra" ]] && break
  if ! kill -0 "$weston_pid" 2>/dev/null; then
    printf 'Weston exited; see %s/weston.log\n' "$wayland_run" >&2
    exit 1
  fi
  sleep 0.1
done
if [[ ! -S "$wayland_run/wayland-zelyra" ]]; then
  printf 'Weston socket timeout; see %s/weston.log\n' "$wayland_run" >&2
  exit 1
fi
printf 'Isolated Wayland test; compositor log: %s/weston.log\n' "$wayland_run"
# The headless backend has no physical keyboard or accessibility bus; QtTest injects events.
# Generic theme and software rendering avoid inheriting the host desktop's GTK integration.
env XDG_RUNTIME_DIR="$wayland_run" XDG_DATA_HOME="$wayland_run/data" XDG_CONFIG_HOME="$wayland_run/config" \
  WAYLAND_DISPLAY=wayland-zelyra QT_QPA_PLATFORM=wayland QT_QPA_PLATFORMTHEME=none \
  QT_IM_MODULE=compose GTK_IM_MODULE=xim QT_ACCESSIBILITY=0 LIBGL_ALWAYS_SOFTWARE=1 \
  XDG_CURRENT_DESKTOP=Weston DESKTOP_SESSION=weston \
  ZELYRACHESS_FAKE_UCI_ENGINE="$PWD/build/zelyra-debug/fake_uci_engine" \
  build/zelyra-debug/board_tests
