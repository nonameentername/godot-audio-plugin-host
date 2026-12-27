#!/bin/bash
set -e

echo TAG_VERSION=$TAG_VERSION
echo BUILD_SHA=$BUILD_SHA

$(eval /osxcross/tools/osxcross_conf.sh)
export MACOSX_DEPLOYMENT_TARGET=11.0

dir=$(realpath .)

# Configure and build core library and CLI for both x86_64 and arm64 (Release)
for ARCH in x86_64 arm64; do
    build_dir=$dir/build/osxcross-$ARCH/release
    mkdir -p "$build_dir"
    cd "$build_dir"

    cmake \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_VERBOSE_MAKEFILE=1 \
        -DCMAKE_SYSTEM_NAME=Darwin \
        -DCMAKE_C_COMPILER=${ARCH}-apple-${OSXCROSS_TARGET}-clang \
        -DCMAKE_CXX_COMPILER=${ARCH}-apple-${OSXCROSS_TARGET}-clang++ \
        -DCMAKE_OSX_SYSROOT=${OSXCROSS_SDK} \
        -DCMAKE_OSX_ARCHITECTURES=${ARCH} \
        -DCMAKE_CXX_FLAGS="-stdlib=libc++" \
        -DAUDIO_PLUGIN_HOST_BUILD_TESTS=OFF \
        "$dir"

    cmake --build . --parallel "$(nproc)"
done

out_dir=$dir/addons/audio-plugin-host/bin/macos/release
mkdir -p "$out_dir/bin" "$out_dir/lib"

lipo -create \
    "$dir/build/osxcross-x86_64/release/bin/audio-plugin-host" \
    "$dir/build/osxcross-arm64/release/bin/audio-plugin-host" \
    -output "$out_dir/bin/audio-plugin-host"
chmod +x "$out_dir/bin/audio-plugin-host"

lipo -create \
    "$dir/build/osxcross-x86_64/release/lib/libaudiopluginhost.dylib" \
    "$dir/build/osxcross-arm64/release/lib/libaudiopluginhost.dylib" \
    -output "$out_dir/lib/libaudiopluginhost.dylib"
chmod +x "$out_dir/lib/libaudiopluginhost.dylib"

if command -v zsign >/dev/null 2>&1; then
    zsign -a "$out_dir/bin/audio-plugin-host"
    zsign -a "$out_dir/lib/libaudiopluginhost.dylib"
fi

# Build godot-audio-plugin-host (GDExtension universal)
export OSXCROSS_ROOT=$OSXCROSS_BASE_DIR

cd "$dir"
scons -j$(nproc) platform=macos target=template_release osxcross_sdk=$OSXCROSS_TARGET api_version=4.8
