[Home](../../README.md) / [Phase 01](../phases/01.md)

# Offline monitor verification

Tested on Apple silicon with macOS 26.2, Apple Clang 21.0.0, CMake 4.3.2 and Qt 6.9.3. This is an offline engineering milestone. There are no live provider integrations, configuration editor or automated releases.

![The restored six-session monitor with Orbit 7 selected](offline-replay.png)

1. **Left roster** — Orbit and Relay both use ID 7. The two rows retain their own state. Arrow keys change the selected row and its inspector.
2. **Right inspector** — Needs input describes a synthetic request. Replay offers no permission action. The verification row stays unchecked even for the finished session.
3. **Upper right** — Tab and Return replay the built-in [event fixture](../../src/domain/session.cpp). Expected results appear in [core tests](../../tests/core.cpp).
4. **Lower right** — Restored from disk identifies a reopened SQLite projection. The two running outcomes include one disconnected session. The rendered labels show one each of Needs input, Running, Finished, Failed, Stopped and Disconnected.

## Acceptance record

| Cases | Check and observed result |
|---|---|
| A1 | Replaying into a fresh store, replacing the sample and restarting returned the same ordered rows. The controller compared every role across reopen. Duplicate and late events left terminal outcomes intact. Seed 42 exercises 200 duplicate insertions. |
| A2, A23 | The only application action callable on the controller is parameterless replay. Qt rejected path, provider and command arguments. No activation method is exposed. A local instruction file was inert. QML rendered literal markup with plain text. Unknown rules and invalid evaluator IDs were rejected. |
| A15 | The core preset built without Qt. The isolated dependency fixture rejected a Qt link in the domain. The packaged client contains no Qt Quick 3D. |
| A16 | The disposable stale-evidence mutation made the verdict test fail. Both core tests passed after restoration. Reviewed first-party sources for unnecessary comments. |
| A17 | Echo, a third fake with no capabilities, was registered in a test. It exposed no action, resume support or known cost. |
| A18 | Amber and Birch preserved their distinct effective profiles after reopen. An unknown clone started with no active revision. A stale writer failed. SQLite trigger faults rolled back event and revision updates. A version 1 fixture upgraded to version 2. |
| A21, A32 | The production verdict function passed seven named examples and 12,960 two-rule combinations. The tests cover warnings, empty obligations, stale evidence and rule ordering. Scope predicates distinguish docs and code. The live change classifier is later work. |
| A28, A30 | Retry start invalidated the old result. Older success could not erase the newer failure. Conflicting receipts became errors. Missing coverage, untrusted evidence and cyclic mappings failed the domain checks. |

## Measurements

The local ad-hoc signed arm64 bundle was probed with a temporary home and no agent credentials. The probe measures from entry to the event delivered after first frame swap. Resident memory was sampled with ps about 850 ms later. One run per condition in the order below, without purging system caches. This is a fresh profile comparison, not a statistically reliable cold-cache benchmark.

| Window | First frame | Resident KiB | Rows |
|---|---:|---:|---:|
| First launch, empty profile | 645 ms | 123168 | 6 |
| Empty Qt window | 225 ms | 102192 | 0 |
| Reopen | 369 ms | 122784 | 6 |

The local package occupied about 132 MiB. Direct Qt dependencies include Qt Core, GUI, QML, Quick and SQL. The macOS Cocoa and SQLite plugins are present. Qt deployment copied additional QML styles and plugins. The tool skipped ODBC and PostgreSQL plugins. Neither is needed for this sample. Packaging used CMake install, local ad-hoc signing and strict deep signature verification.

## Reproduction

See [build commands](../BUILD.md) and [clean checkout log](clean-build.txt). Local verification passed 2 core, 5 development, 5 address/undefined-behavior and 2 thread-sanitized core tests. The thread-sanitized preset excludes Qt. clang-format, clang-tidy and qmllint completed without diagnostics. The clean environment prompted Qt to select UTF-8. ranlib reported an empty generated meta-object unit for storage, which has no QObject classes. No credentials or Qt binaries are distributed with the source.

Source fingerprint before documentation edits, computed from sorted tracked build, lint, source, tool and test paths using the command below.

```sh
git ls-files | grep -E '^src/|^tests/|^tools/|^CMake|^\.clang' | xargs shasum -a 256 | shasum -a 256
```

Expected SHA-256 of the manifest is `1b6426effd4477bc3566a8a7e6def5785b7806bcd8e98246f61313df2641ec85`.
