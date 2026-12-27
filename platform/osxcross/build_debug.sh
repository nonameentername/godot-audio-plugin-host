#!/bin/bash
set -e

echo TAG_VERSION=$TAG_VERSION
echo BUILD_SHA=$BUILD_SHA

$(eval /osxcross/tools/osxcross_conf.sh)
export MACOSX_DEPLOYMENT_TARGET=11.0

dir=$(realpath .)

# Configure and build core library, CLI, and dummy test backend for both x86_64 and arm64 (Debug)
for ARCH in x86_64 arm64; do
    build_dir=$dir/build/osxcross-$ARCH/debug
    mkdir -p "$build_dir"
    cd "$build_dir"

    cmake \
        -DCMAKE_BUILD_TYPE=Debug \
        -DCMAKE_VERBOSE_MAKEFILE=1 \
        -DCMAKE_SYSTEM_NAME=Darwin \
        -DCMAKE_C_COMPILER=${ARCH}-apple-${OSXCROSS_TARGET}-clang \
        -DCMAKE_CXX_COMPILER=${ARCH}-apple-${OSXCROSS_TARGET}-clang++ \
        -DCMAKE_OSX_SYSROOT=${OSXCROSS_SDK} \
        -DCMAKE_OSX_ARCHITECTURES=${ARCH} \
        -DCMAKE_CXX_FLAGS="-stdlib=libc++" \
        -DAUDIO_PLUGIN_HOST_BUILD_TESTS=ON \
        "$dir"

    cmake --build . --parallel "$(nproc)"
done

out_dir=$dir/addons/audio-plugin-host/bin/macos/debug
mkdir -p "$out_dir/bin" "$out_dir/lib" "$out_dir/backends"

lipo -create \
    "$dir/build/osxcross-x86_64/debug/bin/audio-plugin-host" \
    "$dir/build/osxcross-arm64/debug/bin/audio-plugin-host" \
    -output "$out_dir/bin/audio-plugin-host"
chmod +x "$out_dir/bin/audio-plugin-host"

lipo -create \
    "$dir/build/osxcross-x86_64/debug/lib/libaudiopluginhost.dylib" \
    "$dir/build/osxcross-arm64/debug/lib/libaudiopluginhost.dylib" \
    -output "$out_dir/lib/libaudiopluginhost.dylib"
chmod +x "$out_dir/lib/libaudiopluginhost.dylib"

lipo -create \
    "$dir/build/osxcross-x86_64/debug/backends/libaudio_plugin_host_dummy.dylib" \
    "$dir/build/osxcross-arm64/debug/backends/libaudio_plugin_host_dummy.dylib" \
    -output "$out_dir/backends/libaudio_plugin_host_dummy.dylib"
chmod +x "$out_dir/backends/libaudio_plugin_host_dummy.dylib"

if command -v zsign >/dev/null 2>&1; then
    zsign -a "$out_dir/bin/audio-plugin-host"
    zsign -a "$out_dir/lib/libaudiopluginhost.dylib"
    zsign -a "$out_dir/backends/libaudio_plugin_host_dummy.dylib"
fi

# Build godot-audio-plugin-host (GDExtension universal)
export OSXCROSS_ROOT=$OSXCROSS_BASE_DIR

cd "$dir"
scons -j$(nproc) platform=macos target=template_debug dev_build=yes debug_symbols=yes osxcross_sdk=$OSXCROSS_TARGET api_version=4.8

x86_64-apple-${OSXCROSS_TARGET}-dsymutil addons/audio-plugin-host/bin/macos/macos.framework/libaudiopluginhostgodot.macos.template_debug
chmod -R a+rX addons/audio-plugin-host/bin/macos/macos.framework/libaudiopluginhostgodot.macos.template_debug.dSYM
