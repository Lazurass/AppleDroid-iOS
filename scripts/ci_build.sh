#!/bin/bash
# AppleDroid: build everything from a clean checkout to the IPA, in order.
#
# Runs on macOS with Xcode. Usage: ./scripts/ci_build.sh [output.ipa]
set -euo pipefail

APPLEDROID_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${1:-$APPLEDROID_ROOT/build/AppleDroid.ipa}"
cd "$APPLEDROID_ROOT"

step() { printf '\n\033[1;34m##### %s\033[0m\n' "$*"; }

step "fetch sources"
./scripts/fetch_sources.sh

step "dependencies: libffi glib pixman libucontext libslirp"
./scripts/build_ios.sh libffi glib pixman libucontext libslirp

if [ ! -f build/ios-arm64/sysroot/lib/libANGLE-shared.dylib ]; then
    step "ANGLE (EGL/GLES over Metal)"
    ./scripts/build_angle_ios.sh
fi

if [ ! -f build/ios-arm64/sysroot/lib/libvirglrenderer.a ]; then
    step "libepoxy + virglrenderer"
    # build_ios.sh's cross environment, which the GPU script assumes is set.
    PKG_CONFIG_LIBDIR="$APPLEDROID_ROOT/build/ios-arm64/sysroot/lib/pkgconfig:$APPLEDROID_ROOT/build/ios-arm64/sysroot/share/pkgconfig" \
        ./scripts/build_gpu_ios.sh
fi

step "QEMU"
./scripts/build_ios.sh qemu

step "integrate AppleDroid sources into QEMU, then rebuild it"
./scripts/integrate_appledroid.sh
./scripts/build_ios.sh qemurebuild

step "guest kernel + firmware"
./scripts/fetch_phase0_guest.sh

if [ ! -d build/ios-arm64/lib/MoltenVK.xcframework ]; then
    step "MoltenVK (Vulkan over Metal, for Unreal Engine games)"
    ./scripts/build_moltenvk_ios.sh
fi

step "on-device pairing (Rust)"
./scripts/build_rppairing_ios.sh

# Android 17's runtime adds about 170 MB to the IPA, so it is asked for. iOS loads only code signed with the app, so unlike
# the Android 17 system, which AppleDroid downloads, it cannot be fetched later.
if [ "${APPLEDROID_KERNARIUM:-0}" = 1 ]; then
    step "Kernarium runtime (Android 17)"
    ./scripts/fetch_kernarium_frameworks.sh
else
    rm -rf src/app/Frameworks/Kernarium
fi

step "app + IPA"
mkdir -p "$(dirname "$OUT")"
./scripts/package_ipa.sh "$OUT"
./scripts/package_ipa.sh --trollstore "${OUT%.ipa}.tipa"
