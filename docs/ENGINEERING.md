[Home](../README.md) / Engineering standard

# C++ and Qt engineering rules

Apply these rules to new first-party C++, QML and build logic. The design follows [Lauren Tan’s talk at 08:09](https://www.youtube.com/watch?v=O_zcc6Xl12g&t=489s) and [Syntax’s transcript](https://syntax.fm/show/1064/stop-writing-markdown-for-your-ai/transcript). Her team’s “99%” describes a comment policy. It does not measure how frequently agents benefit from comments.

## Whose code these rules cover

This document guides the team building the app. The [project policy engine](POLICY.md) applies a configurable subset to work managed through it. The minimal-comment rule starts as guidance. A project can require a human review or disable the advice. Keep provider-specific prompts out of policy definitions. Never use a comment percentage as a release condition.

## Default to no comments

Before writing an explanation, identify the first mechanism that can carry the information.

| What someone wants to say | What to implement | How to check |
|---|---|---|
| A decision can be sent only once | Move-only claim token issued by a conditional SQLite update, scoped to the live adapter instance | Race two callers, fail persistence and interrupt after claiming |
| The GUI must stay responsive | Async process signals, bounded batches and a GUI-thread model | Flood a fake provider and verify input still works |
| A provider cannot resume | Omit the resume capability and reject the operation in the service | Test both hidden UI controls and direct requests |
| Models never access process handles | Private target dependencies and a narrow view model | A forbidden dependency must fail the boundary check |
| This function parses a request | Name the function and give the result a domain type | Remove a redundant narration and read the call site |

Delete commented-out code, running histories, TODO essays and comments that excuse workarounds. Put unresolved work in the owning phase. Keep required license notices. For irreducible safety rationale, external contracts, compiler suppressions or platform defects, retain the shortest reason and link to the specification, issue or local decision where possible. Attach a regression test and a removal condition to a workaround. Keep mandatory project comments. Exclude generated and vendored files from this policy.

Review changed comments in the diff. Prove mechanical constraints with tests and build checks. Do not enforce a percentage, reject every comment token or let a URL substitute for a real reason. Keep product intent, alternatives and recovery instructions in these human-facing documents.

## Build and review loop

1. Use CMake targets to express dependency direction. Compile the domain without Qt or provider headers. Prefer ownership by value, RAII and explicit lifetimes. Avoid mixing QObject parent ownership with independent owning pointers.
2. Use a single supported C++23 toolchain profile, initially Apple Clang. Probe required library features. Record any missing feature before selecting a substitute. Pin the tested Qt minor version and exact kit in the build instructions.
3. Establish actual presets for build, CTest, formatting, clang-tidy and qmllint. Use Qt Test and Qt Quick Test first. Add another test framework only for a demonstrated gap. Run address and undefined-behavior sanitizers on supported targets. Run thread checks in a separate compatible build.
4. When a recurring correction appears, reproduce it, add a failing check, fix the smallest cause and demonstrate the check catches a deliberate regression in a disposable copy. Preserve the minimal synthetic trace.
5. Send a reviewer the claimed change, tested revision and evidence. For UI behavior include a repeatable interaction and a visible result. For protocol changes include affected capabilities and a replay. Use human review for taste, trust or unclear requirements.

These are acceptance requirements for phase 01 and later changes. See the [build and verification commands](BUILD.md).
