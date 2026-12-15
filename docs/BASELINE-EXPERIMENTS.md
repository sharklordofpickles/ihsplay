# Proposed dependency lock and baseline experiments

**Design only.** None of these builds has been run for M001.2. The [native inventory](NATIVE-INPUTS.md) and [webOS evidence](WEBOS-INPUTS.md) contain candidates, not an approved lock. Configuration can download dependencies; do not run this protocol until separately authorized.

## Proposed machine-readable format

Use UTF-8 JSON with a versioned schema, unique keys and deterministic serialization. This type sketch describes a future validator, not a lock containing placeholder inputs.

```text
Lock {
  schemaVersion: integer, source: Git, submodules: map<relativePath, Git>,
  profiles: map<profileId, Profile>, inputs: map<inputId, Input>
}
Git { url: httpsURL, commit: fullGitObjectId }
Profile {
  host: Platform, target: Platform, imageIdentity: string,
  generator: string, configuration: string, cmakeOptions: map<string,string>,
  tools: map<role,inputId>, roots: list<inputId>, allowedEnvironment: list<string>
}
Platform { os: string, arch: string, abi: string, runtime: string }
Input {
  name: string, purpose: string, version: string, revision: string,
  upstream: httpsURL, role: hostTool | targetLibrary | runtime | data | source,
  runsOn: Platform, producesFor: Platform, license: SPDXExpression | LicenseRef,
  notices: list<relativePath>, source: Git | Archive,
  depends: list<{id: inputId, kind: build | link | runtime | data}>,
  patches: orderedList<Archive>, options: map<string,string>
}
Archive {
  url: httpsURL, filename: string, bytes: positiveInteger, sha256: lowercaseHex64,
  evidence: list<{kind: publisher | signedIndex | thirdParty | local,
                  reference: string, digest: string, signer: optional<string>}>
}
```

Use separate profiles for Windows native, Linux native, historical TV and current TV. A cross-compiler executes on the host and emits code for the target. Model SDK components as members of their authenticated archive, not fictitious URLs. Record signed index identities, selected alternatives, epoch and package revision; preserve exact build options and ordered patch hashes. Allow mutually dependent binary packages as one resolved group, not ambiguous or missing providers.

Reject unknown or floating revisions, mismatched ABI, duplicate identities, unresolved edges, undocumented licenses, untrusted digest sources and missing bytes. A hash computed after download alone cannot authenticate the source. Require independent local verification against reviewed evidence before execution, including cache restores. Keep actual measured hashes, signer validation, time, resolved paths and build results in a separate attestation referencing the lock digest. Test cache-only restore and deliberate bad-hash rejection before using a lock in CI.

## Experimental controls

Use one clean, isolated recursive checkout per experiment at `3b382603a1238b96a5162112180edf8c990aed34` with complete tags, the [five recorded gitlinks](DEPENDENCIES.md), no prior `dist/`, no build cache and no user edits. Record tag resolution, host image, tool paths, versions and dependency inventory first. Do not reset an existing worktree. Use process-local discovery settings only, no changes to Windows PATH or global configuration.

```text
git rev-parse HEAD
git describe --tags --abbrev=0
git status --short --branch --untracked-files=all
git submodule status --recursive
git ls-tree -r HEAD
```

Do not let CMake resolve unreviewed network inputs. Before configuration supply reviewed target packages or a controlled, verified source mirror reproducing the original URLs and Git refs. Record each substitution. If a baseline would fetch an unverified input, stop and report a blocked acquisition. Distinguish the original acquisition process, unchanged source with controlled inputs, and later patched builds. Stop at each failing command, capture stdout, stderr and exit status, and never promote a partial build.

| Run | Prerequisites | Expected evidence, not a prediction |
| --- | --- | --- |
| W1 | Windows x64, approved user-local UCRT64 set, compatible pkgconf provider, CMake and Ninja | Native PE x64, import and plugin inventory or first classified failure. No UI or video requirement. |
| L1 | Linux x86-64, reviewed Debian host and target packages | Native ELF, selected drivers, CTest inventory and actual results. |
| L2 | Same host, standalone `core`, samples and generation disabled | Protocol/HID tests separate from root; report skips and missing devices. |
| H1 / C1 | Separate Linux x86-64 hosts or isolated directories, historical / current SDK, approved packaging tools and firmware symbols | Compare exact archive tree, relocation, compiler, ABI, configuration, link, IPK and verifier outcomes independently. |

### W1 — PowerShell

Require verified genuine SDL2 and matching SDL2_net for W1. Inspect the actual provider and ABI, not just the version query. If unavailable mark W1 blocked; SDL2-compat requires a separate experimental profile and results.

Provisioning must first supply `IHS_UCRT_ROOT` (native prefix), `IHS_CMAKE_BIN` and `IHS_GIT_EXE` as explicit user-local session inputs. Confirm that all point inside approved directories. These are proposed inputs, not current repository options. Check `$LASTEXITCODE` after each native command. No bootstrap or environment activation is implied.

```powershell
$u = $env:IHS_UCRT_ROOT
$b = Join-Path $u 'bin'
$cm = Join-Path $env:IHS_CMAKE_BIN 'cmake.exe'
$pc = Join-Path $b 'pkgconf.exe'
& $cm --version
& "$b\ninja.exe" --version
& "$b\gcc.exe" -v
& "$b\g++.exe" -dumpmachine
& "$b\ld.exe" --version
& $pc --version
& $pc --with-path="$u/lib/pkgconfig" --modversion 'sdl2 >= 2.0.14' SDL2_net freetype2 fontconfig libprotobuf-c opus inih
& $cm -S . -B out/w1 -G Ninja -DCMAKE_BUILD_TYPE=Debug `
  "-DCMAKE_C_COMPILER=$b/gcc.exe" "-DCMAKE_CXX_COMPILER=$b/g++.exe" `
  "-DCMAKE_MAKE_PROGRAM=$b/ninja.exe" "-DCMAKE_PREFIX_PATH=$u" `
  "-DPKG_CONFIG_EXECUTABLE=$pc" "-DGIT_EXECUTABLE=$env:IHS_GIT_EXE" `
  -DIHSLIB_CODEGEN=OFF -DIHSLIB_SAMPLES=OFF -DSS4S_ENABLE_TESTS=OFF
& $cm --build out/w1 --verbose
Get-ChildItem out/w1 -Recurse -Include ihsplay.exe,*.dll | ForEach-Object { & "$b\objdump.exe" -p $_.FullName }
& "$env:IHS_CMAKE_BIN\ctest.exe" --test-dir out/w1 -N
& "$env:IHS_CMAKE_BIN\ctest.exe" --test-dir out/w1 --no-tests=error --output-on-failure
```

The root calls literal `git describe`; `GIT_EXECUTABLE` alone does not change that command. Record the Git actually discoverable or the fallback version. Verify CMake found only approved prefixes. If the direct pkgconf query fails, record its diagnostics and the available `.pc` files; do not silently rename one. A documented failure is an M001 result, not M002 acceptance.

### L1 / L2 — native Linux

The following shell examples assume a controlled Linux host whose command names already resolve to reviewed tools. Capture `command -v` and version output. Use separate build directories and keep assertions enabled.

```sh
cmake --version
ninja --version
gcc -v
g++ -dumpmachine
ld --version
pkg-config --modversion sdl2 fontconfig freetype2 libprotobuf-c opus inih uuid
cmake -S . -B out/l1 -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ -DIHSLIB_CODEGEN=OFF -DIHSLIB_SAMPLES=OFF
cmake --build out/l1 --verbose
readelf -h -d out/l1/app/ihsplay
ctest --test-dir out/l1 -N
ctest --test-dir out/l1 --output-on-failure --no-tests=error
```

```sh
cmake -S core -B out/l2 -G Ninja -DCMAKE_BUILD_TYPE=Debug -DIHSLIB_CODEGEN=OFF -DIHSLIB_SAMPLES=OFF
cmake --build out/l2 --verbose
ctest --test-dir out/l2 -N
SDL_AUDIODRIVER=dummy SDL_VIDEODRIVER=dummy ctest --test-dir out/l2 --output-on-failure --no-tests=error
```

Run L2 independently if L1 fails. Do not infer rendered UI, audio playback or TV support from dummy-driver tests.

### H1 / C1 — webOS, run once per SDK

Before extraction a separately authorized verifier must authenticate the archive, inspect member paths and symlinks, and reject unsafe entries. `ARCHIVE`, `EXPECTED_SHA256` and `SDK` refer to the approved file, reviewed digest and fresh extracted root respectively. Preserve the original archive. Use `RUN=h1` or `RUN=c1` and a fresh checkout per run because the helper writes to source-root `dist/`.

```sh
printf '%s  %s\n' "$EXPECTED_SHA256" "$ARCHIVE" | sha256sum -c -
tar -tzf "$ARCHIVE"
test -x "$SDK/relocate-sdk.sh"
"$SDK/relocate-sdk.sh"
test -f "$SDK/share/buildroot/toolchainfile.cmake"
readlink -f "$SDK/usr/share/buildroot/toolchainfile.cmake"
"$SDK/bin/arm-webos-linux-gnueabi-gcc" -v
"$SDK/bin/arm-webos-linux-gnueabi-gcc" -dumpmachine
"$SDK/bin/arm-webos-linux-gnueabi-gcc" -print-sysroot
"$SDK/bin/arm-webos-linux-gnueabi-ld" --version
wayland-scanner --version
command -v ares-package webosbrew-gen-manifest webosbrew-ipk-verify
CI=true TOOLCHAIN_FILE="$SDK/usr/share/buildroot/toolchainfile.cmake" CMAKE_BINARY_DIR="out/$RUN" ./tools/webos/easy_build.sh -DCMAKE_BUILD_TYPE=Release
"$SDK/bin/arm-webos-linux-gnueabi-readelf" -h -A -d "out/$RUN/app/ihsplay"
ls -l dist/*.ipk dist/*.manifest.json
sha256sum dist/*.ipk dist/*.manifest.json
webosbrew-ipk-verify -f markdown -d -o "out/$RUN/verification.md" dist/*.ipk
```

If `usr/share` is absent, classify the original path failure first. Test the canonical `share` path only as a labeled follow-up in a fresh directory. Check the package file list, app ID, version, icon, backport RPATH, SS4S modules and required firmware symbols. Verify the resolved external SDL commit and every fallback. No release, device installation or launch.

## Evidence handoff

For each run retain the [validation record](VALIDATION.md), sanitized cache, configuration and verbose build logs, compiler search paths, module list, package metadata, lock digest, exact command outcomes, test listing/results, binary inspection and artifact hashes. For failures include the first relevant diagnostic, stage, reproduction, affected profile and follow-up. Mark downstream stages **not run**, not passed. Repeat cleanly before claiming reproducibility; distinguish equivalent behavior from identical bytes. Protect pairing data, local identity and secrets. Publication requires [separate approval](../CONTRIBUTING.md).
