# ADR-004: Direct Steam Remote Play on LG webOS

**Status:** Accepted during M001.2. Supersedes [ADR-001](001-supported-platforms.md) and the Pi requirement in [ADR-002](002-native-toolchains.md). Retains [ADR-003](003-preserve-ss4s.md).

**Context.** Intermittent device access makes desktop testing useful, but success means quality, reliability and usability on physical LG televisions.

**Decision.** IHSplay is an unofficial, standalone third-party Steam Link application, not a Valve product. Connect directly to the official Steam desktop client using Steam Remote Play. Preserve and improve ihslib discovery, pairing, authentication, negotiation and input forwarding, official host compatibility, and Big Picture and game launch integration where supported. Preserve and extend SS4S. No replacement protocol. Normal use must not require Sunshine, Moonlight, a custom host program or other middleware. Prefer automatic resolution negotiation over manual virtual displays wherever Steam and the host OS allow.

LG webOS is the primary production and end-user target. Windows x64 is first-class for native development and interactive testing. Linux x64 is for development, compilation and automated validation. Neither desktop is a separate consumer product with its own parity or distribution commitment. Prefer verified ABI-compatible genuine SDL2; SDL2-compat over SDL3 is experimental and must never be substituted silently.

**Consequences.** Raspberry Pi, original Steam Link hardware and other inherited platforms are unsupported. Exclude them from acquisition, fixes, experiments, required CI and acceptance. Historical research and inherited workflows confer no support obligation. Preserve inherited source until separately authorized for removal. Fundamental changes to this identity or supported platforms require explicit authorization.
