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
