#!/usr/bin/env bash
# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
#
# Build and install opus-mc from this checkout.
set -euo pipefail

SRC_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
BUILD_DIR="${OPUS_MC_BUILD_DIR:-$SRC_DIR/build-install}"
BUILD_TYPE=Release
PREFIX=""
SCOPE=""
MODE=install
MODE_SET=0
CLEAN=0
INSTALL_DEPS=0
CROSS_PLATFORM=0
DEFAULT_MAIL=0
JOBS=""
EXTRA_CMAKE_ARGS=()
LOG_DIR=""
STAGE_DIR=""
INSTALL_COPY_STARTED=0
JOB_MEMORY_KIB=$((1536 * 1024))
DESKTOP_ID=io.github.mikepadiernos.opus-mc.desktop
APP_ICON=io.github.mikepadiernos.opus-mc
APP_ICONS=("16x16/apps/$APP_ICON.svg" "22x22/apps/$APP_ICON.svg" "32x32/apps/$APP_ICON.svg"
    "scalable/apps/$APP_ICON.svg" "scalable/apps/$APP_ICON-symbolic.svg")

if [[ -t 1 && -z "${NO_COLOR:-}" ]]; then
    BLUE=$'\033[34m' BOLD=$'\033[1m' YELLOW=$'\033[33m' RED=$'\033[31m' RESET=$'\033[0m'
else
    BLUE="" BOLD="" YELLOW="" RED="" RESET=""
fi

say() { printf '%s==>%s %s\n' "${BLUE}${BOLD}" "$RESET" "$*"; }
note() { printf '    %s\n' "$*"; }
warn() { printf '%swarning:%s %s\n' "${YELLOW}${BOLD}" "$RESET" "$*" >&2; }
die() {
    printf '%serror:%s %s\n' "${RED}${BOLD}" "$RESET" "$*" >&2
    exit 1
}

usage() {
    cat <<'EOF'
Usage: ./install.sh [options]

Build and install Plasma Opus Mail Client from the current source checkout.
The default install is per-user under ~/.local and does not need root access.
KMail is kept intact: the payload is private and is launched as opus-mc.

Install location:
  --user             use ~/.local (default)
  --system           use /usr/local (sudo is used only when needed)
  --prefix DIR       use a custom prefix (sudo only when needed)
  --default-mail     opt in to default email handling for the invoking user

Build:
  --debug            use CMAKE_BUILD_TYPE=Debug (default: Release)
  --jobs N, -j N     parallel build jobs (default: available CPU count,
                     limited by available memory)
  --clean            remove this installer's CMake build tree first
  --build-dir DIR    use a different build tree
  -DNAME=VALUE       pass an additional CMake cache option
  --cross-platform   opt in to CMake's non-target-platform build flag

Actions:
  --check            configure only and report missing dependencies
  --build-only       configure and build without installing
  --deps             print the Arch-family dependency package list
  --install-deps     install that list with pacman, then continue
  --uninstall        remove only files recorded in this build's install manifest
  -h, --help         show this help

Environment:
  OPUS_MC_BUILD_DIR  build tree to use instead of ./build-install
  CMAKE_BUILD_PARALLEL_LEVEL  default parallel job count
  NO_COLOR          disable colored output
  OPUS_MC_PROFILE_ROOT  absolute runtime profile location (launcher only)

Launch with opus-mc or the Plasma Opus Mail Client application-menu entry.
The launcher uses a separate profile and Akonadi instance on the desktop bus.
Existing private-session profiles require opus-mc --adopt-desktop-session.
The default build target is Linux on Arch Linux, CachyOS, or XrayOS.
EOF
}

set_mode() {
    local requested="$1"
    if ((MODE_SET)) && [[ "$MODE" != "$requested" ]]; then
        die "actions cannot be combined (see --help)"
    fi
    MODE="$requested"
    MODE_SET=1
}

while (($#)); do
    case "$1" in
        --user) SCOPE=user ;;
        --system) SCOPE=system ;;
        --prefix)
            shift
            [[ -n "${1:-}" && "$1" != -* ]] || die "--prefix needs a directory"
            PREFIX="$1"
            SCOPE=custom
            ;;
        --prefix=*)
            PREFIX="${1#*=}"
            [[ -n "$PREFIX" ]] || die "--prefix needs a directory"
            SCOPE=custom
            ;;
        --debug) BUILD_TYPE=Debug ;;
        --jobs | -j)
            shift
            JOBS="${1:-}"
            [[ -n "$JOBS" ]] || die "--jobs needs a positive integer"
            ;;
        --jobs=*)
            JOBS="${1#*=}"
            [[ -n "$JOBS" ]] || die "--jobs needs a positive integer"
            ;;
        --clean) CLEAN=1 ;;
        --build-dir)
            shift
            BUILD_DIR="${1:-}"
            [[ -n "$BUILD_DIR" && "$BUILD_DIR" != -* ]] || die "--build-dir needs a directory"
            ;;
        --build-dir=*)
            BUILD_DIR="${1#*=}"
            [[ -n "$BUILD_DIR" ]] || die "--build-dir needs a directory"
            ;;
        --cross-platform) CROSS_PLATFORM=1 ;;
        --default-mail) DEFAULT_MAIL=1 ;;
        --check) set_mode check ;;
        --build-only) set_mode build ;;
        --deps) set_mode deps ;;
        --install-deps) INSTALL_DEPS=1 ;;
        --uninstall) set_mode uninstall ;;
        -D?*) EXTRA_CMAKE_ARGS+=("$1") ;;
        -h | --help)
            usage
            exit 0
            ;;
        *) die "unknown option: $1 (see --help)" ;;
    esac
    shift
done

if ((DEFAULT_MAIL)); then
    [[ "$MODE" == install ]] || die "--default-mail requires installation, not --$MODE"
    [[ "$(id -u)" -ne 0 ]] ||
        die "--default-mail must run as your desktop user, not root; --system elevates file operations only"
fi

if [[ -n "$JOBS" ]]; then
    [[ "$JOBS" =~ ^[1-9][0-9]*$ ]] || die "--jobs needs a positive integer"
elif [[ "${CMAKE_BUILD_PARALLEL_LEVEL:-}" =~ ^[1-9][0-9]*$ ]]; then
    JOBS="$CMAKE_BUILD_PARALLEL_LEVEL"
fi

for arg in "${EXTRA_CMAKE_ARGS[@]}"; do
    case "$arg" in
        -DCMAKE_INSTALL_PREFIX*) die "set the install location with --prefix, --user, or --system" ;;
    esac
    case "$arg" in
        -DOPUS_MC_ENABLE_CROSS_PLATFORM_SUPPORT=ON) CROSS_PLATFORM=1 ;;
    esac
done

if [[ "$MODE" == uninstall ]] && ((CLEAN || INSTALL_DEPS || CROSS_PLATFORM)); then
    die "--clean, --install-deps, and --cross-platform cannot be combined with --uninstall"
fi

case "$SCOPE" in
    user) PREFIX="$HOME/.local" ;;
    system) PREFIX=/usr/local ;;
    custom) ;;
    *)
        if [[ "$MODE" == uninstall && -f "$BUILD_DIR/CMakeCache.txt" ]]; then
            PREFIX="$(sed -n 's/^CMAKE_INSTALL_PREFIX:PATH=//p' "$BUILD_DIR/CMakeCache.txt" | head -n 1)"
            [[ "$PREFIX" == */lib/opus-mc ]] ||
                die "legacy install layout detected; refusing to remove files that may belong to KMail"
            PREFIX="${PREFIX%/lib/opus-mc}"
        else
            PREFIX="$HOME/.local"
        fi
        ;;
esac
[[ -n "$PREFIX" ]] || die "could not determine the install prefix"
[[ "$PREFIX" == /* ]] || PREFIX="$PWD/$PREFIX"
PREFIX="$(realpath -m -- "$PREFIX")"
BUILD_DIR="$(realpath -m -- "$BUILD_DIR")"
[[ "$PREFIX" != *$'\n'* && "$PREFIX" != *$'\r'* && "$PREFIX" != *';'* &&
    "$PREFIX" != *'"'* && "$PREFIX" != *"\\"* && "$PREFIX" != *'$'* ]] ||
    die "install prefix cannot contain newlines, semicolons, quotes, backslashes, or dollar signs"
[[ "$PREFIX" != / && "$PREFIX" != "$SRC_DIR" ]] || die "unsafe install prefix: $PREFIX"
[[ "$BUILD_DIR" != / && "$BUILD_DIR" != "$SRC_DIR" && "$BUILD_DIR" != "$HOME" ]] ||
    die "unsafe build directory: $BUILD_DIR"
case "$SRC_DIR/" in
    "$BUILD_DIR/"*) die "build directory cannot contain the source tree: $BUILD_DIR" ;;
esac
LOG_DIR="$BUILD_DIR/install-logs"
PAYLOAD_DIR="$PREFIX/lib/opus-mc"

readonly ARCH_PACKAGES=(
    base-devel cmake ninja extra-cmake-modules gettext pkgconf dbus util-linux patch
    python xdg-utils desktop-file-utils kdialog
    qt6-base qt6-webengine qt6-svg qt6-tools qtkeychain-qt6
    kbookmarks kconfig kcrash kdbusaddons kguiaddons ki18n kitemviews kjobwidgets
    kio kcmutils knotifications knotifyconfig kparts kservice sonnet kwidgetsaddons
    kwindowsystem kxmlgui kiconthemes kcontacts kcalendarcore kstatusnotifieritem
    akonadi akonadi-contacts akonadi-mime akonadi-search kidentitymanagement kldap
    kmailtransport kpimtextedit kmime libgravatar libkdepim libkleo
    libksieve mailcommon messagelib pimcommon ktnef ktextaddons gpgmepp qgpgme-qt6
    libgpg-error plasma-activities plasma-integration kdoctools libsecret libkgapi kwallet ksmtp
)

print_deps() {
    printf 'Build dependencies for Arch Linux, CachyOS, and XrayOS:\n'
    printf '  sudo pacman -S --needed'
    printf ' %s' "${ARCH_PACKAGES[@]}"
    printf '\n\n'
    printf 'CMake requires Qt 6.10+, KDE Frameworks 6.31+, and KDE PIM 6.9.0+.\n'
    printf 'The package manager may not provide versions new enough for this source;\n'
    printf 'the configure step checks all required package versions.\n'
}

if [[ "$MODE" == deps ]]; then
    print_deps
    exit 0
fi

if ((INSTALL_DEPS)); then
    [[ "$MODE" == install || "$MODE" == build ]] ||
        die "--install-deps cannot be combined with --check, --deps, or --uninstall"
    [[ -r /etc/os-release ]] || die "cannot identify the distribution from /etc/os-release"
    os_id="$(sed -n 's/^ID=["'\'']\{0,1\}\([^"'\'']*\)["'\'']\{0,1\}$/\1/p' /etc/os-release | head -n 1)"
    case "$os_id" in
        arch | cachyos | xrayos) ;;
        *) die "--install-deps supports Arch Linux, CachyOS, and XrayOS only (detected: ${os_id:-unknown})" ;;
    esac
    command -v pacman >/dev/null || die "pacman is required for --install-deps"
    if [[ "$(id -u)" -eq 0 ]]; then
        pacman -S --needed "${ARCH_PACKAGES[@]}" || die "pacman could not install the build dependencies"
    else
        command -v sudo >/dev/null || die "sudo is required to install dependencies"
        sudo pacman -S --needed "${ARCH_PACKAGES[@]}" || die "pacman could not install the build dependencies"
    fi
fi

cache_value() {
    [[ -f "$BUILD_DIR/CMakeCache.txt" ]] || return 0
    sed -n "s/^$1:[^=]*=//p" "$BUILD_DIR/CMakeCache.txt" | head -n 1
}

canonical_source() {
    realpath -m -- "$1"
}

check_tools() {
    local missing=() cmake_version minimum_version tool
    command -v cmake >/dev/null || missing+=(cmake)
    command -v ninja >/dev/null || missing+=(ninja)
    command -v patch >/dev/null || missing+=(patch)
    if [[ -z "${CXX:-}" ]] && ! command -v c++ >/dev/null &&
        ! command -v g++ >/dev/null && ! command -v clang++ >/dev/null; then
        missing+=("C++ compiler")
    fi
    if [[ "$MODE" != build ]]; then
        for tool in dbus-run-session dbus-send flock akonadictl sha256sum; do
            command -v "$tool" >/dev/null || missing+=("$tool")
        done
    fi
    if ((DEFAULT_MAIL)); then
        for tool in python3 xdg-mime update-desktop-database; do
            command -v "$tool" >/dev/null || missing+=("$tool")
        done
    fi
    ((${#missing[@]} == 0)) || die "missing required tools: ${missing[*]} (see ./install.sh --deps)"

    cmake_version="$(cmake --version | sed -n 's/^cmake version \([0-9.]*\).*/\1/p' | head -n 1)"
    minimum_version="$(sed -n 's/^cmake_minimum_required(VERSION \([0-9.]*\).*/\1/p' "$SRC_DIR/CMakeLists.txt" | head -n 1)"
    [[ -n "$cmake_version" && -n "$minimum_version" ]] || die "could not determine the CMake version"
    [[ "$(printf '%s\n%s\n' "$minimum_version" "$cmake_version" | sort -V | head -n 1)" == "$minimum_version" ]] ||
        die "CMake $cmake_version is too old; this project needs $minimum_version or later"
}

path_writable() {
    local target="$1"
    while [[ ! -e "$target" && "$target" != / ]]; do
        target="$(dirname -- "$target")"
    done
    [[ -w "$target" ]]
}

as_owner() {
    local target="$1"
    shift
    if path_writable "$target" || [[ "$(id -u)" -eq 0 ]]; then
        "$@"
    else
        command -v sudo >/dev/null || die "$target is not writable and sudo is unavailable"
        sudo "$@"
    fi
}

validate_build_tree() {
    local home
    [[ -f "$BUILD_DIR/CMakeCache.txt" ]] || die "no CMake build tree found at $BUILD_DIR"
    home="$(cache_value CMAKE_HOME_DIRECTORY)"
    [[ "$(canonical_source "$home")" == "$SRC_DIR" ]] ||
        die "refusing to use build tree for another source directory: ${home:-unknown}; choose another build directory or --clean"
}

prepare_build_tree() {
    local home old_prefix saved_manifest=""
    if [[ -f "$BUILD_DIR/CMakeCache.txt" ]]; then
        home="$(cache_value CMAKE_HOME_DIRECTORY)"
        [[ -n "$home" && "$(canonical_source "$home")" == "$SRC_DIR" ]] ||
            die "refusing to use or clean a build tree for another source directory; choose another build directory"
        old_prefix="$(cache_value CMAKE_INSTALL_PREFIX)"
        if [[ -f "$BUILD_DIR/install_manifest.txt" && -n "$old_prefix" &&
            "$(realpath -m -- "$old_prefix")" != "$PAYLOAD_DIR" ]]; then
            die "this build tree installed under $old_prefix; uninstall it first or use --build-dir"
        fi
    elif [[ -d "$BUILD_DIR" && -n "$(ls -A -- "$BUILD_DIR")" && "$CLEAN" -eq 1 ]]; then
        die "refusing to delete $BUILD_DIR: it is not a CMake build tree"
    fi

    if ((CLEAN)) && [[ -e "$BUILD_DIR" ]]; then
        if [[ -f "$BUILD_DIR/install_manifest.txt" ]]; then
            saved_manifest="$(mktemp)"
            cp -- "$BUILD_DIR/install_manifest.txt" "$saved_manifest"
        fi
        say "Removing build tree $BUILD_DIR"
        rm -rf -- "$BUILD_DIR"
        mkdir -p -- "$BUILD_DIR"
        if [[ -n "$saved_manifest" ]]; then
            mv -- "$saved_manifest" "$BUILD_DIR/install_manifest.txt"
        fi
    fi
    mkdir -p -- "$LOG_DIR"
}

show_log_tail() {
    local log="$1"
    printf '\nLast output from %s:\n' "$log" >&2
    tail -n 30 -- "$log" >&2 || true
    note "Full log: $log"
}

configure() {
    local log="$LOG_DIR/configure.log"
    local args=(
        -S "$SRC_DIR"
        -B "$BUILD_DIR"
        -G Ninja
        "-DCMAKE_BUILD_TYPE=$BUILD_TYPE"
        -DBUILD_TESTING=OFF
    )
    args+=("${EXTRA_CMAKE_ARGS[@]}")
    args+=(
        "-DCMAKE_INSTALL_PREFIX=$PAYLOAD_DIR"
        -DKDE_INSTALL_USE_QT_SYS_PATHS=OFF
        -DKDE_INSTALL_BINDIR=bin
        -DKDE_INSTALL_LIBDIR=lib
        -DKDE_INSTALL_LIBEXECDIR=libexec
        -DKDE_INSTALL_PLUGINDIR=lib/qt6/plugins
        -DKDE_INSTALL_DATAROOTDIR=share
        "-DCMAKE_INSTALL_RPATH=$PAYLOAD_DIR/lib"
        -DCMAKE_INSTALL_RPATH_USE_LINK_PATH=ON
    )
    if ((CROSS_PLATFORM)); then
        args+=(-DOPUS_MC_ENABLE_CROSS_PLATFORM_SUPPORT=ON)
    fi
    say "Configuring $BUILD_TYPE build for $PREFIX"
    if ! cmake "${args[@]}" >"$log" 2>&1; then
        show_log_tail "$log"
        die "CMake configuration failed"
    fi
    note "Configuration succeeded; log: $log"
    log="$LOG_DIR/runtime-configure.log"
    say "Configuring pinned, profile-isolated mail and credential libraries"
    if ! cmake -S "$SRC_DIR/packaging/runtime" -B "$BUILD_DIR/runtime" -G Ninja \
        "-DCMAKE_BUILD_TYPE=$BUILD_TYPE" "${EXTRA_CMAKE_ARGS[@]}" \
        "-DCMAKE_INSTALL_PREFIX=$PAYLOAD_DIR" -DOPUS_MC_RUNTIME_TESTING=OFF >"$log" 2>&1; then
        show_log_tail "$log"
        die "private runtime configuration failed"
    fi
    note "Private runtime configuration succeeded; log: $log"
}

build_project() {
    local log="$LOG_DIR/build.log" jobs cores available by_memory memory_limited=0
    jobs="$JOBS"
    if [[ -z "$jobs" ]]; then
        cores="$(nproc 2>/dev/null || getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)"
        available="$(awk '/^MemAvailable:/ { print $2 }' /proc/meminfo 2>/dev/null || true)"
        jobs="$cores"
        if [[ "$available" =~ ^[0-9]+$ ]]; then
            by_memory=$((available / JOB_MEMORY_KIB))
            ((by_memory >= 1)) || by_memory=1
            if ((by_memory < jobs)); then
                jobs="$by_memory"
                memory_limited=1
            fi
        fi
    fi
    [[ "$jobs" =~ ^[1-9][0-9]*$ ]] || jobs=1
    say "Building with $jobs parallel job(s)"
    note "Build output is also saved to $log; individual steps can take several minutes."
    if ((memory_limited)) && [[ "$jobs" == 1 ]]; then
        note "Automatic parallelism is memory-limited; use --jobs N to override if enough memory is available."
    fi
    if ! cmake --build "$BUILD_DIR/runtime" --target qt6keychain KPim6GAPICore KPim6MailTransport \
        --parallel "$jobs" 2>&1 | tee "$LOG_DIR/runtime-build.log"; then
        die "private runtime build failed; full log: $LOG_DIR/runtime-build.log"
    fi
    if ! cmake --build "$BUILD_DIR" --parallel "$jobs" 2>&1 | tee "$log"; then
        die "build failed; full log: $log"
    fi
    note "Build succeeded; log: $log"
}

# Lists the paths the installer publishes outside the private payload.
launcher_paths() {
    local icon
    printf '%s\n' "$PREFIX/bin/opus-mc" "$PREFIX/share/applications/$DESKTOP_ID"
    for icon in "${APP_ICONS[@]}"; do
        printf '%s\n' "$PREFIX/share/icons/hicolor/$icon"
    done
}

# Succeeds when $1 is one of the launcher paths.
is_launcher_path() {
    local launcher
    while IFS= read -r launcher; do
        [[ "$1" != "$launcher" ]] || return 0
    done < <(launcher_paths)
    return 1
}

validate_manifest() {
    local manifest="$1" payload_only="${2:-0}" path real_path
    while IFS= read -r path || [[ -n "$path" ]]; do
        [[ -n "$path" ]] || continue
        case "$path" in
            "$PAYLOAD_DIR"/*) ;;
            *)
                is_launcher_path "$path" ||
                    die "refusing to remove manifest path outside the private payload: $path"
                ((payload_only == 0)) || die "install path outside the private payload: $path"
                ;;
        esac
        real_path="$(realpath -m -- "$(dirname -- "$path")")/$(basename -- "$path")"
        [[ "$real_path" == "$path" ]] ||
            die "refusing to follow an install path outside its recorded location: $path"
        if ((payload_only)); then
            [[ -e "$STAGE_DIR$path" || -L "$STAGE_DIR$path" ]] ||
                die "install manifest entry is missing from staging: $path"
        fi
    done <"$manifest"
}

# Publishes the payload's application icons where the desktop resolves launcher icons.
stage_app_icons() {
    local icon source target
    for icon in "${APP_ICONS[@]}"; do
        source="$STAGE_DIR$PAYLOAD_DIR/share/icons/hicolor/$icon"
        target="$STAGE_DIR$PREFIX/share/icons/hicolor/$icon"
        [[ -f "$source" ]] || die "application icon is missing from the staged payload: $icon"
        mkdir -p "$(dirname -- "$target")"
        install -m 644 "$source" "$target"
        printf '%s\n' "$PREFIX/share/icons/hicolor/$icon" >>"$BUILD_DIR/install_manifest.txt"
    done
}

stage_launchers() {
    local staged_prefix="$STAGE_DIR$PREFIX" exec_path
    mkdir -p "$staged_prefix/bin" "$staged_prefix/share/applications" "$STAGE_DIR$PAYLOAD_DIR/libexec"
    install -m 755 "$SRC_DIR/packaging/opus-mc" "$staged_prefix/bin/opus-mc"
    install -m 755 "$SRC_DIR/packaging/opus-mc-session" "$STAGE_DIR$PAYLOAD_DIR/libexec/opus-mc-session"
    install -m 755 "$SRC_DIR/packaging/runtime-data.py" "$STAGE_DIR$PAYLOAD_DIR/libexec/opus-mc-runtime-data"
    exec_path="$PREFIX/bin/opus-mc"
    exec_path="${exec_path//\`/\\\\\`}"
    exec_path="${exec_path//%/%%}"
    printf '%s\n' '[Desktop Entry]' 'Type=Application' 'Name=Plasma Opus Mail Client' \
        'Comment=Mail client with an independent profile' "Icon=$APP_ICON" \
        "Exec=/usr/bin/env \"$exec_path\" --desktop-launch %u" 'Terminal=false' 'Categories=Qt;KDE;Network;Email;' \
        'MimeType=x-scheme-handler/mailto;' \
        >"$staged_prefix/share/applications/$DESKTOP_ID"
    printf 'opus-mc\n' >"$STAGE_DIR$PAYLOAD_DIR/.opus-mc-installer"
    printf '\n%s\n' "$PREFIX/bin/opus-mc" "$PREFIX/share/applications/$DESKTOP_ID" \
        "$PAYLOAD_DIR/libexec/opus-mc-session" "$PAYLOAD_DIR/libexec/opus-mc-runtime-data" "$PAYLOAD_DIR/.opus-mc-installer" \
        >>"$BUILD_DIR/install_manifest.txt"
    stage_app_icons
}

cleanup_stage() {
    local status=$?
    if [[ -n "$STAGE_DIR" ]]; then
        if ((status != 0 && INSTALL_COPY_STARTED == 0)); then
            if [[ -f "$STAGE_DIR/previous-manifest" ]]; then
                cp -- "$STAGE_DIR/previous-manifest" "$BUILD_DIR/install_manifest.txt"
            else
                rm -f -- "$BUILD_DIR/install_manifest.txt"
            fi
        fi
        rm -rf -- "$STAGE_DIR"
    fi
}

remove_obsolete_payloads() {
    local path parent
    [[ -f "$STAGE_DIR/previous-manifest" ]] || return 0
    while IFS= read -r path || [[ -n "$path" ]]; do
        case "$path" in
            "$PAYLOAD_DIR"/*)
                if ! grep -Fxq -- "$path" "$STAGE_DIR/current-manifest"; then
                    as_owner "$(dirname -- "$path")" rm -f -- "$path"
                    parent="$(dirname -- "$path")"
                    while [[ "$parent" != "$PAYLOAD_DIR" ]]; do
                        as_owner "$parent" rmdir -- "$parent" 2>/dev/null || break
                        parent="$(dirname -- "$parent")"
                    done
                fi
                ;;
        esac
    done <"$STAGE_DIR/previous-manifest"
}

install_project() {
    local log="$LOG_DIR/install.log" path
    while IFS= read -r path; do
        if [[ -e "$path" || -L "$path" ]]; then
            [[ -f "$PAYLOAD_DIR/.opus-mc-installer" && -f "$BUILD_DIR/install_manifest.txt" ]] ||
                die "refusing to overwrite an untracked installation: $path"
        fi
    done < <(printf '%s\n' "$PAYLOAD_DIR" && launcher_paths)
    if [[ -f "$BUILD_DIR/install_manifest.txt" ]]; then
        validate_manifest "$BUILD_DIR/install_manifest.txt"
    fi
    STAGE_DIR="$(mktemp -d "$BUILD_DIR/install-stage.XXXXXX")"
    trap cleanup_stage EXIT
    if [[ -f "$BUILD_DIR/install_manifest.txt" ]]; then
        cp -- "$BUILD_DIR/install_manifest.txt" "$STAGE_DIR/previous-manifest"
    fi
    say "Staging the private payload for $PAYLOAD_DIR"
    if ! DESTDIR="$STAGE_DIR" cmake --install "$BUILD_DIR" >"$log" 2>&1; then
        show_log_tail "$log"
        die "installation staging failed"
    fi
    if ! DESTDIR="$STAGE_DIR" cmake --install "$BUILD_DIR/runtime" --component OpusRuntime >>"$log" 2>&1; then
        show_log_tail "$log"
        die "private runtime staging failed"
    fi
    [[ -f "$BUILD_DIR/runtime/install_manifest_OpusRuntime.txt" ]] || die "private runtime install manifest is missing"
    # CMake manifests may lack a final newline; keep the two path lists separate.
    printf '\n' >>"$BUILD_DIR/install_manifest.txt"
    cat "$BUILD_DIR/runtime/install_manifest_OpusRuntime.txt" >>"$BUILD_DIR/install_manifest.txt"
    validate_manifest "$BUILD_DIR/install_manifest.txt" 1
    stage_launchers
    validate_manifest "$BUILD_DIR/install_manifest.txt"
    local check_instance=opus-mc-installcheck check_hash
    check_hash="$(printf '%s' "$check_instance" | sha256sum)"
    if ! env AKONADI_INSTANCE="$check_instance" OPUS_MC_SESSION_MODE=desktop \
        OPUS_MC_PROFILE_NAMESPACE="io.github.mikepadiernos.opus_mc.p${check_hash:0:16}" \
        OPUS_MC_RUNTIME_POLICY="$STAGE_DIR$PAYLOAD_DIR/share/opus-mc/runtime/agents.json" \
        XDG_CONFIG_HOME="$STAGE_DIR/preflight/config" XDG_CONFIG_DIRS="$STAGE_DIR/preflight/empty" \
        LD_LIBRARY_PATH="$STAGE_DIR$PAYLOAD_DIR/lib" \
        "$STAGE_DIR$PAYLOAD_DIR/libexec/opus-mc-runtime-check" >>"$log" 2>&1; then
        show_log_tail "$log"
        die "staged desktop runtime preflight failed"
    fi
    cp -- "$BUILD_DIR/install_manifest.txt" "$STAGE_DIR/current-manifest"
    if ((DEFAULT_MAIL)); then
        python3 "$SRC_DIR/packaging/default-mail.py" prepare "$PREFIX" \
            "$STAGE_DIR$PREFIX/share/applications/$DESKTOP_ID" "$STAGE_DIR/default-mail.json"
    fi
    if [[ -f "$STAGE_DIR/previous-manifest" ]]; then
        cat "$STAGE_DIR/previous-manifest" >>"$BUILD_DIR/install_manifest.txt"
        sort -u "$BUILD_DIR/install_manifest.txt" -o "$BUILD_DIR/install_manifest.txt"
    fi
    say "Installing to $PREFIX"
    INSTALL_COPY_STARTED=1
    as_owner "$PREFIX" mkdir -p -- "$PREFIX"
    as_owner "$PREFIX" cp -R --remove-destination --preserve=mode,timestamps -- "$STAGE_DIR$PREFIX/." "$PREFIX/"
    remove_obsolete_payloads
    cp -- "$STAGE_DIR/current-manifest" "$BUILD_DIR/install_manifest.txt"
    note "$(grep -c . "$BUILD_DIR/install_manifest.txt") files installed or already current"
    if ((DEFAULT_MAIL)); then
        python3 "$SRC_DIR/packaging/default-mail.py" apply "$STAGE_DIR/default-mail.json"
        note "Default mailto handler selected for the invoking user; calendar and other defaults are not registered"
    fi
    note "Launch: $PREFIX/bin/opus-mc (KMail files and profile are unchanged)"
}

uninstall_project() {
    local manifest="$BUILD_DIR/install_manifest.txt" path parent removed=0 restored=0
    validate_build_tree
    [[ -f "$manifest" ]] || die "nothing to uninstall: $manifest is missing"
    [[ "$(realpath -m -- "$(cache_value CMAKE_INSTALL_PREFIX)")" == "$PAYLOAD_DIR" ]] ||
        die "requested prefix does not match the install recorded in this build tree"
    validate_manifest "$manifest"
    if [[ -f "${XDG_STATE_HOME:-$HOME/.local/state}/opus-mc/default-mail.json" ]]; then
        python3 "$SRC_DIR/packaging/default-mail.py" restore "$PREFIX"
        restored=1
    fi
    while IFS= read -r path || [[ -n "$path" ]]; do
        [[ -n "$path" ]] || continue
        if [[ -e "$path" || -L "$path" ]]; then
            as_owner "$(dirname -- "$path")" rm -f -- "$path"
            ((removed += 1))
            parent="$(dirname -- "$path")"
            while [[ "$parent" != "$PREFIX" ]]; do
                as_owner "$parent" rmdir -- "$parent" 2>/dev/null || break
                parent="$(dirname -- "$parent")"
            done
        fi
    done <"$manifest"
    if ((restored)) && [[ -d "${XDG_DATA_HOME:-$HOME/.local/share}/applications" ]]; then
        update-desktop-database "${XDG_DATA_HOME:-$HOME/.local/share}/applications"
    fi
    note "Removed $removed installed files from $PREFIX; user settings and mail data were not touched"
}

if [[ "$MODE" == uninstall ]]; then
    uninstall_project
    exit 0
fi

if [[ "$MODE" == install || "$MODE" == check || "$MODE" == build ]]; then
    check_tools
fi

prepare_build_tree
configure
[[ "$MODE" != check ]] || exit 0
build_project
[[ "$MODE" != build ]] || exit 0
install_project
