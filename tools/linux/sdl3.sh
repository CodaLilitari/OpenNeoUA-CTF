#!/usr/bin/env bash
# Build SDL3, SDL3_image and SDL3_ttf from their releases into PREFIX, for Linux
# distributions that do not have them, Ubuntu 24.04 and older for example.
# Usage: bash tools/linux/sdl3.sh PREFIX WORK_DIRECTORY
# Then:  SDL3_PREFIX=PREFIX bash tools/linux/build.sh ...
set -euo pipefail
prefix=$(realpath -m -- "${1:?Usage: bash tools/linux/sdl3.sh PREFIX WORK_DIRECTORY}")
work=$(realpath -m -- "${2:?Usage: bash tools/linux/sdl3.sh PREFIX WORK_DIRECTORY}")
mkdir -p -- "$work"
export PKG_CONFIG_PATH="$prefix/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}" CMAKE_PREFIX_PATH="$prefix"

build() {   # repository, release, cmake options
    local name=$1 release=$2; shift 2
    [ -d "$work/$name" ] || git clone --quiet --depth 1 --branch "$release" "https://github.com/libsdl-org/$name.git" "$work/$name"
    cmake -S "$work/$name" -B "$work/build-$name" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$prefix" -DCMAKE_INSTALL_LIBDIR=lib "$@"
    cmake --build "$work/build-$name" --parallel "${JOBS:-2}" --target install
}

build SDL release-3.4.22 -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_STATIC=OFF
build SDL_image release-3.4.10 -DSDLIMAGE_VENDORED=OFF -DSDLIMAGE_SAMPLES=OFF \
    -DSDLIMAGE_AVIF=OFF -DSDLIMAGE_JXL=OFF -DSDLIMAGE_TIF=OFF -DSDLIMAGE_WEBP=OFF
build SDL_ttf release-3.2.2 -DSDLTTF_VENDORED=OFF -DSDLTTF_SAMPLES=OFF -DSDLTTF_PLUTOSVG=OFF
echo "SDL3 is in $prefix"
