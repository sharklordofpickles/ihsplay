# Engineering standards

## Native C and ownership

- Use C11 for shared application code. Follow nearby naming and formatting. Keep private helpers `static`, public headers self-contained and compiler extensions isolated. Use fixed-width integers for wire fields and `size_t` for sizes. Validate lengths, offsets, multiplication and conversions before accessing buffers. Decode wire byte order explicitly.
- State whether each pointer is borrowed, transferred or retained, who releases it, and when it expires. Treat callback buffers as borrowed for the call unless the API guarantees otherwise. Copy or take an explicit reference before queueing. Pair each allocation, handle, subscription and library object with its matching release API.
- Initialize handles to safe values. Check fallible calls, including event enqueue and thread creation. Preserve the first failure and unwind acquired resources in reverse order, including partially initialized objects. Define cleanup for rejected or cancelled work. Never convert a negative decoder result into an unsigned byte count.
- Translate return values at subsystem boundaries. Distinguish retry, lost frame, unavailable capability and fatal failure. Log the failing operation and useful error context without credentials or payload dumps. Reserve assertions for internal invariants; handle malformed network input and device removal at runtime. Never put required side effects inside `assert`.

## Concurrency and portability

Keep LVGL and SDL rendering on the main thread. Document the owner thread or synchronization rule for mutable state, lock order and callback re-entry. Use bounded queues with an explicit overflow policy. Do not hold a lock across an external callback, blocking I/O or worker join. Wait on predicates and account for cancellation.

On shutdown stop accepting new work, cancel timers and wake blocked workers, join them, drain or invalidate queued callbacks, then free shared state. Ensure late events cannot reach a replacement session. Test repeated start/stop and teardown during connection.

Keep OS headers, vendor APIs and conditional compilation at the [platform boundaries](ARCHITECTURE.md). Select implementations in CMake where practical. Avoid assuming POSIX sockets, Unix paths or equal widths for pointers and `long`. Keep desktop-only dependencies out of the TV build.

## Diagnostics and regression prevention

For first-party changes, target `-Wall -Wextra` on GCC/Clang and `/W4` where MSVC is evaluated. Record baseline warnings separately; resolve new diagnostics or justify narrow suppressions. Avoid global warning overrides for vendor code. Where available, use static analysis on changed translation units with the actual build flags, and separate Linux ASan/UBSan and thread-sanitizer runs for lifetime and concurrency changes. Record tool versions and unavailable checks.

For a defect, capture the smallest failing case and verify the fix with a regression test at the affected boundary. Include error paths and cleanup. Prefer controlled time and deterministic inputs over sleeps. See [validation](VALIDATION.md) for what each test can establish.

## Performance evidence

Compare identical hardware, power mode, build flags, host, codec, bitrate, resolution, frame rate and network conditions. Record warm-up, sample duration and repeat count. Use monotonic timestamps at receive, assembly, decode and presentation; report median and p95 latency, dropped frames, queue depth, CPU and peak memory against a named baseline. Account for instrumentation overhead. Report inter-machine timing only with a documented synchronization method. Desktop decode timing cannot establish TV input-to-display latency.
