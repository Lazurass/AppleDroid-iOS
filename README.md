<p align="center">
  <img src="assets/logo.png" width="140" height="140" alt="AppleDroid">
</p>

<h1 align="center">AppleDroid</h1>

<p align="center">Android apps and games on your iPhone. Just runs the app.</p>

<p align="center">
  <a href="https://github.com/Lazurass/AppleDroid-iOS/releases"><img src="https://img.shields.io/github/downloads/Lazurass/AppleDroid-iOS/total?style=flat-square&color=3DDC84&labelColor=111111" alt="Downloads"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--2.0--or--later-3DDC84?style=flat-square&labelColor=111111" alt="GPL-2.0-or-later"></a>
  <img src="https://img.shields.io/badge/iOS-15.5%2B-3DDC84?style=flat-square&labelColor=111111" alt="iOS 15.5+">
</p>

Add an APK, tap it, and it opens full-screen. No full Android boot for games: the app's own 64-bit Android code runs on the iPhone, and AppleDroid stands in for Android around it (C library, Java, GL, Vulkan, audio, input). A full Android system under QEMU is there for apps the translation layer cannot run yet.

Based on [Husk](https://github.com/Leviidev/Husk) by Leviidev (GPL-2.0-or-later, see [LICENSE](LICENSE)).

## Install

Sideload the unsigned IPA from [Releases](https://github.com/Lazurass/AppleDroid-iOS/releases) with SideStore, AltStore or TrollStore. iOS 15.5 or later.

Games need JIT (built-in StikJIT, StikDebug, TrollStore or a jailbreak), or use Play without JIT after importing the certificate that installed AppleDroid.

## Honest limits of this fork's builds

- **No PS4 layer.** Upstream Husk can play PS4 games; that piece needs external source trees this fork does not vendor, so it is not included. The app says so plainly if you try.
- **No Kernarium / Android 17 runtime** in CI builds (it adds ~170 MB and is opt-in upstream).
- **Java runtime not bundled in CI builds yet.** Upstream builds it from a LineageOS system image that is not in git, so Java-only apps may not start until that is wired up. Native games (Unity, Unreal, Godot, cocos2d-x, SDL…) are the main path.
- 32-bit-only apps, anti-tamper apps and apps needing Google Play services may not run. Same as upstream.

## Building

GitHub Actions builds the unsigned IPA: see `.github/workflows/build-ipa.yml`, which runs `sh tools/build_ipa.sh`. That installs the host tools, then runs upstream's `scripts/ci_build.sh` (fetches QEMU/ANGLE/MoltenVK sources, cross-compiles them for iOS arm64, packages the IPA) and publishes a prerelease.

On a Mac with Xcode plus `meson`, `ninja`, `pkg-config`, `python3`, `xcodegen`, `qemu-img` and a Rust toolchain with `aarch64-apple-ios`:

```sh
sh tools/build_ipa.sh
```

## More by Lazurass

- [Gimme](https://github.com/Lazurass/Gimme-iOS) — background downloader for iPhone
- [AppleX360](https://github.com/Lazurass/AppleX360) — Xbox 360 recomp builder for iPhone
- [HaveIt](https://github.com/Lazurass/HaveIt-iOS) — extract every extractable file type on iPhone

## Licence

GPL-2.0-or-later (see [LICENSE](LICENSE)).
