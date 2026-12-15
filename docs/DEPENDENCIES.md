# Dependencies and attribution

## M001.1 baseline

Parent `3b382603a1238b96a5162112180edf8c990aed34` records the following gitlinks. The parent tree is authoritative for revisions; [`.gitmodules`](../.gitmodules) defines remote URLs. These are historical reference values, not a second update mechanism.

| Path | Upstream | Commit |
| --- | --- | --- |
| `cmake/sanitizers` | arsenm/sanitizers-cmake | `99e159ec9bc8dd362b08d18436bd40ff0648417b` |
| `core` | mariotaku/ihslib | `6b510bfda007b478588a3287a05a35124a182b63` |
| `third_party/commons` | mariotaku/commons-c | `d72205e7f8268c122cdd6068aa80e8d04d6c485c` |
| `third_party/lvgl` | lvgl/lvgl | `cc1ee05f18378f7b5d56456c090651c84db596a3` |
| `third_party/ss4s` | mariotaku/ss4s | `944470d21e6104cdb43d2d55a02c439a6b841430` |

Preserve all five revisions during M001.1. No submodule edits or forks. Future modifications require an explicitly approved fork or a documented, reproducible patch strategy. For patches, pin the base, patch hashes, application order and verification steps; apply in an isolated build copy and fail on drift. For gitlink changes, publish the dependency commit to an accessible remote first and verify a clean recursive checkout can retrieve it using the intended CI access **before** referencing it in the parent. Include the old/new SHAs, rationale, license impact and validation in review. A local-only commit is never sufficient.

## ihslib pairing key exchange patch

TV build pin: `core` (mariotaku/ihslib) at `1881b9a05f2033a9e9c41252515e96b8af8185cf`. Upstream PR [#4](https://github.com/mariotaku/ihslib/pull/4) ("Authentication with PIN generation and handshake", commits `5141ab9` and `f68de5f`, still unmerged) is applied as a patch because current Steam hosts reject the old key-escrow-only authorization with `ERemoteDeviceAuthorizationFailed` (ihslib `IHS_AuthorizationFailed`). The PR adds the X25519 key exchange Steam Link performs and per-host negotiated secret keys (`IHS_ClientGetSecretKey` / `IHS_ClientSetSecretKey`).

- Patch: [`cmake/patches/ihslib-pr4.patch`](../cmake/patches/ihslib-pr4.patch), SHA-256 `8db6933b336cc42b455b798e53f9532ff6586418e973f4448e9e2fdbe8d122d1`, generated with `git diff 1881b9a05f2033a9e9c41252515e96b8af8185cf..f68de5f` on the PR head `refs/pull/4/head` (author: Simone Caronni).
- Application: [`cmake/IhslibPatch.cmake`](../cmake/IhslibPatch.cmake) runs at configure time. It verifies the patch SHA-256, verifies the `core` submodule commit when git metadata is present, copies `core` (without `.git`) to `${CMAKE_BINARY_DIR}/ihslib-patched`, runs `git apply --check`, then applies the patch. Hash mismatch, commit drift or patch context drift abort configuration. The submodule itself is never modified.
- License impact: the patch adds code to ihslib under its existing LGPL-3.0-or-later terms with copyright headers retained. It is a modification of the dependency, so corresponding source for binary distribution includes `core` at the pinned commit plus this patch.
- Revert: remove `cmake/patches/ihslib-pr4.patch` and `cmake/IhslibPatch.cmake`, restore `add_subdirectory(core)` in the top-level `CMakeLists.txt`, and remove the per-host key handling in `app/backend/host_manager.c` / `app/util/client_info.c`. The app compiles against unpatched `1881b9a` if those calls are removed.
- Validation: CI run must configure, compile and package the patched tree; unit checks in `core` `tests/test_authorization.c` and `tests/test_crypto.c` (added by the patch) were reviewed for expected X25519 SHA-256 key exchange behavior. On-device validation is pairing a TV with a current Steam host and streaming from the stored per-host key.

## ihslib media packet recovery

Apply the local [window patch](../cmake/patches/ihslib-window-resync.patch) second, after PR #4, on `1881b9a05f2033a9e9c41252515e96b8af8185cf`. The same isolated CMake checks enforce SHA-256 `70af5944a9164d3f7cdf5b8593a9fa694e34d824fd91449aeae4828d6f809f22` and patch context. Include this modification with the LGPL-3.0-or-later ihslib source.

Media channels reset on gaps that would fill or exceed the ring, report loss and retry a new frame head. The worker rechecks stale frames after each wake. TV CI runs the packet window regression under ASan and UBSan on the runner. On TV, navigate the Steam library and check for continued motion after any `Video channel resync` log.

To revert just this change, remove the second `ihslib_apply_patch` call, its patch, the packet window workflow step and this section, then reconfigure.

## webOS UHD negotiation

On webOS only, apply the local [UHD patch](../cmake/patches/ihslib-webos-uhd.patch) third, after window recovery on `1881b9a05f2033a9e9c41252515e96b8af8185cf`. SHA-256 `e8e4ed31e4aef79db8a8f2f52b4f6606f73b8a69bb9832805f974d5d66d3cbb8`; distribute with the LGPL-3.0-or-later ihslib source.

The patched session config carries the app's runtime request. Use the TV UHD flag and SS4S codec and size limits, falling back to a 1080p ceiling without UHD evidence. Clamp frame rate and bitrate to reported limits. Unknown limits allow a trial, not a claim of support. Rebuild both sides of this private ABI together. Revert the webOS app integration with the patch.

Request up to 3840×2160 at 60 Hz, Fast quality, 25 Mbps with a 35 Mbps burst ceiling and a 512 KiB socket receive buffer. Poll complete video frames before applying the 50 ms discard threshold to blocked queues. Compare assembly gaps of at least 100 ms with sender intervals. Verify host capture and encoded size, TV codec, accepted frames and sequence losses during motion. SS4S latency is a player estimate (-1 if unavailable), not input-to-display time. To revert, remove the third patch and its call and the `IHSPLAY_WEBOS_UHD` definition, then reconfigure. Revert this patch before removing window recovery.

## webOS session measurements

Local LGPL-3.0-or-later patch `ihslib-webos-perf.patch` (SHA-256 `58e8f5356a34d0d1491a9114244cd3ef4e3e19cb889999a50ff5c6dbf6981f04`)
follows the UHD patch on the same isolated ihslib base. Revert with the app instrumentation and
histogram CI test. Validate with the TV workflow and compare the same game against `baseline/playable-1440p-b7d9d6e`
(1440p H.264, 25 Mbps target, 37 output gaps ≥100 ms in 374 s, 214 ms peak).

Perf fields use `count:p50/p95/p99/max` over approximately five seconds of traffic, in microseconds
unless marked. Percentiles are histogram upper bounds capped by the observed maximum. Zero samples
means unavailable, including when the kernel does not supply UDP timestamps. Socket age uses paired
realtime readings; clock adjustments can invalidate it. Other durations use local monotonic time.
Skipped IDs can arrive late; window slots include holes. Fragment span measures insertions, ready time
starts at last insertion, and output gap measures packet-window releases, not display flips.
TX includes all queued packets. HID dispatch excludes host processing. SS4S estimates are not scanout.

## webOS codec advertisement

Local LGPL-3.0-or-later `ihslib-webos-codecs.patch` (SHA-256 `972d27d30ec9525686a94f886d81b2331aef22349b8e8dfd2da9866af5fe1010`)
applies fifth to the same isolated ihslib base, after the measurements patch.
[`CStreamingClientCaps.supported_video_codecs`](https://github.com/SteamDatabase/Protobufs/blob/master/steam/steammessages_remoteplay.proto)
is repeated enum field 15. Use protobuf-c unknown fields on the outgoing message until the pinned
schema includes it. Retain field 5 for older peers. Propose only a shared codec, preferring HEVC.
The initial host offer precedes this advertisement; compare host offer, SetConfig, StartVideoData,
NVENC selection, parsed SPS and NDL track/playback on hardware. An open call alone cannot confirm decoding.

The TV workflow checks serialized bytes and selection with test-only [protobuf-c v1.5.2](https://github.com/protobuf-c/protobuf-c/tree/v1.5.2)
(BSD-2-Clause, archive SHA-256 `cea46eeaa19c52924938b582c5d128a6ed3b6fb5b3f4677476a1781cc06e03f3`).
No runner library enters the IPK. Remove this patch, its CMake call and the codec test/step to revert.

## SS4S NDL webOS 5 PTS patch

The pinned SS4S NDL webOS 5 backend passes PTS `0` to `NDL_DirectAudioPlay` and `NDL_DirectVideoPlay`. NDL expects the PTS in milliseconds elapsed since `NDL_DirectMediaLoad` so it can pace video against the primed audio plane; passing `0` freezes or tears playback on TV hardware.

- Patch: [`cmake/patches/ss4s-ndl-webos5-pts.patch`](../cmake/patches/ss4s-ndl-webos5-pts.patch), SHA-256 `def52386e333820eff01e6508a4ea54bc8e056a7fc7eaf8795a5b4b0b192efb9`, generated with `git diff` from `third_party/ss4s` at `944470d21e6104cdb43d2d55a02c439a6b841430`. It adds `mediaLoadedTime` and `SS4S_NDL_webOS5_GetPts` (monotonic milliseconds since media load), records the load time after `NDL_DirectMediaLoad`, and uses the elapsed PTS for the PCM prime, audio feeds, and `NDL_DirectVideoPlay`.
- Application: [`cmake/Ss4sPatch.cmake`](../cmake/Ss4sPatch.cmake) runs at configure time. It verifies the patch SHA-256, verifies the `third_party/ss4s` submodule commit when git metadata is present, copies the submodule (without `.git`) to `${CMAKE_BINARY_DIR}/ss4s-patched`, runs `git apply --check`, then applies the patch and verifies the new declaration. Hash mismatch, commit drift or patch context drift abort configuration. The submodule itself is never modified. The top-level `CMakeLists.txt` adds the patched copy instead of the submodule path.
- License impact: changes remain under SS4S's existing license terms; modified source is the pinned submodule plus this patch, which must accompany corresponding source for binary distribution.
- Revert: remove `cmake/patches/ss4s-ndl-webos5-pts.patch` and `cmake/Ss4sPatch.cmake`, restore `add_subdirectory(third_party/ss4s)` in the top-level `CMakeLists.txt`, and remove this section. The app compiles against unpatched `944470d`.
- Validation: configure must apply the patch without drift; CI must compile, package and verify the IPK. On device, streaming should render moving video without freezing or tearing.

## Native inputs

See the [M001.2 inventory](NATIVE-INPUTS.md), [webOS comparison](WEBOS-INPUTS.md) and [proposed lock and baseline experiments](BASELINE-EXPERIMENTS.md). These are metadata findings and plans, not a provisioned environment.

For actual M001.3 archive checks, rejected layouts and the offline review procedure see [artifact evidence](ARTIFACTS.md).

The [build](../CMakeLists.txt) discovers SDL2, FreeType, Fontconfig, protobuf-c, Opus and Mbed TLS. Desktop SDL2 has a minimum of 2.0.14, not an exact pin. Check SDL2_net for the non-Unix core path. Include optional modules, runtime DLLs, transitive packages, webOS SDL backport, SDK/sysroot, packaging and verification tools in the inventory. The [build workflow](../.github/workflows/build-test.yml) uses moving downloads; the baseline is not a verified lock.

For future provisioning:

1. Record exact versions, package revisions, host/target ABI, source URL, SHA-256, upstream signature or trusted digest source, license and build options for every archive. Pin source repositories and CI actions by full commit. Resolve branches and `latest` outside normal builds.
2. Verify authenticity of the expected digest, then verify bytes before extraction or execution, including cache hits. Fail on missing inputs or mismatches. Do not silently substitute host libraries or newer packages.
3. Cache by digest in authorized user-local storage. Separate toolchains, sysroots and runtime libraries by target. Record resolved versions and hashes in [artifact provenance](VALIDATION.md). Test a clean restore without floating dependency resolution.
4. Review upgrades separately with compatibility evidence, an updated inventory and a rollback reference. See [ADR-002](adr/002-native-toolchains.md).

## Distribution

Preserve [IHSplay's GPL-3.0 license](../LICENSE), upstream authorship, notices and modification history. For binary distribution provide the license and complete corresponding source for the exact release, including required build and installation scripts, dependency revisions and patches. Check installation-information obligations where applicable. Inventory separately licensed libraries, plugins, fonts, icons, runtime DLLs and SDK redistribution rights. Retain required notices and satisfy each component's source and relinking terms. Resolve unknown rights before shipping.

FFmpeg is deferred to M003. Prefer replaceable shared libraries with GPL and nonfree options disabled. Review the actual configuration and linked libraries against [FFmpeg licensing guidance](https://ffmpeg.org/legal.html). Preserve matching sources, configuration, changes and notices. Do not distribute a nonfree build. Evaluate codec patent obligations separately.
