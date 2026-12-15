# M001.3 acquisition evidence

The [candidate](../tools/artifacts/candidate.json) is for review only. **No execution, installation or extraction is approved.** The [M001.2 tables](NATIVE-INPUTS.md) preserve earlier metadata observations. Only the records in this candidate and the separately documented SDL probe were acquired. No Pi or Linux native package payloads are part of this pass.

The two acquisition ledgers record 103 distinct transfers (874,463,235 payload bytes): 51 candidate records, 50 proof files and the probe plus its signature. Cache file lengths total 874,567,566 bytes including plans, logs and derived keyrings. These figures exclude HTTP overhead and research page views. Of the 51 records, 42 MSYS2 packages, Kitware CMake and two Debian metadata objects passed signature checks. Four packaging inputs matched release digests only. Both SDKs are blocked.

## Recheck on this Windows profile

From the repository root, using existing user-local Python 3.15 and Git for Windows:

```powershell
python -B tools/artifacts/validate.py
python -B tools/artifacts/review.py
python -B tools/artifacts/test_validate.py
```

`validate.py` checks schema 1, platform and dependency references, approval policy and cached SHA-256 including proof files. `review.py` additionally calls existing `gpgv` with explicit isolated keyrings, checks package identities, and compares member inspections with recorded results. A successful replay includes *reproducing* documented rejections. `inventory.py` is the one-time offline generator using this acquisition's local URL plans and transfer ledgers. It refuses to overwrite an existing candidate. No script installs packages or invokes archive contents.

The cache is `%LOCALAPPDATA%\IHSplay\cache\artifacts`; file names are lowercase SHA-256 values. Keep the transfer plans, ledgers and derived public keyrings with the cache. Use the recorded URL and digest together: upstream URLs can change or disappear. The cache is not a trust anchor. Review candidate changes independently before replay. For any future acquisition, check free space, verify existing hits, enforce HTTPS and size budgets, verify new bytes before promoting a temporary file, and obtain approval before cumulative transfers exceed 5 GiB or storage exceeds 10 GiB.

`authenticated` means a valid signature from a pinned upstream identity, directly or over the checksum list. `digest-matched` compares against a GitHub release digest without establishing a separate publisher signature. `blocked` overrides a digest match. `expectedSha256` for directly signed inputs without a published digest is a **local replay pin** taken after signature verification, not a publisher hash. `basis` records this distinction. `mandatory` applies to the proposed profile, not to every build. The SDKs are separate alternatives; neither is eligible. `depends` tracks selected artifact edges, not the whole OS, optional features or dynamic imports.

## Windows

Use signed native [MSYS2 UCRT64 archives](https://repo.msys2.org/mingw/ucrt64/) directly for review. This avoids the installer, shell bootstrap and a rolling update transaction. The [packager fingerprints](https://www.msys2.org/dev/keyring/) are pinned separately from the [public keys and revocation list](https://github.com/msys2/MSYS2-keyring). Check detached signatures and `.PKGINFO`, including exact package name and version. `vulkan-loader` provides `vulkan`; no driver is included. The Fontconfig and GLib packages have libalpm hooks outside `ucrt64/`; identify those as package-manager metadata only. Do not run them. CMake uses the [Kitware release](https://github.com/Kitware/CMake/releases/tag/v3.31.10) signed SHA-256 list and [published signing key reference](https://cmake.org/download/).

Genuine SDL2 2.32.10-1 and SDL2_net 2.4.0-1 contain x64 PE DLLs with UCRT API-set strings and matching pkg-config names. SDL2_net refers to SDL2.dll. This is static evidence only. The signed [2.2.0-1 probe](https://repo.msys2.org/mingw/ucrt64/mingw-w64-ucrt-x86_64-SDL2_net-2.2.0-1-any.pkg.tar.zst) requires `gcc-libs`, not advertised by the selected runtime packages. Keep it outside the candidate. SDL2-compat and SDL3 remain a distinct, unacquired experiment.

Local SHA-256 for the rejected probe: `330cfc41df8310782636e6eafa2d2ad3b898680de9ec2b2d999f21fda0e555a3`. Its detached `.sig` has local SHA-256 `0792abd5f5db045cef1cdce9c2f58c1380ba3c5370e434cad02094a34f7e9f11`. Both the probe and selected SDL packages verified against MSYS2 packager `5F944B027F7FE2091985AA2EFA11531AA0AA7F57`.

## Linux and webOS

The [Debian Bookworm snapshot](https://snapshot.debian.org/archive/debian/20260712T000000Z/dists/bookworm/) is a historical baseline, not a current security update set. All three `InRelease` signatures matched [Debian fingerprints](https://ftp-master.debian.org/keys.html). Its SHA-256 and size for `main/binary-amd64/Packages.gz` matched. All 306 [native inventory](DEBIAN-PACKAGES.md) names, versions, filenames and digests matched that index. Defer solver, security snapshot and package downloads to Linux CI.

Both [SDKs](WEBOS-INPUTS.md) contain the expected root, `relocate-sdk.sh`, `share/buildroot/toolchainfile.cmake`, `usr -> .` and `bin/arm-webos-linux-gnueabi-gcc -> toolchain-wrapper`. The current archive also contains `share/buildroot/sdk-relocs`. Both were rejected before extraction:

| SDK | Digest provenance | Read-only scan |
| --- | --- | --- |
| Historical | Matches third-party Nix reference only | 46,847 paths; 19 link violations including `/tmp/cirrus-ci-build/output/host/share/gettext-tiny` and absolute font configuration targets |
| Current | Matches GitHub SHA-256 | 46,730 paths; two link violations: `/usr/bin/udevadm` and `/__w/buildroot-nc4/buildroot-nc4/output/host/share/gettext-tiny` |

Do not follow or silently rewrite these links. Seek publisher-corrected archives or separately review a Linux-only relocation plan with a complete link map and confinement tests. Historical authenticity remains unresolved independently of layout.

The four Linux amd64 `.deb` assets are webOS-specific host tools, not native Linux provisioning. Their control records require glibc >=2.34 for the executables, liblzma5 >=5.1.1alpha+20120614 for the manifest generator and IPK verifier, and the firmware symbols package for verification. No package manager or maintainer scripts were run. Check data rights, firmware coverage, signatures, SDK licensing and runtime closure before use.

## Proposed M001.4

After approval, recheck the cache and current revocations, confirm redistribution and installation terms, and test safe prefix projection in a new user-local Windows directory. Review hard links, collisions across packages, font configuration and relocatable `.pc` prefixes before extraction. Use explicit paths and isolate from other MinGW installations. Under separate execution permission check GCC/G++, binutils, CMake, Ninja and pkgconf identities, real SDL2 headers, link/import ABI and SS4S DLL search paths. Record a clean restore and rollback limited to that new directory. Keep SDK provisioning blocked and Linux provisioning in CI. Request separate authorization for unmodified application builds.
