# Native inputs at `3b38260` — M001.2

**Metadata audit, 2026-12-14.** A listed archive has a publisher record. A recipe is evidence of intended inputs. Neither proves retrievability, contents, compatibility or a successful build. No compiler, SDK or package archive was acquired or executed. Only repository metadata indexes were independently hashed. A missing digest, license or dependency is unresolved, never an implicit exemption.

| Evidence | Scope |
| --- | --- |
| [Windows packages](UCRT64-PACKAGES.md) | UCRT64 x86-64 archive names, versions, publisher hashes, upstream and license labels, required edges, DLLs and discovery files |
| [Linux packages](DEBIAN-PACKAGES.md) | Debian 12.15 amd64 native host and development libraries |
| [Archived Pi research](PI-PACKAGES.md) | Non-normative; excluded from all active work |
| [webOS comparison](WEBOS-INPUTS.md) | Two Linux-hosted ARM SDKs, SDL backport, IPK tooling and workflow inputs |
| [Experiment protocol](BASELINE-EXPERIMENTS.md) | Proposed lock structure, prerequisites, commands and evidence |

### Verification ledger

The tables contain 43 Windows, 306 native Linux, 144 Pi cross-host and 257 Pi target package records. Counts overlap across profiles. The APT package names, versions, archive paths and SHA-256 fields were compared to all three compressed indexes. Following the documented providers resolves all names in the selected mandatory edge lists. This checks references, not version constraints or binary compatibility. The indexes and matching Release files came from the same repositories; signature verification is a separate trust step.

GitHub API metadata supplied the release names and available digests. A repeat automated comparison matched nine asset names before rate limiting prevented a second API pass over the five packaging assets. Those five entries use the initial publisher response. Revalidate them before acquisition. Retain exact metadata and signatures in the next evidence pass; do not resolve against a newer release silently.

## What the baseline consumes

Read the [root build](../CMakeLists.txt) together with the [five pinned trees](DEPENDENCIES.md). Their Git URLs are in [`.gitmodules`](../.gitmodules); fetch by recorded commit, not branch. Git object IDs identify source, not archive SHA-256 values. All five local revisions matched. Remote reconstruction is pending.

| Consumer | Inputs and purpose | License guidance |
| --- | --- | --- |
| Build host | CMake >=3.16, CTest, Git for tag-derived version and external projects, pkg-config, Ninja on desktop or GNU Make for the upstream helpers. Both C and C++ compilers: `third_party/commons` enables CXX even for a C application. | CMake BSD-3-Clause; Git GPL-2.0; Ninja Apache-2.0; GNU Make GPL-3.0+; pkgconf ISC; check bundled notices. |
| Application | LVGL 8.3.11 tree and commons-c (MIT), SDL2 >=2.0.14 desktop for UI/input/threads, FreeType for rasterization and Fontconfig for discovery. Record actual font files, configuration and caches for UI tests. | SDL Zlib; FreeType FTL or GPL-2.0+; Fontconfig permissive, check per-file notices. |
| `core` IHSlib | LGPLv3 family. Target protobuf-c for checked-in `core/src/protobuf/*.pb-c.c`, Mbed TLS crypto, SDL threading/HID. Unix uses POSIX IP/UDP; other targets require SDL2_net. | protobuf-c BSD-style; Mbed TLS check selected version (Apache-2.0 or GPL option where offered); SDL_net Zlib. |
| Optional regeneration | Only a separate host operation: `IHSLIB_CODEGEN`, `protoc-c`, `protoc`/C plugin, Python 3 and `core/scripts/protobuf-src-fixup.py`. Top-level embedding defaults codegen and samples off. Do not run `protoc-gen`: it writes submodule files. | Google protobuf BSD-3-Clause; Python PSF; generation tool versions must be recorded separately. |
| SS4S and commons | SS4S LGPLv3 family. Opus decodes audio; inih parses generated SS4S module configuration. SDL audio; `dl` and pthread on Unix; Win32 DLL loader on Windows. Commons UUID selects `rpcrt4` on Windows hosts and `uuid` elsewhere. | Opus BSD-3-Clause; inih BSD-3-Clause; util-linux libuuid BSD-3-Clause; Windows system libraries follow OS terms. |
| Optional paths | ALSA, PulseAudio simple, libCEC, CURL controller DB updater, Linux input headers, PmLogLib and proprietary `SLAudio`/`SLVideo` are discovery-dependent. SDL2_image is gated off by root default. GStreamer belongs to samples. `cmake/sanitizers` (MIT) supplies build helpers. | Inspect enabled set; ALSA/Pulse libraries LGPL family, libCEC GPL family, curl license, SDL_image Zlib. Vendor terms and optional binaries unresolved; exclude from default desktop package candidates. |

The root specifically searches for Mbed TLS and links `MBEDCRYPTO_LIBRARY`. OpenSSL discovery inside standalone `core` does not make it a drop-in root alternative. Confirm headers plus `mbedtls`, `mbedx509`, `mbedcrypto` and API versions. Keep FFmpeg out of M001/M002. Existing checked-in UI resources do not require the separate Node resource regeneration pipeline.

### Source fallbacks

`third_party/commons/cmake/External*.cmake` can introduce additional target builds. URLs below are the actual selectors, not permission to run them. All use the target toolchain; generated import locations under `lib/` do not establish correct Windows DLL and import-library handling.

| Input / consumer | Recipe URL and pin evidence | SHA-256 status |
| --- | --- | --- |
| inih, SS4S list | [r56](https://github.com/benhoyt/inih/archive/refs/tags/r56.tar.gz), GitHub tag resolved to `5e1d9e2625842dddb3f9c086a50f22e4f45dfc2b`; generated CMake replaces upstream build | No digest in recipe; archive unverified |
| Mbed TLS, crypto | [v3.4.0](https://github.com/Mbed-TLS/mbedtls/archive/refs/tags/v3.4.0.tar.gz), tag `1873d3bfc2da771672bd8e7e8f41f57e0af77f33`, shared libraries, programs/tests off | No digest in recipe; archive unverified |
| protobuf-c, wire types | [1.4.1](https://github.com/protobuf-c/protobuf-c/releases/download/v1.4.1/protobuf-c-1.4.1.tar.gz), `build-cmake`, `BUILD_PROTOC=OFF` | No release API digest; [Buildroot reference](https://github.com/openlgtv/buildroot-nc4/blob/webos-d7ed7ee/package/protobuf-c/protobuf-c.hash) `4cc4facd508172f3e0a4d3a8736225d472418aee35b4ad053384b137b220339f` is third-party evidence |
| Opus, audio | [1.4](https://downloads.xiph.org/releases/opus/opus-1.4.tar.gz), shared; record intrinsics setting | Repository recipe `c9b32b4253be5ae63d1ff16eea06b94b5f0f2951b7a02aceef58e3a3ce49c51f`, not independently computed |

## Windows decision: portable MSYS2 UCRT64 package set

Under [ADR-004](adr/004-steam-and-webos.md), the SDL compatibility package chain below is an experimental comparison only. W1 requires verified genuine SDL2 and an ABI-compatible network library. Missing evidence blocks that baseline.

Prefer a reviewed, cached set of native packages from [MSYS2 UCRT64](https://www.msys2.org/docs/environments/), not a live `pacman -S` transaction. The [package table](UCRT64-PACKAGES.md) follows required binary edges from GCC, binutils, CRT, headers, winpthreads, Ninja, pkgconf, SDL compatibility and network, font libraries, protobuf-c, Opus, Mbed TLS and libinih. It excludes optional and build-from-source edges. Resolve virtual `sdl2` to `sdl2-compat` and `vulkan` to `vulkan-loader`. These are user-space packages, not a GPU driver request.

Additional host candidates below use GitHub release asset SHA-256 fields, not locally computed hashes. Keep host binaries separate from redistributable target libraries.

| Host artifact | Purpose and constraints | Published SHA-256 |
| --- | --- | --- |
| [MSYS2 base 2026-11-20 x64](https://github.com/msys2/msys2-installer/releases/download/2026-11-20/msys2-base-x86_64-20261120.tar.xz) | Optional portable pacman, shell and keyring bootstrap; installer project BSD-3-Clause, payload mixed. Archive tooling, key fingerprints, first-run behavior and internal versions pending. | `bd267f65e3656706d5e3b27d4f7d6c498e8ee3a54fcc3be200b7079bfc01f74a` |
| [MinGit 2.56.1.2 x64](https://github.com/git-for-windows/git/releases/download/v2.56.1.windows.2/MinGit-2.56.1.2-64-bit.zip) | Git for Windows host tools, GPL and bundled terms | `e9a9cad9be796c049d2bf709aadb728d85615011675b8e0c67548bda66f30d28` |
| [Kitware 3.31.10 Windows x64](https://github.com/Kitware/CMake/releases/download/v3.31.10/cmake-3.31.10-windows-x86_64.zip) | CMake/CTest/CPack; use Ninja 1.13.2-1. Prefer 3.x: generated inih project requests CMake policy compatibility with 3.0, [removed by 4.0](https://cmake.org/cmake/help/v4.0/release/4.0.html). | `13d1a463d7130df5339baedd63d8ae990aaf385062b2f42f372796143ae94086` |
| [Kitware 3.31.10 Linux x86-64](https://github.com/Kitware/CMake/releases/download/v3.31.10/cmake-3.31.10-linux-x86_64.tar.gz) | Same CMake line for native and cross hosts, supported host glibc floor to check | `3cb3dd247b6a1de2d0f4b20c6fd4326c9024e894cebc9dc8699758887e566ca7` |

Use a dedicated user-owned root with explicit executable paths, package metadata and library prefixes. No global integration, PATH changes, registry edits or reliance on another toolchain. Reject packages requiring privileged post-install actions. Before approval verify package signatures, extraction and link handling, publisher keys, and a complete offline restore. Do not deploy the MSYS shell runtime with the application.

- **Toolchain:** `x86_64-w64-mingw32`, UCRT, GCC/G++ and libgcc/libstdc++ 16.2.0-7, GNU binutils/ld 2.47-5, MinGW headers/CRT/winpthreads 14.0.0.r777.g38da246f8-2. Confirm compiler search paths, thread model, SEH, native `ucrtbase.dll` OS version and `libwinpthread-1.dll` imports. The target triple alone cannot prove UCRT. `pkgconf` 1~3.0.11-2 lists both `pkgconf.exe` and `pkg-config.exe`.
- **SDL:** [SDL2](https://packages.msys2.org/package/mingw-w64-ucrt-x86_64-SDL2) is virtual. `sdl2-compat` 2.32.76-1 supplies `SDL2.dll` over SDL3 3.4.22-1. Its [template](https://github.com/libsdl-org/sdl2-compat/blob/release-2.32.76/sdl2-compat.pc.in) declares `Provides: sdl2` in `sdl2-compat.pc`. Verify `pkgconf` satisfies the versioned query and both header layouts. [SDL2_net](https://packages.msys2.org/package/mingw-w64-ucrt-x86_64-SDL2_net) resolves to `sdl2-net` 2.4.0-2. Test real SDL2 separately if compatibility behavior differs. [Upstream MinGW SDL2 2.32.10](https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-devel-2.32.10-mingw.zip) has GitHub SHA-256 `f15cff5fca62ec9381a016ef1d42a95c638cd72d2f226ba5781c76fe43dbd1ac`; [SDL_net 2.2.0](https://github.com/libsdl-org/SDL_net/releases/download/release-2.2.0/SDL2_net-devel-2.2.0-mingw.zip) lacks a release API digest. Both Zlib; UCRT linkage and `.pc` paths unverified. Do not mix providers.
- **Runtime:** Fontconfig 2.18.4-1 needs Expat and FreeType 2.15.0-1; FreeType and HarfBuzz form a package cycle. Install as a coherent set. Include font configuration and check missing-font behavior. Protobuf-c 1.5.2-11 lists `protoc-c` (no `.exe` suffix), `protoc-gen-c.exe` and a target DLL; protobuf 36.2-2 supplies `protoc.exe`. Verify alias semantics before any regeneration. Google protobuf and Abseil are package dependencies, not necessarily application imports. Opus 1.6.1-2, Mbed TLS 3.6.7-1 and libinih 63-1 avoid source fallbacks if discovery succeeds.
- **Risks visible in source:** `core/src/platforms/ihs_udp_sdl.c` has a different send signature and lacks the blocking/timeout implementations declared by the UDP API. Non-Unix selection omits `ihs_ip_posix.c`. `third_party/ss4s/src/CMakeLists.txt` selects the Win32 loader but only adds `mutex_pthread.c` outside WIN32. Check module output names, exports and generated INI discovery. These are M002 leads, not measured failures. Trace imports recursively from the executable **and** every loaded SS4S DLL before declaring runtime closure.

### Why not vcpkg first?

At [vcpkg 2025.06.13](https://github.com/microsoft/vcpkg/tree/ef7dbf94b9198bc58f45951adcf1f041fcbc5ea0/ports) the port manifests list `sdl2` 2.32.8, `sdl2-net` 2.2.0#3, `protobuf-c` 1.5.2, `protobuf` 5.29.3#1, `fontconfig` 2.15.0#4, `freetype` 2.13.3, `opus` 1.5.2, `mbedtls` 3.6.2, `inih` 59 and `pkgconf` 2.4.3#1. These are comparison recipes, not selected binaries. Inspect each `ports/<name>/portfile.cmake` for its source hashes and patches. The [protobuf-c port](https://github.com/microsoft/vcpkg/blob/ef7dbf94b9198bc58f45951adcf1f041fcbc5ea0/ports/protobuf-c/portfile.cmake) gates compiler creation on `tools`; [Fontconfig](https://github.com/microsoft/vcpkg/blob/ef7dbf94b9198bc58f45951adcf1f041fcbc5ea0/ports/fontconfig/vcpkg.json) adds host gperf and Meson plus target dirent, Expat and FreeType.

[Manifest versioning](https://learn.microsoft.com/en-us/vcpkg/users/versioning) and genuine SDL2 are advantages. The [community MinGW triplet](https://github.com/microsoft/vcpkg/blob/ef7dbf94b9198bc58f45951adcf1f041fcbc5ea0/triplets/community/x64-mingw-dynamic.cmake) passes PATH through and specifies dynamic linkage, not a particular UCRT compiler. A baseline alone does not pin the executable, compiler, host tools, features, caches or `.pc` behavior. Prefer MSYS2's native package metadata first. Revisit vcpkg with explicit host and target triplets if SDL compatibility or archive retention blocks that route.

## Linux native

**Linux candidate:** Debian Bookworm x86-64 glibc, GCC/G++ 12.2.0-14+deb12u1, binutils 2.40-2, Ninja 1.11.1-2~deb12u1 and pkgconf 1.8.1-1. The [Debian graph](DEBIAN-PACKAGES.md) includes POSIX/glibc headers, native SDL2 2.26.5, fonts, protobuf-c, Opus, Mbed TLS 2.28.3, inih and UUID. Confirm compatibility of the crypto API with 2.x vs 3.x. SDL brings X11/Wayland, audio and graphics development packages; record actual auto-enabled modules. Native tests execute on this host. `ubuntu-latest` in the upstream workflow is a cross-build host, not evidence of native CI.

Debian metadata is not a license manifest. Per-row license status is unverified beyond the component guidance above; use each exact source package's `debian/copyright` and binary `/usr/share/doc/<package>/copyright` before approval. Pin an authenticated snapshot, base image, security updates, Essential packages, package alternatives, build-host tools and signer keys. Index `Provides` fields identify mawk for `awk` and libc6-dev for `libc-dev`. Verify selection against the actual solver. Acquire Linux packages only in the appropriate CI environment.
