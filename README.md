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


## Install

Sideload the unsigned IPA from [Releases](https://github.com/Lazurass/AppleDroid-iOS/releases) with SideStore, AltStore or TrollStore. iOS 15.5 or later.

Games need JIT (built-in StikJIT, StikDebug, TrollStore or a jailbreak), or use Play without JIT after importing the certificate that installed AppleDroid.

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
