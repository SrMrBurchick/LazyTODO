#!/usr/bin/env bash
set -euo pipefail
root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
prefix="${1:-${HOME:?HOME must be set}/.local}"
if (( $# )); then shift; fi
case "$prefix" in /*) ;; *) prefix="$PWD/$prefix" ;; esac
build="${LAZYTODO_BUILD_DIR:-$root/build/install-release}"
cmake -S "$root" -B "$build" -DCMAKE_BUILD_TYPE=Release "$@"
cmake --build "$build" --config Release --target LazyTODO --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-2}"
cmake --install "$build" --config Release --prefix "$prefix" --component Runtime
bin="$prefix/bin"
printf 'Installed: %s/lazytodo\n' "$bin"
case ":${PATH:-}:" in
    *":$bin:"*) ;;
    *) printf 'Add this directory to PATH (in your shell configuration):\n  export PATH="%s:$PATH"\n' "$bin" ;;
esac
xdg_dir() {
    local value="${!1:-}"
    if [[ "$value" == /* ]]; then printf '%s/lazytodo' "$value"; else printf '%s/%s/lazytodo' "$HOME" "$2"; fi
}
printf 'Configuration: %s/config.json\n' "$(xdg_dir XDG_CONFIG_HOME .config)"
printf 'Databases: %s/databases/\n' "$(xdg_dir XDG_DATA_HOME .local/share)"
printf 'Launch: lazytodo\n'
