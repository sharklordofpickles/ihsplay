# ADR-003: Preserve the SS4S plugin boundary

**Status:** Accepted for M001.

**Context.** SS4S already separates audio and video drivers and exposes capabilities, player lifetime, frame submission and display changes. A parallel media interface would duplicate those responsibilities across existing webOS and Raspberry Pi paths.

**Decision.** Preserve SS4S. Allow M002 desktop UI, networking and input work without decoded video. In M003 prefer an SS4S video module for FFmpeg, with a narrow handoff to the SDL presentation thread.

**Consequences.** Verify frame ownership, queue limits, teardown, overlay updates and error translation before changing the plugin API. If the interface cannot support those needs, document the specific limitation and seek a new decision. Any dependency edits remain subject to [submodule policy](../DEPENDENCIES.md).
