#!/bin/bash
set -e

echo TAG_VERSION=$TAG_VERSION
echo BUILD_SHA=$BUILD_SHA

dir=$(realpath .)

# Configure and build core library, CLI, and dummy test backend (Debug)
build_dir=$dir/addons/audio-plugin-host/bin/linux/debug

mkdir -p "$build_dir"
cd "$build_dir"

cmake -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_VERBOSE_MAKEFILE=1 \
    -DAUDIO_PLUGIN_HOST_BUILD_TESTS=ON \
    "$dir"

make -j$(nproc)

# Build godot-audio-plugin-host (GDExtension)
cd "$dir"
scons -j$(nproc) platform=linux target=template_debug dev_build=yes debug_symbols=yes api_version=4.8
