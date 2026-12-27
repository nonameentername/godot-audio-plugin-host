#!/bin/bash
set -e

dir="$(git rev-parse --show-toplevel)"
OUT="${1:-$dir/sdk_godot-plugin-host.zip}"
OUT="$(realpath -m "$OUT")"

tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT

mkdir -p "$tmp_dir/include" \
    "$tmp_dir/bin/linux" "$tmp_dir/bin/windows" "$tmp_dir/bin/macos" \
    "$tmp_dir/lib/linux" "$tmp_dir/lib/windows" "$tmp_dir/lib/macos"

cp -a "$dir/include/plugin_host.h" "$tmp_dir/include/"
cp -a "$dir/include/plugin_host_backend.h" "$tmp_dir/include/"

copy_if_exists() {
    local src="$1"
    local dst="$2"
    local make_exec="${3:-0}"
    if [[ -f "$src" ]]; then
        cp -a "$src" "$dst"
        if [[ "$make_exec" == "1" ]]; then
            chmod +x "$dst"
        fi
    else
        echo "Warning: missing SDK artifact $src" >&2
    fi
}

# Linux (Release)
copy_if_exists "$dir/addons/plugin-host/bin/linux/release/bin/plugin-host" "$tmp_dir/bin/linux/plugin-host" 1
copy_if_exists "$dir/addons/plugin-host/bin/linux/release/lib/libpluginhost.so" "$tmp_dir/lib/linux/libpluginhost.so" 1

# Windows (Release)
copy_if_exists "$dir/addons/plugin-host/bin/windows/release/bin/plugin-host.exe" "$tmp_dir/bin/windows/plugin-host.exe" 0
copy_if_exists "$dir/addons/plugin-host/bin/windows/release/bin/pluginhost.dll" "$tmp_dir/lib/windows/pluginhost.dll" 0

# macOS universal (Release)
copy_if_exists "$dir/addons/plugin-host/bin/macos/release/bin/plugin-host" "$tmp_dir/bin/macos/plugin-host" 1
copy_if_exists "$dir/addons/plugin-host/bin/macos/release/lib/libpluginhost.dylib" "$tmp_dir/lib/macos/libpluginhost.dylib" 1

# Remove empty platform dirs if running locally with a subset of platforms
find "$tmp_dir/bin" "$tmp_dir/lib" -type d -empty -delete

rm -f "$OUT"
(cd "$tmp_dir" && zip -ry "$OUT" .)
echo "Created $OUT"
