#!/bin/bash
# Build libappledroid_rppairing.a (on-device remote pairing for Built-in StikJIT,
# src/app/AppleDroid/JITPairing.swift) for iOS arm64 into build/ios-arm64/lib, where
# the app target already searches for libraries. The C interface is
# src/app/AppleDroid/AppleDroidRPPairing.h. See docs/06-built-in-jit.md.
#
# Dependencies come from crates.io at the versions in Cargo.lock (idevice is
# MIT, jkcoxson/idevice). Their licence notices are regenerated into
# src/app/AppleDroid/Resources/legal/LICENSES-rppairing-crates.txt, which the app
# bundles. Needs rustup with the aarch64-apple-ios target
# (`rustup target add aarch64-apple-ios`) and python3.
set -euo pipefail

APPLEDROID_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CRATE="$APPLEDROID_ROOT/src/rppairing-ios"
OUT="$APPLEDROID_ROOT/build/ios-arm64/lib"
TARGET=aarch64-apple-ios
# Match the app's deployment target, or the linker warns on every object.
export IPHONEOS_DEPLOYMENT_TARGET=15.5

cd "$CRATE"
cargo build --release --locked --target "$TARGET"
mkdir -p "$OUT"
cp "target/$TARGET/release/libappledroid_rppairing.a" "$OUT/libappledroid_rppairing.a"
echo "-> build/ios-arm64/lib/libappledroid_rppairing.a"
python3 "$CRATE/notices.py" "$APPLEDROID_ROOT/src/app/AppleDroid/Resources/legal/LICENSES-rppairing-crates.txt"
