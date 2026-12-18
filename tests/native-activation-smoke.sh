#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Opus MC contributors
# SPDX-License-Identifier: BSD-3-Clause
set -euo pipefail

if [[ "${1:-}" != --isolated-bus ]]; then
    [[ $# == 1 && -x "$1" ]] || {
        printf 'Usage: bash tests/native-activation-smoke.sh /absolute/path/to/build/bin/opus-mc\n' >&2
        exit 2
    }
    binary="$(realpath -- "$1")"
    tmp="$(mktemp -d)"
    trap 'rm -rf -- "$tmp"' EXIT
    mkdir -p "$tmp/home" "$tmp/config" "$tmp/data" "$tmp/cache" "$tmp/state" "$tmp/runtime" "$tmp/bin"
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
    printf '#!/usr/bin/env bash\nexit 1\n' >"$tmp/bin/akonadi_control"
    chmod 755 "$tmp/bin/akonadi_control"
    env -i HOME="$tmp/home" PATH="$tmp/bin:/usr/bin:/bin" \
        XDG_CONFIG_HOME="$tmp/config" XDG_DATA_HOME="$tmp/data" \
        XDG_CACHE_HOME="$tmp/cache" XDG_STATE_HOME="$tmp/state" XDG_RUNTIME_DIR="$tmp/runtime" \
        XDG_CONFIG_DIRS="$tmp/empty-config" XDG_DATA_DIRS=/usr/local/share:/usr/share \
        QT_QPA_PLATFORM=offscreen QTWEBENGINE_DISABLE_SANDBOX=1 \
        OPUS_MC_SESSION_MODE=private \
        AKONADI_INSTANCE=opus-mc-0123456789abcdef \
        dbus-run-session --config-file="$tmp/bus.conf" -- \
        bash "${BASH_SOURCE[0]}" --isolated-bus "$binary" "$tmp"
    exit
fi

binary="$2"
tmp="$3"
app_pid=""
native_pid=""
native2_pid=""
cleanup() {
    local pid
    for pid in "$app_pid" "$native_pid" "$native2_pid"; do
        if [[ -n "$pid" ]]; then
            kill "$pid" 2>/dev/null || true
            wait "$pid" 2>/dev/null || true
        fi
    done
}
trap cleanup EXIT

bus_call() {
    dbus-send --session --dest=org.freedesktop.DBus --type=method_call \
        --print-reply --reply-timeout=2000 /org/freedesktop/DBus "$@"
}
wait_for_owner() {
    local service="$1" owner attempt
    for ((attempt = 0; attempt < 100; attempt++)); do
        owner="$(bus_call org.freedesktop.DBus.NameHasOwner "string:$service")"
        [[ "$owner" != *"boolean true"* ]] || return 0
        sleep 0.1
    done
    printf 'Service did not appear: %s\n' "$service" >&2
    return 1
}
service_owner() {
    bus_call org.freedesktop.DBus.GetNameOwner "string:$1" | sed -n 's/^ *string "\([^"]*\)".*/\1/p'
}
dbus-test-tool echo --session --name=org.kde.kmail >"$tmp/native.log" 2>&1 &
native_pid=$!
dbus-test-tool echo --session --name=org.kde.kmail2 >"$tmp/native2.log" 2>&1 &
native2_pid=$!
wait_for_owner org.kde.kmail
wait_for_owner org.kde.kmail2
native_owner="$(service_owner org.kde.kmail)"
native2_owner="$(service_owner org.kde.kmail2)"

hash="$(printf '%s' "$AKONADI_INSTANCE" | sha256sum)"
service="io.github.mikepadiernos.opus_mc.p${hash:0:16}"
"$binary" >"$tmp/application.log" 2>&1 &
app_pid=$!
if ! wait_for_owner "$service"; then
    cat "$tmp/application.log" >&2
    exit 1
fi
ready=0
for ((attempt = 0; attempt < 60; attempt++)); do
    if dbus-send --session --dest="$service" --type=method_call --print-reply --reply-timeout=2000 \
        /KMail org.freedesktop.DBus.Introspectable.Introspect >"$tmp/introspection.log" 2>&1; then
        ready=1
        break
    fi
    kill -0 "$app_pid" 2>/dev/null || break
    sleep 0.1
done
if ((ready == 0)) || ! timeout 20 "$binary" --check >"$tmp/forward.log" 2>&1; then
    cat "$tmp/application.log" >&2
    [[ ! -f "$tmp/forward.log" ]] || cat "$tmp/forward.log" >&2
    exit 1
fi
if [[ "$(service_owner org.kde.kmail)" != "$native_owner" || "$(service_owner org.kde.kmail2)" != "$native2_owner" ]]; then
    printf 'Native KMail service ownership changed\n' >&2
    cat "$tmp/application.log" >&2
    exit 1
fi
kill -0 "$app_pid"
if grep -q 'desktopFileName.*out of sync' "$tmp/application.log"; then
    cat "$tmp/application.log" >&2
    exit 1
fi
printf 'Native Opus MC activation and repeat launch passed alongside KMail service sentinels.\n'
printf 'Disposable bus, empty profile, fake backend; real mail/Plasma acceptance is not established.\n'
