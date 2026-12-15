# ADR-001: Supported platforms

**Status:** Superseded by [ADR-004](004-steam-and-webos.md) during M001.2. The original decision below is historical.

**Context.** Intermittent access to LG hardware makes a TV-only development loop impractical. Linux alone would not exercise native Windows behavior.

**Decision.** Keep LG webOS as the primary production target. Support Windows x64 as a first-class development target and Linux x64 for development and automated validation. Preserve existing Raspberry Pi support unless a subsequent explicit architectural decision authorizes a change.

**Consequences.** Separate native tests from cross-builds and device checks. A failed desktop baseline is evidence for portability work, not grounds to drop a target. Desktop success cannot certify TV behavior. Use the [target matrix](../VALIDATION.md).
