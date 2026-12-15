# Engineering roadmap

Each assignment needs explicit authorization. These exit criteria describe planned work, not completed checks.

| Milestone | Deliverable and evidence |
| --- | --- |
| M001 — Engineering foundation | Establish governance, reproducible upstream builds, verified provisioning, explicit configurations and CI for [supported targets](adr/004-steam-and-webos.md). Record failures and follow-up owners. |
| M002 — Desktop portability | Windows and Linux applications launch, render the UI, handle keyboard, mouse and controllers, exercise networking and handle missing video gracefully. No FFmpeg prerequisite. |
| M003 — Desktop media | Extend SS4S for FFmpeg software decoding and SDL presentation. Validate H.264 first, then HEVC, overlay composition, resize, recovery and distribution obligations. |
| M004 — Deterministic validation | Replay sanitized protocol, media and input fixtures with controlled time. Verify disconnect, loss, reordering, decoder failures and controller hotplug in headless CI. |
| M005 | Modern Steam host and LG webOS compatibility, including direct pairing and game launch. |
| M006 | Bluetooth and USB controller reliability where supported; measure input latency. |
| M007 | Native 3840 × 2160 at 60 FPS with HEVC hardware decoding on physical TVs. |
| M008 | HDR10, 10-bit video and 5.1 surround audio. |
| M009 | Adaptive bitrate, frame pacing and connection/decoder recovery. |
| M010 | AV1 hardware decoding and 4K120 feasibility. |
| M011 | Authorized production release and distribution. |

These are objectives, not verified capabilities. Prioritize reliable modern host/TV compatibility, native 4K60 HEVC, low latency, controller handling, stable pacing, recovery, minimal compression artifacts and seamless resolution negotiation. Secondary goals include HDR10, 10-bit, 5.1, adaptive bitrate, diagnostics, polished TV UI and practical older-TV compatibility. Additional surround formats, advanced display/latency features and M010 are experimental. Judge success on physical LG TVs.

## M001 sequencing

1. **M001.1:** document governance, decisions and validation standards only.
2. **M001.2:** [inventory baseline inputs](NATIVE-INPUTS.md), distinguish published candidates from verified bytes, and design the [lock and experiments](BASELINE-EXPERIMENTS.md) before provisioning.
3. **Subsequent assignments:** provision approved verified inputs, capture unmodified-source build results, then add explicit configurations and CI. Keep historical evidence separate from results after infrastructure changes.

An unmodified Windows build failure is valid M001 evidence when reproducible and classified. It does not satisfy M002. Use the [validation matrix](VALIDATION.md) to distinguish build, runtime and physical-device claims.
