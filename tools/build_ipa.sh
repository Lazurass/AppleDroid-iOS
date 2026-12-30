#!/bin/sh
# AppleDroid unsigned IPA build. All build logic lives here so the GitHub
# workflow file never needs editing again. Invoked as: sh tools/build_ipa.sh
#
# AppleDroid is a fork of Husk (Leviidev/Husk, GPL-2.0-or-later). The heavy
# lifting is upstream scripts/ci_build.sh: it fetches QEMU, ANGLE, MoltenVK
# and friends, cross-compiles them for iOS arm64, then packages the IPA.
# The PS4 layer is not built (external trees, Android-only fork) and the
# Kernarium Android 17 runtime stays off (opt-in upstream, ~170 MB).
# (run #5 never got a runner - retrigger)
set -eu
cd "$(dirname "$0")/.."
ROOT="$(pwd)"
OUT="$ROOT/build/AppleDroid-unsigned.ipa"
mkdir -p build

# One-time: delete dead pre-rename husk duplicates on main (the cleanup
# script removes itself + its list, so this is a no-op afterwards).
if [ "${GITHUB_REF:-}" = "refs/heads/main" ] && [ -f tools/cleanup_husk.sh ]; then
    sh tools/cleanup_husk.sh
fi

# Snapshot pushes strip executable bits; upstream ci_build.sh calls
# ./scripts/*.sh directly, so restore them first.
chmod +x scripts/*.sh

# Binary files (app icons, StikJIT, libFilePickerFix) travel as .b64 text
# because the connector snapshot push cannot carry binary contents.
python3 tools/decode_binaries.py

echo "== Host tools =="
# meson/ninja/pkg-config/qemu-img: Homebrew bottles on the arm64 runner.
# (On Intel there are no bottles and qemu would build from source for ages,
# which is why this app does not use the macos-26-intel sibling runner.)
for pair in "meson meson" "ninja ninja" "pkg-config pkg-config" "qemu-img qemu"; do
    set -- $pair
    if command -v "$1" >/dev/null 2>&1; then
        echo "ok $1"
    else
        echo "installing $2"
        brew install "$2"
    fi
done

# virglrenderer/QEMU meson builds need PyYAML (and Mako) in the python3
# meson finds on PATH; the runner's Homebrew python3 does not ship them
# (run #3 died: "python3 is missing modules: yaml").
if python3 -c "import yaml, mako" 2>/dev/null; then
    echo "ok python yaml+mako"
else
    echo "installing python yaml+mako"
    python3 -m pip install --break-system-packages --quiet pyyaml mako
    python3 -c "import yaml, mako"
fi

# XcodeGen from the pinned prebuilt release zip, never brew-built.
# Keep bin and share together: copying only the binary breaks presets.
if command -v xcodegen >/dev/null 2>&1; then
    echo "ok xcodegen"
else
    echo "installing xcodegen 2.49.1 (prebuilt)"
    curl -fL --retry 3 -o /tmp/xcodegen.zip \
        "https://github.com/yonaskolb/XcodeGen/releases/download/2.49.1/xcodegen.zip"
    rm -rf /tmp/xcodegen-dist
    mkdir -p /tmp/xcodegen-dist
    unzip -q /tmp/xcodegen.zip -d /tmp/xcodegen-dist
    XCODEGEN_BIN="$(find /tmp/xcodegen-dist -type f -name xcodegen -path '*/bin/*' | head -1)"
    test -n "$XCODEGEN_BIN"
    PATH="$(dirname "$XCODEGEN_BIN"):$PATH"
    export PATH
    xcodegen --version
fi

# Rust for the on-device pairing crate (scripts/build_rppairing_ios.sh).
export PATH="$HOME/.cargo/bin:$PATH"
if ! command -v rustup >/dev/null 2>&1; then
    echo "installing rustup"
    curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y --profile minimal
fi
rustup target add aarch64-apple-ios
cargo --version

echo "== Build (upstream ci_build, no PS4, no Kernarium) =="
echo "NOTE: PS4 layer not included. Kernarium Android 17 not included."
echo "NOTE: java-runtime/android-system are not built in CI (need a LineageOS image); Java-only apps may not start."
rm -f /tmp/appledroid-build-status
{ APPLEDROID_KERNARIUM=0 bash scripts/ci_build.sh "$OUT"; echo $? > /tmp/appledroid-build-status; } 2>&1 | tee /tmp/appledroid-build.log | tail -80
STATUS="$(cat /tmp/appledroid-build-status 2>/dev/null || echo 1)"
if [ "$STATUS" != "0" ]; then
    # Annotations are the only failure detail readable without sign-in, and
    # GitHub caps them at ~10 per step, so emit ONE multiline annotation
    # (newlines as %0A) with the end of the main log AND the newest stage
    # log (build/logs/*.log is where stage failures actually explain
    # themselves). Configure-probe errors are noise; the tail is truth.
    NEWEST_LOG="$(ls -t build/logs/*.log 2>/dev/null | head -1)"
    {
        echo "AppleDroid build failed status $STATUS"
        echo "Last stage: $(grep -E '^#####' /tmp/appledroid-build.log | tail -1)"
        echo "--- main log tail ---"
        tail -25 /tmp/appledroid-build.log
        if [ -n "$NEWEST_LOG" ]; then
            echo "--- $NEWEST_LOG tail ---"
            tail -45 "$NEWEST_LOG"
        fi
    } > /tmp/appledroid-diag.txt
    DIAG="$(head -c 11000 /tmp/appledroid-diag.txt | python3 -c 'import sys,re; t=re.sub(r"\x1b\[[0-9;]*m","",sys.stdin.read()); print(t.replace("%","%25").replace("\r","").replace("\n","%0A"))')"
    echo "::error::$DIAG"
    exit "$STATUS"
fi
test -f "$OUT"
ls -lh "$OUT"
unzip -l "$OUT" | grep -E "Payload/[^/]+\.app/Info.plist|libqemu|libANGLE" | head -10 || true

echo "== Publish release =="
if [ "${GITHUB_ACTIONS:-}" = "true" ] && [ -n "${GH_TOKEN:-}" ]; then
    TAG="beta-${GITHUB_RUN_NUMBER:-0}"
    NOTES=/tmp/appledroid-notes.md
    printf '%s\n' \
        "AppleDroid v0.4 ($TAG) — Android apps and games on iPhone." \
        "" \
        "What is new in v0.4: fixed APKs added from the Import tab not showing up in the library, visible success/error messages for every import (no more silent failures), .zip bundles accepted, library refreshes and adopts APKs dropped in the AppleDroid folder whenever it opens. Includes v0.3: deep performance pass (Metal presenter lock/serialization, persistent per-game ANGLE shader cache, FPS cap fixes incl. true Unlimited, thermal-aware pacing and resolution ceiling, bounded icon cache, no per-frame color-space allocation), full husk to AppleDroid rename across files, symbols, targets, URL scheme and settings keys. Includes v0.2: FPS overlay, FPS cap, battery saver, storage cleaner, screenshot button, engine/architecture info." \
        "Note: settings keys and the URL scheme were renamed (appledroid://), so per-game settings from v0.2 reset once. Dead pre-rename husk duplicate files removed from the repo." \
        "" \
        "Fork of Husk by Leviidev (GPL-2.0-or-later), based on Husk 3.5.1." \
        "Unsigned IPA: sideload with SideStore, AltStore or TrollStore." \
        "" \
        "Not included in this build: PS4 layer, Kernarium Android 17 runtime, bundled Java runtime (Java-only apps may not start)." \
        > "$NOTES"
    if [ "${GITHUB_REF:-}" = "refs/heads/main" ]; then
        gh release create "$TAG" "$OUT" \
            --repo "${GITHUB_REPOSITORY}" \
            --title "AppleDroid v0.4 ($TAG)" \
            --notes-file "$NOTES" \
            --latest
    else
        gh release create "$TAG" "$OUT" \
            --repo "${GITHUB_REPOSITORY}" \
            --title "AppleDroid v0.4 ($TAG)" \
            --notes-file "$NOTES" \
            --prerelease
    fi
    echo "published $TAG"
else
    echo "not in GitHub Actions; skipping release publish"
fi

# retrigger: run 27 never got a runner
# retrigger 2: run 28 never got a runner
