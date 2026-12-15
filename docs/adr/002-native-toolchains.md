# ADR-002: Prefer user-local MinGW-w64 UCRT64

**Status:** Accepted for M001, except that [ADR-004](004-steam-and-webos.md) supersedes the Pi sysroot requirement below and clarifies SDL selection. Exact package locks pending verification.

**Context.** The project uses C11, pkg-config and Unix-oriented dependencies. Shared Windows hosts cannot require machine-wide compiler or SDK installation. Upstream webOS downloads and host tools change independently of the source.

**Decision.** Prefer portable MinGW-w64 UCRT64 for native Windows x64, with CMake and Ninja, pinned UCRT64 packages and explicit tool paths. Defer MSVC: its usual SDK provisioning and additional portability work do not fit the initial baseline. Keep Linux native and run ARM cross-builds on Linux. Evaluate historical and current webOS SDKs independently. Retain the Pi sysroot as a separate input.

**Consequences.** Verify complete dependency sets using the [dependency policy](../DEPENDENCIES.md). Avoid mixed CRTs, ambient PATH dependencies and rolling package upgrades. Compare the webOS archive name, layout, relocation, compiler triple and packaging results for each SDK. A historical candidate is not a proven working baseline until reproduced.
