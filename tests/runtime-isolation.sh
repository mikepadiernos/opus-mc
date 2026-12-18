#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Opus MC contributors
# SPDX-License-Identifier: BSD-3-Clause
set -euo pipefail

[[ $# -ge 1 && -x "$1" ]] || {
    printf 'Usage: bash tests/runtime-isolation.sh /absolute/path/to/runtimeisolationtest\n' >&2
    exit 2
}
binary="$(realpath -- "$1")"
shift
tmp="$(mktemp -d)"
trap 'rm -rf -- "$tmp"' EXIT
mkdir -p "$tmp/home" "$tmp/config" "$tmp/data" "$tmp/cache" "$tmp/state" "$tmp/runtime"
chmod 700 "$tmp/runtime"
cat >"$tmp/bus.conf" <<'BUS'
<!DOCTYPE busconfig PUBLIC "-//freedesktop//DTD D-BUS Bus Configuration 1.0//EN" "http://www.freedesktop.org/standards/dbus/1.0/busconfig.dtd">
<busconfig>
  <type>session</type>
  <listen>unix:tmpdir=/tmp</listen>
  <auth>EXTERNAL</auth>
  <policy context="default">
    <allow send_destination="*"/>
    <allow receive_sender="*"/>
    <allow own="*"/>
  </policy>
</busconfig>
BUS
ulimit -c 0
env -i HOME="$tmp/home" PATH=/usr/bin:/bin LANG=C \
    XDG_CONFIG_HOME="$tmp/config" XDG_DATA_HOME="$tmp/data" \
    XDG_CACHE_HOME="$tmp/cache" XDG_STATE_HOME="$tmp/state" XDG_RUNTIME_DIR="$tmp/runtime" \
    XDG_CONFIG_DIRS="$tmp/empty-config" XDG_DATA_DIRS=/usr/local/share:/usr/share \
    XDG_CURRENT_DESKTOP=KDE KDE_SESSION_VERSION=6 QT_QPA_PLATFORM=offscreen \
    OPUS_MC_ISOLATED_RUNTIME_TEST=1 ${OPUS_MC_TEST_LIBRARY_PATH:+LD_LIBRARY_PATH="$OPUS_MC_TEST_LIBRARY_PATH"} \
    dbus-run-session --config-file="$tmp/bus.conf" -- "$binary" "$@"
