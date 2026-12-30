#!/usr/bin/env bash
# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
set -euo pipefail

SRC_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)"
tmp="$(mktemp -d)"
trap 'rm -rf -- "$tmp"' EXIT
mkdir -p "$tmp/bin" "$tmp/home"
mkdir -m 700 "$tmp/runtime"
calls="$tmp/cmake-calls"

cat >"$tmp/bin/cmake" <<'MOCK'
#!/usr/bin/env bash
set -euo pipefail
printf '%s\n' "$*" >>"$MOCK_CMAKE_CALLS"
if [[ "${1:-}" == --version ]]; then
    printf 'cmake version 99.0.0\n'
elif [[ "${1:-}" == -S ]]; then
    source_dir=""
    build_dir=""
    prefix=""
    args=("$@")
    for ((i = 0; i < ${#args[@]}; i++)); do
        case "${args[$i]}" in
            -S) source_dir="${args[$((i + 1))]}" ;;
            -B) build_dir="${args[$((i + 1))]}" ;;
            -DCMAKE_INSTALL_PREFIX=*) prefix="${args[$i]#*=}" ;;
        esac
    done
    mkdir -p "$build_dir"
    printf 'CMAKE_HOME_DIRECTORY:INTERNAL=%s\n' "$source_dir" >"$build_dir/CMakeCache.txt"
    printf 'CMAKE_INSTALL_PREFIX:PATH=%s\n' "$prefix" >>"$build_dir/CMakeCache.txt"
    printf 'CMAKE_GENERATOR:INTERNAL=Ninja\n' >>"$build_dir/CMakeCache.txt"
elif [[ "${1:-}" == --build ]]; then
    printf '[1/2] Mock compilation started\n'
    printf 'Mock compiler diagnostic\n' >&2
    if [[ "$2" == */runtime ]]; then
        exit "${MOCK_RUNTIME_BUILD_EXIT:-0}"
    fi
    if [[ -n "${MOCK_BUILD_WAIT_FILE:-}" ]]; then
        for ((attempt = 0; attempt < 200; attempt++)); do
            [[ ! -e "$MOCK_BUILD_WAIT_FILE" ]] || break
            sleep 0.05
        done
        [[ -e "$MOCK_BUILD_WAIT_FILE" ]] || exit 1
    fi
    exit "${MOCK_BUILD_EXIT:-0}"
elif [[ "${1:-}" == --install ]]; then
    build_dir="$2"
    prefix="$(sed -n 's/^CMAKE_INSTALL_PREFIX:PATH=//p' "$build_dir/CMakeCache.txt")"
    source_dir="$(sed -n 's/^CMAKE_HOME_DIRECTORY:INTERNAL=//p' "$build_dir/CMakeCache.txt")"
    if [[ "$source_dir" == */packaging/runtime ]]; then
        mkdir -p "$DESTDIR$prefix/share/opus-mc/runtime"
        cp "$source_dir/agents.json" "$DESTDIR$prefix/share/opus-mc/runtime/agents.json"
        printf '%s' "$prefix/share/opus-mc/runtime/agents.json" >"$build_dir/install_manifest_OpusRuntime.txt"
        exit 0
    fi
    mkdir -p "$DESTDIR$prefix/bin"
    cat >"$DESTDIR$prefix/bin/opus-mc" <<'APP'
#!/usr/bin/env bash
set -euo pipefail
printf '%s\n' "config=$XDG_CONFIG_HOME" "data=$XDG_DATA_HOME" \
    "cache=$XDG_CACHE_HOME" "state=$XDG_STATE_HOME" \
    "instance=$AKONADI_INSTANCE" "bus=$DBUS_SESSION_BUS_ADDRESS" \
    "argc=$#" "mode=$OPUS_MC_SESSION_MODE" \
    "namespace=${OPUS_MC_PROFILE_NAMESPACE:-legacy}" >"$MOCK_RUNTIME_LOG"
printf 'arg=%s\n' "$@" >>"$MOCK_RUNTIME_LOG"
printf 'umask=%s\n' "$(umask)" >>"$MOCK_RUNTIME_LOG"
dbus-send --session --dest=org.freedesktop.DBus --type=method_call --print-reply \
    /org/freedesktop/DBus org.freedesktop.DBus.GetId >>"$MOCK_RUNTIME_LOG"
printf 'opus profile\n' >"$XDG_CONFIG_HOME/kmail2rc"
if [[ "${MOCK_READ_APPEARANCE:-0}" == 1 ]]; then
    printf 'style=%s\n' "$(kreadconfig6 --file kdeglobals --group KDE --key widgetStyle)" >>"$MOCK_RUNTIME_LOG"
    printf 'style-setting=%s\n' "$(kreadconfig6 --file starklyrc --group Common --key test)" >>"$MOCK_RUNTIME_LOG"
    printf 'host-mail=%s\n' "$(kreadconfig6 --file kmail2rc --group Private --key token --default isolated)" >>"$MOCK_RUNTIME_LOG"
    IFS=: read -r -a data_dirs <<<"$XDG_DATA_DIRS"
    for data_dir in "${data_dirs[@]}"; do
        if [[ -f "$data_dir/icons/test-theme/index.theme" ]]; then
            printf 'user-icon-theme=available\n' >>"$MOCK_RUNTIME_LOG"
            break
        fi
    done
fi
if [[ "${MOCK_START_AKONADI:-0}" == 1 ]]; then
    service="org.freedesktop.Akonadi.Control.$AKONADI_INSTANCE"
    dbus-test-tool echo --session --name="$service" &
    printf '%s\n' "$!" >"$XDG_STATE_HOME/mock-control-pid"
    for ((attempt = 0; attempt < 100; attempt++)); do
        owner="$(dbus-send --session --dest=org.freedesktop.DBus --type=method_call \
            --print-reply /org/freedesktop/DBus org.freedesktop.DBus.NameHasOwner "string:$service")"
        [[ "$owner" != *"boolean true"* ]] || break
        sleep 0.05
    done
    [[ "$owner" == *"boolean true"* ]] || exit 1
fi
exit "${MOCK_KMAIL_EXIT:-0}"
APP
    chmod +x "$DESTDIR$prefix/bin/opus-mc"
    mkdir -p "$DESTDIR$prefix/libexec"
    cat >"$DESTDIR$prefix/libexec/opus-mc-runtime-check" <<'CHECK'
#!/usr/bin/env bash
if [[ -n "${MOCK_RUNTIME_CHECK_ERROR:-}" ]]; then
    printf '%s\n' "$MOCK_RUNTIME_CHECK_ERROR" >&2
fi
exit "${MOCK_RUNTIME_CHECK_EXIT:-0}"
CHECK
    chmod +x "$DESTDIR$prefix/libexec/opus-mc-runtime-check"
    # CMake manifests do not end with a newline.
    printf '%s\n%s' "$prefix/bin/opus-mc" "$prefix/libexec/opus-mc-runtime-check" >"$build_dir/install_manifest.txt"
    for icon in 16x16/apps/io.github.mikepadiernos.opus-mc.svg 22x22/apps/io.github.mikepadiernos.opus-mc.svg \
        32x32/apps/io.github.mikepadiernos.opus-mc.svg scalable/apps/io.github.mikepadiernos.opus-mc.svg \
        scalable/apps/io.github.mikepadiernos.opus-mc-symbolic.svg; do
        [[ "${MOCK_MISSING_ICON:-}" != "$icon" ]] || continue
        mkdir -p "$(dirname -- "$DESTDIR$prefix/share/icons/hicolor/$icon")"
        printf '<svg>%s</svg>\n' "$icon" >"$DESTDIR$prefix/share/icons/hicolor/$icon"
        printf '\n%s' "$prefix/share/icons/hicolor/$icon" >>"$build_dir/install_manifest.txt"
    done
    if [[ "${MOCK_BAD_INSTALL:-0}" == 1 ]]; then
        mkdir -p "$DESTDIR/etc"
        printf 'must remain staged\n' >"$DESTDIR/etc/opus-mc-test"
        printf '\n/etc/opus-mc-test\n' >>"$build_dir/install_manifest.txt"
    fi
else
    printf 'unexpected cmake arguments: %s\n' "$*" >&2
    exit 2
fi
MOCK
chmod +x "$tmp/bin/cmake"
printf '#!/usr/bin/env bash\nexit 0\n' >"$tmp/bin/ninja"
printf '#!/usr/bin/env bash\nexit 0\n' >"$tmp/bin/c++"
chmod +x "$tmp/bin/ninja" "$tmp/bin/c++"
cat >"$tmp/bin/akonadictl" <<'MOCK'
#!/usr/bin/env bash
set -euo pipefail
printf '%s\n' "$*" >>"$MOCK_AKONADI_LOG"
if [[ "$*" == *" start --wait" ]]; then
    service="org.freedesktop.Akonadi.Control.$AKONADI_INSTANCE"
    dbus-test-tool echo --session --name="$service" &
    printf '%s\n' "$!" >"$XDG_STATE_HOME/mock-control-pid"
    for ((attempt = 0; attempt < 100; attempt++)); do
        owner="$(dbus-send --session --dest=org.freedesktop.DBus --type=method_call \
            --print-reply /org/freedesktop/DBus org.freedesktop.DBus.NameHasOwner "string:$service")"
        [[ "$owner" != *"boolean true"* ]] || exit 0
        sleep 0.05
    done
    exit 1
fi
if [[ -f "$XDG_STATE_HOME/mock-control-pid" ]]; then
    IFS= read -r controller_pid <"$XDG_STATE_HOME/mock-control-pid"
    kill "$controller_pid"
    rm "$XDG_STATE_HOME/mock-control-pid"
fi
exit "${MOCK_AKONADI_STOP_EXIT:-0}"
MOCK
chmod +x "$tmp/bin/akonadictl"
cat >"$tmp/bin/kdialog" <<'DIALOG'
#!/usr/bin/env bash
printf '%s\n' "$@" >>"$MOCK_DIALOG_LOG"
exit "${MOCK_DIALOG_EXIT:-0}"
DIALOG
chmod +x "$tmp/bin/kdialog"

desktop_env() {
	env HOME="$tmp/home" \
		XDG_CONFIG_HOME="$tmp/home/.config" XDG_DATA_HOME="$tmp/home/.local/share" \
		XDG_STATE_HOME="$tmp/home/.local/state" XDG_CURRENT_DESKTOP=X-Generic \
		XDG_CACHE_HOME="$tmp/home/.cache" XDG_RUNTIME_DIR="$tmp/runtime" KDE_FULL_SESSION="" \
		XDG_CONFIG_DIRS="$tmp/empty" XDG_DATA_DIRS="$tmp/empty" KDE_SESSION_VERSION="" \
		OPUS_MC_SESSION_MODE=private \
		DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent-test-desktop-bus "$@"
}

run() {
	local build_dir="$1"
	shift
	desktop_env env PATH="$tmp/bin:$PATH" CXX="$tmp/bin/c++" \
		MOCK_CMAKE_CALLS="$calls" "$SRC_DIR/install.sh" --build-dir "$build_dir" "$@"
}

contains() {
	grep -Fq -- "$2" "$1" || {
		printf 'expected %s to contain %s\n' "$1" "$2" >&2
		exit 1
	}
}

output="$(run "$tmp/build" --help)"
contains <(printf '%s' "$output") 'Usage: ./install.sh'
contains <(printf '%s' "$output") '--default-mail'
output="$(run "$tmp/build" --deps)"
contains <(printf '%s' "$output") 'sudo pacman -S --needed'

prefix="$tmp/install prefix"
payload="$prefix/lib/opus-mc"
desktop_id=io.github.mikepadiernos.opus-mc.desktop
desktop="$prefix/share/applications/$desktop_id"
app_icon=io.github.mikepadiernos.opus-mc
app_icons=("16x16/apps/$app_icon.svg" "22x22/apps/$app_icon.svg" "32x32/apps/$app_icon.svg"
	"scalable/apps/$app_icon.svg" "scalable/apps/$app_icon-symbolic.svg")
mkdir -p "$prefix/bin" "$prefix/share/applications" "$tmp/home/.config"
printf 'native kmail\n' >"$prefix/bin/kmail"
printf 'native desktop\n' >"$prefix/share/applications/org.kde.kmail2.desktop"
printf 'native profile\n' >"$tmp/home/.config/kmail2rc"
output="$(run "$tmp/build" --check --cross-platform --prefix "$prefix")"
contains <(printf '%s' "$output") 'Configuration succeeded'
contains "$calls" '-DOPUS_MC_ENABLE_CROSS_PLATFORM_SUPPORT=ON'
contains "$calls" "-DCMAKE_INSTALL_PREFIX=$payload"
contains "$prefix/bin/kmail" 'native kmail'
[[ ! -e "$payload/bin/opus-mc" ]]

output="$(run "$tmp/build" --build-only --prefix "$prefix" --jobs 2)"
contains <(printf '%s' "$output") 'Build succeeded'
contains <(printf '%s' "$output") '[1/2] Mock compilation started'
contains <(printf '%s' "$output") 'Mock compiler diagnostic'
contains "$tmp/build/install-logs/build.log" '[1/2] Mock compilation started'
contains "$tmp/build/install-logs/build.log" 'Mock compiler diagnostic'
contains "$calls" '--parallel 2'
[[ ! -e "$payload/bin/opus-mc" ]]

MOCK_BUILD_WAIT_FILE="$tmp/release-build" run "$tmp/build" --build-only --prefix "$prefix" --jobs 2 \
	>"$tmp/live-build-output" 2>&1 &
build_pid=$!
for ((attempt = 0; attempt < 100; attempt++)); do
	if grep -Fq '[1/2] Mock compilation started' "$tmp/live-build-output"; then
		break
	fi
	sleep 0.05
done
if ! grep -Fq '[1/2] Mock compilation started' "$tmp/live-build-output" || ! kill -0 "$build_pid" 2>/dev/null; then
	touch "$tmp/release-build"
	wait "$build_pid" || true
	printf 'installer did not display build progress while the build was running\n' >&2
	exit 1
fi
touch "$tmp/release-build"
wait "$build_pid"

if output="$(MOCK_BUILD_EXIT=7 run "$tmp/build" --build-only --prefix "$prefix" 2>&1)"; then
	printf 'installer unexpectedly accepted a failed build\n' >&2
	exit 1
fi
contains <(printf '%s' "$output") 'build failed; full log:'
contains "$tmp/build/install-logs/build.log" 'Mock compiler diagnostic'

output="$(run "$tmp/build" --prefix "$prefix")"
contains <(printf '%s' "$output") 'files installed'
[[ -x "$payload/bin/opus-mc" && -x "$prefix/bin/opus-mc" ]]
for path in "$payload/libexec/opus-mc-runtime-check" \
	"$payload/share/opus-mc/runtime/agents.json" "$prefix/bin/opus-mc"; do
	grep -Fxq -- "$path" "$tmp/build/install_manifest.txt"
done
contains "$prefix/bin/kmail" 'native kmail'
contains "$prefix/share/applications/org.kde.kmail2.desktop" 'native desktop'
contains "$desktop" 'Name=Plasma Opus Mail Client'
desktop-file-validate "$desktop"
contains "$desktop" 'MimeType=x-scheme-handler/mailto;'
# Every agent with its own notifications, and the ones from Akonadi, can be hidden with Opus MC
for notifyrc in "$SRC_DIR"/src/data/*.notifyrc "$SRC_DIR"/agents/*/*.notifyrc akonadi_newmailnotifier_agent; do
	grep -Eq "^X-PlasmaWorkspaces-Notifications=(.*;)?$(basename "$notifyrc" .notifyrc);" "$desktop"
done
grep -Fxq "Icon=$app_icon" "$desktop"
for icon in "${app_icons[@]}"; do
	contains "$prefix/share/icons/hicolor/$icon" "<svg>$icon</svg>"
	grep -Fxq -- "$prefix/share/icons/hicolor/$icon" "$tmp/build/install_manifest.txt"
done
[[ ! -e "$tmp/home/.local/state/opus-mc/default-mail.json" ]]
[[ ! -e "$tmp/home/.config/mimeapps.list" ]]

for action in --check --build-only --deps --uninstall; do
	if output="$(run "$tmp/build" "$action" --default-mail --prefix "$prefix" 2>&1)"; then
		printf 'installer unexpectedly combined default selection with %s\n' "$action" >&2
		exit 1
	fi
	contains <(printf '%s' "$output") '--default-mail requires installation'
done
printf '#!/usr/bin/env bash\nprintf "0\\n"\n' >"$tmp/bin/id"
chmod +x "$tmp/bin/id"
if output="$(run "$tmp/build" --default-mail --system 2>&1)"; then
	printf 'installer unexpectedly allowed root to select a desktop user default\n' >&2
	exit 1
fi
contains <(printf '%s' "$output") '--default-mail must run as your desktop user'
rm "$tmp/bin/id"

profile="$tmp/profile"
runtime_log="$tmp/runtime-log"
akonadi_log="$tmp/akonadi-log"
launch() {
	env HOME="$tmp/home" PATH="$tmp/bin:$PATH" \
		OPUS_MC_PROFILE_ROOT="$profile" MOCK_RUNTIME_LOG="$runtime_log" \
		OPUS_MC_SESSION_MODE="${OPUS_MC_TEST_SESSION_MODE:-private}" \
		MOCK_AKONADI_LOG="$akonadi_log" \
		DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent-native-kmail-bus \
		"$prefix/bin/opus-mc" "$@"
}
literal_subject="A quoted subject; \$(not a command)"
MOCK_AKONADI_STOP_EXIT=4 launch --subject "$literal_subject" 'mailto:alice@example.test'
contains "$runtime_log" "config=$profile/config"
contains "$runtime_log" "data=$profile/data"
contains "$runtime_log" "cache=$profile/cache"
contains "$runtime_log" "state=$profile/state"
contains "$runtime_log" 'instance=opus-mc-'
contains "$runtime_log" 'argc=3'
contains "$runtime_log" "arg=$literal_subject"
# Owner-only local data (#265): the app and its backend inherit umask 077, so
# mail, caches, drafts, and settings are created 0600 in 0700 directories.
contains "$runtime_log" 'umask=0077'
for dir in "$profile/config" "$profile/data" "$profile/cache" "$profile/state"; do
	[[ "$(stat -c %a "$dir")" == 700 ]] || {
		printf 'profile directory is not owner-only: %s\n' "$dir" >&2
		exit 1
	}
done
[[ "$(stat -c %a "$profile/config/kmail2rc")" == 600 ]] || {
	printf 'profile file is not owner-only: %s\n' "$profile/config/kmail2rc" >&2
	exit 1
}
instance="$(sed -n 's/^instance=//p' "$runtime_log")"
[[ ! -e "$akonadi_log" ]]
mkdir -p "$tmp/home/.local/share/icons/test-theme"
printf 'theme\n' >"$tmp/home/.local/share/icons/test-theme/index.theme"
printf '[KDE]\nwidgetStyle=DesktopTestStyle\n' >"$tmp/home/.config/kdeglobals"
printf '[Common]\ntest=desktop-setting\n' >"$tmp/home/.config/starklyrc"
printf '\n[Private]\ntoken=host-secret\n' >>"$tmp/home/.config/kmail2rc"
MOCK_READ_APPEARANCE=1 XDG_CONFIG_HOME="$tmp/home/.config" \
	XDG_DATA_HOME="$tmp/home/.local/share" launch
contains "$runtime_log" 'style=DesktopTestStyle'
contains "$runtime_log" 'style-setting=desktop-setting'
contains "$runtime_log" 'host-mail=isolated'
contains "$runtime_log" 'user-icon-theme=available'
printf '[KDE]\nwidgetStyle=ChangedDesktopStyle\n' >"$tmp/home/.config/kdeglobals"
MOCK_READ_APPEARANCE=1 XDG_CONFIG_HOME="$tmp/home/.config" \
	XDG_DATA_HOME="$tmp/home/.local/share" launch
contains "$runtime_log" 'style=ChangedDesktopStyle'
contains "$tmp/home/.config/kdeglobals" 'widgetStyle=ChangedDesktopStyle'
contains "$tmp/home/.config/kmail2rc" 'token=host-secret'
if compgen -G "$profile/state/desktop-appearance.*" >/dev/null; then
	printf 'launcher left temporary appearance settings behind\n' >&2
	exit 1
fi
MOCK_START_AKONADI=1 launch
contains "$akonadi_log" "--instance $instance stop --wait"
[[ ! -e "$profile/state/mock-control-pid" ]]
if output="$(MOCK_START_AKONADI=1 MOCK_AKONADI_STOP_EXIT=4 launch 2>&1)"; then
	printf 'launcher unexpectedly swallowed a backend shutdown failure\n' >&2
	exit 1
fi
contains <(printf '%s' "$output") 'could not stop the private Akonadi instance cleanly'
contains "$tmp/home/.config/kmail2rc" 'native profile'
contains "$profile/config/kmail2rc" 'opus profile'
[[ ! -e "$profile/state/session-bus" ]]
if MOCK_KMAIL_EXIT=7 launch; then
	printf 'launcher unexpectedly swallowed an application failure\n' >&2
	exit 1
else
	[[ "$?" == 7 ]]
fi

exec {lock_fd}>"$profile/state/launcher.lock"
flock "$lock_fd"
if output="$(launch 2>&1)"; then
	printf 'launcher unexpectedly allowed concurrent access to its profile\n' >&2
	exit 1
fi
contains <(printf '%s' "$output") 'already running'
flock -u "$lock_fd"
exec {lock_fd}>&-

desktop_env env PATH="$tmp/bin:$PATH" OPUS_MC_SESSION_MODE=desktop \
	OPUS_MC_PROFILE_ROOT="$tmp/desktop-profile-test" MOCK_RUNTIME_LOG="$tmp/desktop-runtime-log" \
	MOCK_AKONADI_LOG="$tmp/desktop-akonadi-log" \
	MOCK_DIALOG_LOG="$tmp/desktop-dialog-log" \
	dbus-run-session -- bash -s -- "$prefix/bin/opus-mc" "$tmp/desktop-runtime-log" "$tmp/desktop-profile-test" <<'DESKTOP'
set -euo pipefail
launcher="$1" log="$2" profile="$3"
"$launcher" --subject 'Literal desktop subject'
grep -Fq "bus=$DBUS_SESSION_BUS_ADDRESS" "$log"
grep -Fq 'mode=desktop' "$log"
grep -Fq 'namespace=io.github.mikepadiernos.opus_mc.p' "$log"
[[ -f "$profile/state/desktop-session-v1" && ! -e "$profile/state/session-bus" ]]
rm "$profile/state/desktop-session-v1"
if "$launcher" >"$profile/adopt.log" 2>&1; then
    printf 'existing profile was adopted without consent\n' >&2
    exit 1
fi
grep -Fq -- '--adopt-desktop-session' "$profile/adopt.log"
MOCK_DIALOG_EXIT=1 "$launcher" --desktop-launch
[[ ! -e "$profile/state/desktop-session-v1" ]]
grep -Fq -- '--warningyesno' "$MOCK_DIALOG_LOG"
"$launcher" --desktop-launch
[[ -f "$profile/state/desktop-session-v1" ]]
rm "$profile/state/desktop-session-v1"
"$launcher" --adopt-desktop-session
if MOCK_RUNTIME_CHECK_EXIT=9 MOCK_RUNTIME_CHECK_ERROR='Unsupported account provider' \
    "$launcher" --desktop-launch >"$profile/preflight.log" 2>&1; then
    printf 'desktop launcher swallowed a failed runtime preflight\n' >&2
    exit 1
fi
grep -Fq -- '--detailederror' "$MOCK_DIALOG_LOG"
grep -Fq 'Unsupported account provider' "$MOCK_DIALOG_LOG"
if MOCK_KMAIL_EXIT=7 "$launcher" --desktop-launch >"$profile/failed-app.log" 2>&1; then
    printf 'desktop launcher swallowed an application failure\n' >&2
    exit 1
fi
grep -Fq 'stopped with status 7' "$MOCK_DIALOG_LOG"
[[ ! -e "$profile/state/session-bus" ]]
instance="$(sed -n 's/^instance=//p' "$log")"
service="org.freedesktop.Akonadi.Control.$instance"
dbus-test-tool echo --session --name="$service" &
owner_pid=$!
trap 'kill "$owner_pid"; wait "$owner_pid" || true' EXIT
for ((attempt = 0; attempt < 100; attempt++)); do
    owner="$(dbus-send --session --dest=org.freedesktop.DBus --type=method_call \
        --print-reply /org/freedesktop/DBus org.freedesktop.DBus.NameHasOwner "string:$service")"
    [[ "$owner" != *"boolean true"* ]] || break
    sleep 0.05
done
[[ "$owner" == *"boolean true"* ]]
if "$launcher" >"$profile/external.log" 2>&1; then
    printf 'launcher reused an independently started backend\n' >&2
    exit 1
fi
grep -Fq 'already running outside this launcher' "$profile/external.log"
kill -0 "$owner_pid"
DESKTOP

# A synthetic owner on the real private bus receives a second mailto launch.
cp "$payload/bin/opus-mc" "$tmp/original-payload"
cat >"$payload/bin/opus-mc" <<'APP'
#!/usr/bin/env bash
set -euo pipefail
if [[ -e "$MOCK_HOLD.started" ]]; then
    printf 'bus=%s\n' "$DBUS_SESSION_BUS_ADDRESS" >"$MOCK_FORWARD_LOG"
    printf 'arg=%s\n' "$@" >>"$MOCK_FORWARD_LOG"
    exit 0
fi
touch "$MOCK_HOLD.started"
service_hash="$(printf '%s' "$AKONADI_INSTANCE" | sha256sum)"
dbus-test-tool echo --session --name="io.github.mikepadiernos.opus_mc.p${service_hash:0:16}" &
owner_pid=$!
trap 'kill "$owner_pid"; wait "$owner_pid" || true' EXIT
for ((attempt = 0; attempt < 200; attempt++)); do
    [[ -e "$MOCK_HOLD" ]] || exit 0
    sleep 0.05
done
exit 1
APP
export MOCK_HOLD="$tmp/hold" MOCK_FORWARD_LOG="$tmp/forward-log"
touch "$MOCK_HOLD"
launch &
running=$!
for ((attempt = 0; attempt < 100; attempt++)); do
	if [[ -s "$profile/state/session-bus" ]]; then
		private_bus="$(cat "$profile/state/session-bus")"
		if owner="$(DBUS_SESSION_BUS_ADDRESS="$private_bus" dbus-send --session \
			--dest=org.freedesktop.DBus --type=method_call --print-reply \
			/org/freedesktop/DBus org.freedesktop.DBus.NameHasOwner \
			"string:io.github.mikepadiernos.opus_mc.p$(printf '%s' "$instance" | sha256sum | cut -c1-16)")" &&
			[[ "$owner" == *"boolean true"* ]]; then
			break
		fi
	fi
	sleep 0.05
done
launch --subject "$literal_subject" 'mailto:second@example.test?body=Keep%20this'
contains "$MOCK_FORWARD_LOG" "bus=$private_bus"
contains "$MOCK_FORWARD_LOG" "arg=$literal_subject"
contains "$MOCK_FORWARD_LOG" 'arg=mailto:second@example.test?body=Keep%20this'
kill -0 "$running"
rm "$MOCK_HOLD"
wait "$running"
[[ ! -e "$profile/state/session-bus" ]]
cp "$tmp/original-payload" "$payload/bin/opus-mc"
unset MOCK_HOLD MOCK_FORWARD_LOG

legacy_service="$payload/share/dbus-1/services/org.kde.kmail.service"
mkdir -p "$(dirname "$legacy_service")"
printf 'installer-owned legacy service\n' >"$legacy_service"
printf '%s\n' "$legacy_service" >>"$tmp/build/install_manifest.txt"
printf 'installer-owned legacy binary\n' >"$payload/bin/kmail"
printf '%s\n' "$payload/bin/kmail" >>"$tmp/build/install_manifest.txt"
printf 'untracked file\n' >"$payload/bin/untracked"
output="$(run "$tmp/build" --prefix "$prefix")"
contains <(printf '%s' "$output") 'files installed'
if [[ -e "$legacy_service" ]]; then
	printf 'upgrade kept an obsolete KMail activation service\n' >&2
	exit 1
fi
[[ ! -e "$payload/bin/kmail" ]]
if grep -Fxq "$legacy_service" "$tmp/build/install_manifest.txt"; then
	printf 'upgrade kept an obsolete KMail activation service in its manifest\n' >&2
	exit 1
fi
contains "$payload/bin/untracked" 'untracked file'
rm "$payload/bin/untracked"
contains "$prefix/bin/kmail" 'native kmail'
contains "$profile/config/kmail2rc" 'opus profile'

output="$(run "$tmp/build" --prefix "$prefix" --default-mail)"
contains <(printf '%s' "$output") 'Default mailto handler selected'
[[ -f "$tmp/home/.local/state/opus-mc/default-mail.json" ]]
[[ -f "$tmp/home/.local/share/applications/$desktop_id" ]]

export MOCK_BAD_INSTALL=1
if output="$(run "$tmp/build" --prefix "$prefix" 2>&1)"; then
	printf 'installer unexpectedly installed a file outside its private payload\n' >&2
	exit 1
fi
unset MOCK_BAD_INSTALL
contains <(printf '%s' "$output") 'outside the private payload'
contains "$prefix/bin/kmail" 'native kmail'
[[ -x "$prefix/bin/opus-mc" ]]

if output="$(MOCK_RUNTIME_CHECK_EXIT=8 run "$tmp/build" --prefix "$prefix" 2>&1)"; then
	printf 'installer unexpectedly copied a runtime that failed preflight\n' >&2
	exit 1
fi
contains <(printf '%s' "$output") 'staged desktop runtime preflight failed'
[[ -x "$prefix/bin/opus-mc" ]]

if output="$(run "$tmp/build" --prefix "$tmp/other-prefix" 2>&1)"; then
	printf 'installer unexpectedly reused a build tree for another prefix\n' >&2
	exit 1
fi
contains <(printf '%s' "$output") 'uninstall it first'

output="$(run "$tmp/build" --clean --check --prefix "$prefix")"
contains <(printf '%s' "$output") 'Configuration succeeded'
[[ -f "$tmp/build/install_manifest.txt" ]]
output="$(run "$tmp/build" --uninstall)"
contains <(printf '%s' "$output") 'installed files'
[[ ! -e "$prefix/bin/opus-mc" && ! -e "$payload/bin/opus-mc" && ! -e "$desktop" ]]
for icon in "${app_icons[@]}"; do
	[[ ! -e "$prefix/share/icons/hicolor/$icon" ]]
done
[[ ! -e "$tmp/home/.local/share/applications/$desktop_id" ]]
[[ ! -e "$tmp/home/.local/state/opus-mc/default-mail.json" ]]
contains "$prefix/bin/kmail" 'native kmail'
contains "$prefix/share/applications/org.kde.kmail2.desktop" 'native desktop'
contains "$tmp/home/.config/kmail2rc" 'native profile'
contains "$profile/config/kmail2rc" 'opus profile'

if output="$(MOCK_MISSING_ICON="scalable/apps/$app_icon.svg" run "$tmp/build" --prefix "$prefix" 2>&1)"; then
	printf 'installer unexpectedly accepted a payload without the application icon\n' >&2
	exit 1
fi
contains <(printf '%s' "$output") "application icon is missing from the staged payload: scalable/apps/$app_icon.svg"
[[ ! -e "$prefix/bin/opus-mc" && ! -e "$desktop" ]]

output="$(run "$tmp/build" --prefix "$prefix")"
[[ -x "$prefix/bin/opus-mc" ]]
cp "$tmp/build/install_manifest.txt" "$tmp/good-manifest"
printf '%s\n' "$prefix/bin/kmail" >>"$tmp/build/install_manifest.txt"
if output="$(run "$tmp/build" --uninstall 2>&1)"; then
	printf 'uninstaller unexpectedly accepted the native KMail binary\n' >&2
	exit 1
fi
[[ -x "$prefix/bin/opus-mc" ]]
contains "$prefix/bin/kmail" 'native kmail'
cp "$tmp/good-manifest" "$tmp/build/install_manifest.txt"
run "$tmp/build" --uninstall >/dev/null

printf '/etc/passwd\n' >"$tmp/build/install_manifest.txt"
if output="$(run "$tmp/build" --uninstall 2>&1)"; then
	printf 'uninstaller unexpectedly accepted a path outside the prefix\n' >&2
	exit 1
fi
contains <(printf '%s' "$output") 'refusing to remove manifest path outside'

mkdir -p "$tmp/not-a-build"
touch "$tmp/not-a-build/keep"
if output="$(run "$tmp/not-a-build" --clean --check --prefix "$prefix" 2>&1)"; then
	printf 'installer unexpectedly cleaned a non-CMake directory\n' >&2
	exit 1
fi
contains <(printf '%s' "$output") 'not a CMake build tree'
[[ -f "$tmp/not-a-build/keep" ]]

if output="$(run "$tmp/build" --check --jobs 0 2>&1)"; then
	printf 'installer unexpectedly accepted an invalid job count\n' >&2
	exit 1
fi
contains <(printf '%s' "$output") '--jobs needs a positive integer'

if output="$(run "$tmp/build" --check --jobs 2 --prefix 2>&1)"; then
	printf 'installer unexpectedly accepted an empty prefix\n' >&2
	exit 1
fi
if output="$(run "$tmp/build" --check --prefix --system 2>&1)"; then
	printf 'installer unexpectedly consumed another option as its prefix\n' >&2
	exit 1
fi

if output="$(run "$tmp/build" --check -DCMAKE_INSTALL_PREFIX=/tmp/elsewhere 2>&1)"; then
	printf 'installer unexpectedly accepted a CMake install-prefix override\n' >&2
	exit 1
fi
contains <(printf '%s' "$output") 'set the install location with --prefix'

if output="$(run "$tmp/build" --check --prefix "$tmp/quote\"prefix" 2>&1)"; then
	printf 'installer unexpectedly accepted a CMake-unsafe prefix\n' >&2
	exit 1
fi
contains <(printf '%s' "$output") 'install prefix cannot contain'

mkdir -p "$tmp/legacy-build"
printf 'CMAKE_HOME_DIRECTORY:INTERNAL=%s\nCMAKE_INSTALL_PREFIX:PATH=%s\n' \
	"$SRC_DIR" "$prefix" >"$tmp/legacy-build/CMakeCache.txt"
printf '%s\n' "$prefix/bin/kmail" >"$tmp/legacy-build/install_manifest.txt"
if output="$(run "$tmp/legacy-build" --uninstall 2>&1)"; then
	printf 'uninstaller unexpectedly accepted a legacy KMail installation\n' >&2
	exit 1
fi
contains <(printf '%s' "$output") 'legacy install layout'
contains "$prefix/bin/kmail" 'native kmail'

# Exercise real CMake DESTDIR manifests, including shared-library symlinks.
mkdir -p "$tmp/source/packaging/runtime"
cp "$SRC_DIR/install.sh" "$tmp/source/install.sh"
cp "$SRC_DIR/packaging/opus-mc" "$SRC_DIR/packaging/opus-mc-session" "$tmp/source/packaging/"
cp "$SRC_DIR/packaging/default-mail.py" "$tmp/source/packaging/"
cp "$SRC_DIR/packaging/runtime-data.py" "$tmp/source/packaging/"
cp "$SRC_DIR/packaging/runtime/agents.json" "$tmp/source/packaging/runtime/"
printf '#!/bin/sh\nexit 0\n' >"$tmp/source/runtime-check"
cat >"$tmp/source/packaging/runtime/CMakeLists.txt" <<'CMAKE'
cmake_minimum_required(VERSION 3.30)
project(runtime_fixture NONE)
add_custom_target(qt6keychain)
add_custom_target(KPim6GAPICore)
add_custom_target(KPim6MailTransport)
add_custom_target(accountwizard)
install(FILES agents.json DESTINATION share/opus-mc/runtime COMPONENT OpusRuntime)
CMAKE
cat >"$tmp/source/app" <<'APP'
#!/usr/bin/env bash
printf 'desktop launched\n' >"$MOCK_DESKTOP_LOG"
printf 'arg=%s\n' "$@" >>"$MOCK_DESKTOP_LOG"
APP
printf 'fixture desktop\n' >"$tmp/source/native.desktop"
printf '<svg/>\n' >"$tmp/source/icon.svg"
cat >"$tmp/source/CMakeLists.txt" <<'CMAKE'
cmake_minimum_required(VERSION 3.30)
project(installer_fixture NONE)
install(PROGRAMS app DESTINATION bin RENAME opus-mc)
install(PROGRAMS runtime-check DESTINATION libexec RENAME opus-mc-runtime-check)
install(FILES native.desktop DESTINATION share/applications RENAME org.kde.kmail2.desktop)
foreach(size 16x16 22x22 32x32 scalable)
    install(FILES icon.svg DESTINATION share/icons/hicolor/${size}/apps RENAME io.github.mikepadiernos.opus-mc.svg)
endforeach()
install(FILES icon.svg DESTINATION share/icons/hicolor/scalable/apps RENAME io.github.mikepadiernos.opus-mc-symbolic.svg)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/libfixture.so.1" "fixture library\n")
file(CREATE_LINK libfixture.so.1 "${CMAKE_CURRENT_BINARY_DIR}/libfixture.so" SYMBOLIC)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/libfixture.so"
    "${CMAKE_CURRENT_BINARY_DIR}/libfixture.so.1" DESTINATION lib)
CMAKE
fixture_prefix="$tmp/real prefix % \`"
desktop_env "$tmp/source/install.sh" --build-dir "$tmp/real-build" \
	--prefix "$fixture_prefix" --default-mail >/dev/null
[[ -L "$fixture_prefix/lib/opus-mc/lib/libfixture.so" ]]
[[ -x "$fixture_prefix/bin/opus-mc" ]]
desktop-file-validate "$fixture_prefix/share/applications/$desktop_id"
for icon in "${app_icons[@]}"; do
	[[ -f "$fixture_prefix/share/icons/hicolor/$icon" ]]
done
desktop_env env PATH="$tmp/bin:$PATH" MOCK_AKONADI_LOG="$akonadi_log" \
	MOCK_DESKTOP_LOG="$tmp/desktop-log" OPUS_MC_PROFILE_ROOT="$tmp/desktop-profile" \
	dbus-run-session -- gio launch "$fixture_prefix/share/applications/$desktop_id"
for ((attempt = 0; attempt < 100; attempt++)); do
	[[ ! -f "$tmp/desktop-log" ]] || break
	sleep 0.05
done
contains "$tmp/desktop-log" 'desktop launched'
flock --wait 5 "$tmp/desktop-profile/state/launcher.lock" true
rm "$tmp/desktop-log"
desktop_env env PATH="$tmp/bin:$PATH" MOCK_AKONADI_LOG="$akonadi_log" \
	MOCK_DESKTOP_LOG="$tmp/desktop-log" OPUS_MC_PROFILE_ROOT="$tmp/desktop-profile" \
	dbus-run-session -- gio open 'mailto:integration@example.test?subject=100%25'
for ((attempt = 0; attempt < 100; attempt++)); do
	[[ ! -f "$tmp/desktop-log" ]] || break
	sleep 0.05
done
contains "$tmp/desktop-log" 'arg=mailto:integration@example.test?subject=100%25'
flock --wait 5 "$tmp/desktop-profile/state/launcher.lock" true
output="$(desktop_env "$tmp/source/install.sh" --build-dir "$tmp/real-build" \
	--uninstall)"
if [[ -e "$fixture_prefix/bin/opus-mc" || -e "$fixture_prefix/lib/opus-mc/lib/libfixture.so" ||
	-e "$fixture_prefix/share/icons/hicolor/scalable/apps/$app_icon.svg" ]]; then
	printf 'real-CMake uninstall left installed files behind: %s\n' "$output" >&2
	cat "$tmp/real-build/install_manifest.txt" >&2
	exit 1
fi

echo "Installer tests passed."
