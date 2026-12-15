# webOS cross-build inventory

The [upstream build](../.github/workflows/build-test.yml) cannot select the current Linux x86-64 SDK by its literal filename. This is an acquisition mismatch, **not** evidence that the source fails to compile. Neither SDK has been extracted or run. Compare both against the same parent and five [gitlinks](DEPENDENCIES.md).

## Independent candidates

GitHub release API observations on 2026-12-14. The current row is a dated candidate, not a moving `latest` selector. Host suffixes name the **build machine**, not the TV.

| Field | Historical | Current at inventory |
| --- | --- | --- |
| Publisher | [webos-d7ed7ee](https://api.github.com/repos/openlgtv/buildroot-nc4/releases/tags/webos-d7ed7ee) | [2026.11-webos](https://api.github.com/repos/openlgtv/buildroot-nc4/releases/tags/2026.11-webos) |
| Resolved source / TV config | [79af0e655b4ae9252a93ec55a2cd786b335c4a6c](https://github.com/openlgtv/buildroot-nc4/blob/79af0e655b4ae9252a93ec55a2cd786b335c4a6c/configs/webos_tv_defconfig) | [bd3a26e446065cce2f67ba91951f20391c945839](https://github.com/openlgtv/buildroot-nc4/blob/bd3a26e446065cce2f67ba91951f20391c945839/configs/webos_tv_defconfig) |
| Linux x86-64 archive | [arm-webos-linux-gnueabi_sdk-buildroot.tar.gz](https://github.com/openlgtv/buildroot-nc4/releases/download/webos-d7ed7ee/arm-webos-linux-gnueabi_sdk-buildroot.tar.gz) | [arm-webos-linux-gnueabi_sdk-buildroot-x86_64.tar.gz](https://github.com/openlgtv/buildroot-nc4/releases/download/2026.11-webos/arm-webos-linux-gnueabi_sdk-buildroot-x86_64.tar.gz) |
| Asset ID / bytes | 126728486 / 312348567 | 838545288 / 366248009 |
| SHA-256 | GitHub digest absent. [webosbrew Nix reference](https://github.com/webosbrew/native-toolchain/blob/730dbd680cc319935655b1b04c2d80fcb62fdb22/flake.nix) `sha256-MoFmJumfs0kipJ0MY598ijA1b/+yIjctSCMCfxOC9kA=` | GitHub release digest `6037927d651a0ee7721337af5ee23f015cde5cfac298cd457db9d5f3df6c56f6` |
| GCC / binutils from config | 12.2.0 / 2.39 | 16.2.0 / 2.46.0 |
| glibc recipe revision | `ddbe4400ebed0b7fb34e989a3ac7a73a71669bf9` | `fe819f0414e6385206dc8682c20d681ee0eb5998` |

The historical SRI value decodes to `32816626e99fb34922a49d0c639f7c8a30356fffb222372d4823027f1382f640`. This is a third-party reference converted to hex, **not** a computed archive hash. The release name is not the full source commit. Preserve release metadata, asset ID, byte count and digest together.

Both configs specify little-endian ARMv7-A Cortex-A9, AAPCS Linux EABI, NEON FP16, `softfp`, glibc/NPTL, C++ and 3.10 kernel header compatibility. Expect `arm-webos-linux-gnueabi`, not Pi hard-float or the separate `arm-lgtv` SDK. Require Linux x86-64 with a compatible host loader and libraries (minimum versions unverified), POSIX symlinks, shell, Bash, Make, CMake/CPack, Git, tar/gzip, coreutils including `readlink` and `nproc`, grep, sed, file, pkg-config and a runnable host Wayland scanner. Keep SDK paths simple, writable and separate.

### Layout evidence

For each source tree inspect `Makefile` (`BR2_SDK_PREFIX`), `package/skeleton/skeleton.mk` (`usr -> .`), `package/pkg-cmake.mk` and `support/misc/relocate-sdk.sh`: [historical tree](https://github.com/openlgtv/buildroot-nc4/tree/79af0e655b4ae9252a93ec55a2cd786b335c4a6c) / [current tree](https://github.com/openlgtv/buildroot-nc4/tree/bd3a26e446065cce2f67ba91951f20391c945839). The [current publisher workflow](https://github.com/openlgtv/buildroot-nc4/blob/2026.11-webos/.github/workflows/build.yml) renames the outer file after creation. Expected layout, pending actual archive listing:

```text
arm-webos-linux-gnueabi_sdk-buildroot/
  relocate-sdk.sh
  bin/arm-webos-linux-gnueabi-{gcc,g++,ld,readelf}
  share/buildroot/{toolchainfile.cmake,sdk-location}
  usr -> .
```

The historical relocation script searches text files; the current one consumes `share/buildroot/sdk-relocs`. Confirm the actual sysroot with `-print-sysroot`. The workflow's `usr/share/buildroot/toolchainfile.cmake` can be valid through the symlink; compare with `share/buildroot/toolchainfile.cmake` before diagnosing a path failure.

## Target libraries

These are **recipe versions** from `package/<name>/<name>.mk` in the two linked trees. Source and download unit for the experiment is the corresponding SDK above, not individually downloaded component archives. Per-component byte hashes and actual SDK contents remain unverified. Buildroot build scripts are GPL family; SDK contents retain individual terms. GCC runtime exceptions, binutils GPL, glibc LGPL and component notices must be checked separately from LG runtime rights.

| Component | Historical / current | Dependency and license notes |
| --- | --- | --- |
| `sdl2` | 2.24.1 / 2.32.10 | SDK SDL with webOS patches, Zlib; distinguish from separately built SDL below |
| `wayland`, `libxkbcommon` | 1.11.0 / 1.11.0; 1.4.0 / 1.9.2 | Display, keyboard, EGL integration; MIT/X11 family, Expat, libffi, libxml2 |
| `fontconfig`, `freetype` | 2.13.1 / 2.17.1; 2.12.1 / 2.14.3 | Font discovery and rasterization; Expat, compression libraries; permissive and FTL/GPL alternatives |
| `libglib2`, `util-linux` | 2.72.3 / 2.90.1; 2.38 / 2.41.5 | GLib for SMP (LGPL), libuuid for commons (BSD-3-Clause) |
| `libcurl` | 7.87.0 / 8.23.0 | curl license; commons webOS ABI placeholder probes `libcurl.so.4` or `.5`; check TLS backend |
| [libpbnjson](https://github.com/webosose/libpbnjson) | `19c047b28d73c50330c1c97d2fa94aa8fccebcf6` / `eb518b7a0c4706c9191de069992ae49812fc4fbc` | `pbnjson_c`, Apache-2.0 project; Boost, GMP, uriparser, YAJL |
| [luna-service2](https://github.com/webosose/luna-service2) | `e9473aa78576d8a772a64859bb321bc429977810` / `5bc38aa348b35f5799f1bf9ed7c6cb513bc5f702` | Apache-2.0 project; libpbnjson, PmLogLib; enables commons webOS subtree and `commons-luna-sync` |
| [webos-userland](https://github.com/webosbrew/webos-userland/tree/8dbef14879e835359f0585948919e8fcafa9fdc4) | 0.0.10 both | API stubs/helpers. Recipe says Apache/MIT; repository metadata differs. Check exact files and vendor redistribution rights. |

Both TV configs omit Opus, Mbed TLS and protobuf-c. Expect [source fallbacks](NATIVE-INPUTS.md) unless other target inputs supply them. Check `inih` too. SS4S probes `NDL_directmedia` and `lgncopenapi` as required when webOS modules are selected. NDL webOS 5 also needs Opus. `libplayerAPIs` plus `AcbAPI` gate Starfish modules, which require GLib, SDL and pbnjson. Record skipped drivers. The commons `helpers` fallback [webos-userland main](https://github.com/webosbrew/webos-userland/tree/00a5f8721e15d5c10030b99b2f3e73e0c527bcce) is floating in CMake and occurs **after** SS4S configuration; it cannot rescue an earlier failed package probe.

IHSplay requests `webOS-2.30.x` from [SDL-webOS](https://github.com/webosbrew/SDL-webOS/tree/195cc1c52835e9189e13c90b768caeffb0ca9350), observed `195cc1c52835e9189e13c90b768caeffb0ca9350` (2.30.12 headers, Zlib). `ExternalSDL2BackportForWebOS.cmake` enables `WEBOS`, disables dummy video/audio, offscreen and KMSDRM, stages `libSDL2-2.0.so.0` under `lib/backports` and exports `__WEBOS__`. Check [Wayland probes](https://github.com/webosbrew/SDL-webOS/blob/195cc1c52835e9189e13c90b768caeffb0ca9350/cmake/sdlchecks.cmake): wayland-client >=1.10, wayland-egl, wayland-cursor, egl, xkbcommon >=0.5.0, host scanner, dynamic loading and `dlopen`. Verify headers and runtime search order; nested `pkg_check_modules(SDL2 ...)` can see SDK SDL instead. Git revisions are source IDs, not independent archive hashes.

## Linux packaging candidates

Publisher records: [ares-cli-rs v0.7.3](https://api.github.com/repos/webosbrew/ares-cli-rs/releases/tags/v0.7.3) and [dev-toolbox-cli v20261017-2d5a7b6](https://api.github.com/repos/webosbrew/dev-toolbox-cli/releases/tags/v20261017-2d5a7b6). Both projects report Apache-2.0. Listed amd64 Debian assets, GitHub SHA-256 below. Inspect `$auto` dependencies, runtime loader, bundled licenses and symbol database coverage before use.

| Host package | Purpose | SHA-256 |
| --- | --- | --- |
| [ares-package 0.7.3-1](https://github.com/webosbrew/ares-cli-rs/releases/download/v0.7.3/ares-package_0.7.3-1_amd64.deb) | CPack external IPK packer | `42dfc3822d15e73285d3dc537042f34c5ac8474dbea5958e83a0aa9aa91ab1b2` |
| [gen-manifest 0.10.0-1](https://github.com/webosbrew/dev-toolbox-cli/releases/download/v20261017-2d5a7b6/webosbrew-toolbox-gen-manifest_0.10.0-1_amd64.deb) | `webosbrew-gen-manifest`, optional in CPack, needed for release evidence | `db336d8971e96d94d05f9ae78c4e6eb22c1dbd6cdfa26e73e348d0678954bb0f` |
| [ipk-verify 0.10.0-1](https://github.com/webosbrew/dev-toolbox-cli/releases/download/v20261017-2d5a7b6/webosbrew-toolbox-ipk-verify_0.10.0-1_amd64.deb) | `webosbrew-ipk-verify`, [depends on firmware symbols](https://github.com/webosbrew/dev-toolbox-cli/blob/v20261017-2d5a7b6/packages/ipk-verify/Cargo.toml) | `eb0faf0f4bf616b14ffb6bdec811a474bb551eff345251aa594066883a8987cf` |
| [fw-symbols 0.10.0-1](https://github.com/webosbrew/dev-toolbox-cli/releases/download/v20261017-2d5a7b6/webosbrew-toolbox-fw-symbols_0.10.0-1_amd64.deb) | Firmware comparison data, check separate data rights | `25fee8952f02ea570009cfb3aeaa101759036f24245fc6069d9d454e81a605b9` |
| [elf-verify 0.10.0-1](https://github.com/webosbrew/dev-toolbox-cli/releases/download/v20261017-2d5a7b6/webosbrew-toolbox-elf-verify_0.10.0-1_amd64.deb) | Optional standalone ELF diagnosis, matched by build wildcard | `91b1415cc791a22b5871e6717cd83ec82d41e54b42442a47f55e5ea9e53badaf` |

## Workflow and helper assumptions

- [Build Test](../.github/workflows/build-test.yml): branch pushes, recursive checkout and full history for webOS, `ubuntu-latest`, Release, moving latest downloads, wildcard `.deb` selection, IPK renamed with short SHA, upload before compatibility check. `ares-package_*.deb` may select multiple host architectures. Record exact matches.
- [Release](../.github/workflows/release.yml): release creation, Debug, default checkout depth, manifest-only toolbox selector, artifact publication with write authority. Shallow tags can change `git describe` and the `0.0.0` fallback. Never exercise this workflow for a baseline.
- Both expect the historical unsuffixed SDK filename in `/tmp`. [easy_build.sh](../tools/webos/easy_build.sh) needs repository root, `which`, Bash, CMake, `nproc` and CPack. Set `CI=true` to avoid submodule update and `TOOLCHAIN_FILE` to bypass the unrelated `/opt/webos-sdk-x86_64/1.0.g` OpenEmbedded fallback. It passes `TARGET_WEBOS=ON` and `BUILD_TESTS=OFF`; the latter does not disable all registered tests. `CMAKE_BINARY_DIR` defaults to `build`.
- [PackageWebOS.cmake](../cmake/PackageWebOS.cmake) requires an `arm-webos-linux-gnueabi-` compiler basename. [AresPackage.cmake](../cmake/AresPackage.cmake) does not enforce subprocess exit codes and embeds a mutable upstream icon URL. Check fresh IPK and manifest contents independently. No install or launch commands are required.

### CI source identities

Observed GitHub tag resolutions, not workflow changes. These actions run on the CI host, not ARM. Git commits are the source verification unit; bundled runtimes, hosted runner image and nested downloads remain separate inputs. MIT project licenses per GitHub repository metadata.

| Selector | Candidate revision and role |
| --- | --- |
| `actions/checkout@v4` | [11d5960a326750d5838078e36cf38b85af677262](https://github.com/actions/checkout/tree/11d5960a326750d5838078e36cf38b85af677262) source and submodules |
| `robinraju/release-downloader@v1.9` | [368754b9c6f47c345fcfbf42bcb577c2f0f5f395](https://github.com/robinraju/release-downloader/tree/368754b9c6f47c345fcfbf42bcb577c2f0f5f395) release selection |
| `actions/upload-artifact@v4` | [ea165f8d65b6e75b540449e92b4886f43607fa02](https://github.com/actions/upload-artifact/tree/ea165f8d65b6e75b540449e92b4886f43607fa02) snapshots |
| `ncipollo/release-action@v1.14.0` | [2c591bcc8ecdcd2db72b97d6147f871fcd833ba5](https://github.com/ncipollo/release-action/tree/2c591bcc8ecdcd2db72b97d6147f871fcd833ba5) release only |

The inherited Pi job is historical only and excluded from acquisition and CI requirements under [ADR-004](adr/004-steam-and-webos.md).
