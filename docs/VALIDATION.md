# Validation and evidence

## Remote Play hardware reference

Primary setup: LG C6H 77-inch OLED (webOS 26, 3840×2160, HDR10, Dolby Vision, HEVC, Ethernet)
and Windows host (RTX 4070 NVENC, 32 GB RAM, Wi-Fi). These are test conditions, not capability defaults.

Compare panel dimensions and refresh with the SDL UI and SS4S limits separately. Check Steam capture,
negotiated codec, SPS dimensions and component depths, decoder open and accepted frames during motion.
Verify presentation with a moving frame counter and high-speed video for cadence and input delay.
Require matching source, transfer function, metadata and TV output indication before reporting an HDR mode.
Record missing evidence as unknown; 10-bit input alone does not confirm HDR.

## Repository checks

Run the [checkout preflight](../DEVELOPMENT.md) before and after the change. Review status and all tracked and staged changes:

```text
git status --short --untracked-files=all
git diff --check
git diff --cached --check
git diff HEAD
git submodule status --recursive
```

Ordinary diffs omit untracked files. Review each new file in full, including whitespace. For documentation, resolve every relative link from the containing file, check path case and anchors, and compare target roles, milestone boundaries and decisions across documents.

## Build and test evidence

Record the exact revision and dirty state, submodule SHAs, host and target architectures, tool and input hashes, environment overrides, configuration, commands, exit codes and logs. Start from an empty build directory. Separate acquisition, configuration, compilation, linking, packaging and runtime failures. For a failed baseline preserve the first actionable diagnostic and assign follow-up without patching the experiment.

For a configured native test build, replace `<build-dir>` with its actual directory:

```text
cmake --build <build-dir>
ctest --test-dir <build-dir> -N
ctest --test-dir <build-dir> --output-on-failure --no-tests=error
```

Use a CTest version supporting these options. Compare discovered and executed test names with the intended suite. Keep assertions enabled for assertion-based tests. At baseline, `core` registers its tests as a standalone project; embedded SS4S tests default off. A root CTest run cannot establish coverage of both. Report skips (including return code 127), timeouts and absent suites separately. A skipped required test is outstanding.

## Target matrix

| Target | Hardware-independent evidence | Runtime acceptance |
| --- | --- | --- |
| Windows x64 | M001: verified user-local UCRT64 inputs, compiler target and clean build result or classified failure. Inspect runtime DLL dependencies when linked. | M002: launch outside the tool shell, exercise UI, discovery, input and clean shutdown without a TV or FFmpeg. |
| Linux x64 | M001: record native build and test inventory, actual passes, failures and skips. | M002: exercise desktop UI, networking and input. For headless UI use a validated renderer and virtual display; verify a frame was presented. |
| LG webOS | M001: independently record historical and current SDK results, ARM ABI, IPK contents, manifest and compatibility checks where produced. | Physical LG: install, launch, pair, stream, exercise remote keys, background/resume, hardware decode, overlay, audio sync and resource release. |

Apply [ADR-004](adr/004-steam-and-webos.md). Validate direct interoperability with official Steam, including discovery, pairing, authentication, negotiation, input, Big Picture and game launch where supported. Record host version and display setup. For 4K60 claims measure negotiated, decoded and presented resolution and cadence on the TV, hardware codec, frame drops and end-to-end latency. Desktop results alone cannot meet production acceptance.

Use loopback peers, virtual SDL controllers and mock media services for deterministic checks. Real Steam interoperability needs a host, not necessarily a TV. SDL dummy audio/video can support non-rendering tests; they cannot prove accelerated rendering, audible output or decoder behavior. For fault tests assert observable recovery or clean termination, bounded waits and resource release.

For device results record model, firmware, connection type, peripherals, codec and display mode. Mark unavailable hardware checks pending. Do not equate cross-compilation or package verification with device acceptance.

## Artifact provenance

Attach a machine-readable record to each distributable or CI build artifact: source and dependency identities, build configuration, compiler and SDK versions, runner image identity, workflow revision/run ID, test results, artifact name, size and SHA-256. Keep logs and license/source references with the record. Compare independent clean builds and explain differences before claiming byte reproducibility. Follow [release authorization](../CONTRIBUTING.md) before publication.
