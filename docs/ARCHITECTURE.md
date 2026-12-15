# Architecture

The [product contract](adr/004-steam-and-webos.md) is a direct Steam Remote Play session between an unofficial standalone LG TV client and official desktop Steam. Desktop builds exercise this same client.

The application coordinates host selection, streaming and presentation. The protocol library and media drivers have different lifetimes: a host may remain listed after its stream closes.

| Boundary | Responsibility |
| --- | --- |
| [Main loop](../app/main.c) and [display](../app/lvgl/display.c) | Pump SDL events, run LVGL and present the UI through the SDL renderer. |
| [Host manager](../app/backend/host_manager.c) | Adapt IHSlib discovery, authorization and stream requests to application events. |
| [Stream manager](../app/backend/stream/stream_manager.c) | Bind session callbacks, route input between the UI and session, and coordinate teardown. |
| [Input manager](../app/backend/input_manager.c) | Own open SDL controllers and expose them to the IHSlib HID provider. |
| `core` (IHSlib) | Handle protocol messages, transport, session channels and frame assembly. Platform implementations live under `core/src/platforms`. |
| [Stream media](../app/backend/stream/stream_media.c) | Decode Opus to PCM, forward encoded H.264/HEVC and keyframe flags to SS4S, and report size and overlay changes. |
| `third_party/ss4s` | Select audio and video modules, expose capabilities and manage player and driver lifetimes. |
| [Application platform selection](../app/platform/CMakeLists.txt) | Select common or webOS initialization, navigation policy and client information. |

The existing SDL SS4S module provides audio. The optional dummy module accepts data without decoding video. Neither proves desktop video playback. The LVGL display currently requests an accelerated renderer, so a headless driver alone does not establish UI coverage.

Keep platform services behind the existing application hooks, sockets behind IHSlib and hardware media APIs inside SS4S modules. Translate platform events to shared behavior at those boundaries. A future desktop decoder must coordinate presentation with the main loop, including video frames arriving while LVGL has nothing to redraw.

## Accepted architectural decision records

1. [ADR-001: Original platforms (superseded)](adr/001-supported-platforms.md)
2. [ADR-002: Native toolchains (scope amended)](adr/002-native-toolchains.md)
3. [ADR-003: Preserve SS4S](adr/003-preserve-ss4s.md)
4. [ADR-004: Product identity and current platforms](adr/004-steam-and-webos.md)

For a changed decision, add a new record with context, alternatives, consequences and approval, and link the superseded record in both directions.
