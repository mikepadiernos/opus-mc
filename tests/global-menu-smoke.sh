#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Opus MC contributors
# SPDX-License-Identifier: BSD-3-Clause
set -euo pipefail

if [[ "${1:-}" != --isolated-display ]]; then
    [[ $# == 2 && -x "$1" && -x "$2" ]] || {
        printf 'Usage: bash tests/global-menu-smoke.sh /absolute/path/to/globalmenutest /absolute/path/to/opus-mc\n' >&2
        exit 2
    }
    exec bash "$(dirname -- "${BASH_SOURCE[0]}")/runtime-isolation.sh" /usr/bin/bash \
        "$(realpath -- "${BASH_SOURCE[0]}")" --isolated-display "$(realpath -- "$1")" "$(realpath -- "$2")"
fi

[[ "${OPUS_MC_ISOLATED_RUNTIME_TEST:-}" == 1 ]] || exit 1
command -v kwin_wayland >/dev/null
command -v Xwayland >/dev/null
directory="$(mktemp -d "$XDG_RUNTIME_DIR/menu-test.XXXXXXXX")"
trap 'rm -rf -- "$directory"' EXIT
printf '#!/usr/bin/env bash\nexport QT_QPA_PLATFORM=offscreen\nexec %q %q\n' "$2" "$3" >"$directory/session"
chmod 700 "$directory/session"
export QT_PLUGIN_PATH=/usr/lib/qt6/plugins
export KWIN_COMPOSE=Q
export QT_QUICK_BACKEND=software
export XWAYLAND_NO_GLAMOR=1
export LIBGL_ALWAYS_SOFTWARE=1
kwin_wayland --virtual --xwayland --width 1024 --height 768 \
    --no-lockscreen --no-global-shortcuts --no-kactivities --exit-with-session "$directory/session"
