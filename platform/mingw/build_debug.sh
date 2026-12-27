#!/bin/bash
set -e

echo TAG_VERSION=$TAG_VERSION
echo BUILD_SHA=$BUILD_SHA

dir=$(realpath .)

# Configure and build core library, CLI, and dummy test backend (Debug)
build_dir=$dir/addons/audio-plugin-host/bin/windows/debug

mkdir -p "$build_dir"
cd "$build_dir"

cmake -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_VERBOSE_MAKEFILE=1 \
    -DCMAKE_SYSTEM_NAME=Windows \
    -DCMAKE_C_COMPILER=/usr/bin/x86_64-w64-mingw32-gcc \
    -DCMAKE_CXX_COMPILER=/usr/bin/x86_64-w64-mingw32-g++ \
    -DCMAKE_SYSROOT=/usr/x86_64-w64-mingw32 \
    -DAUDIO_PLUGIN_HOST_BUILD_TESTS=ON \
    "$dir"

cmake --build . --parallel "$(nproc)"

# Build godot-audio-plugin-host (GDExtension)
cd "$dir"
scons -j$(nproc) platform=windows target=template_debug dev_build=yes debug_symbols=yes api_version=4.8
