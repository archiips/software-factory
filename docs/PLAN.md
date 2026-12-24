[Home](../README.md) / Delivery plan

# From one trustworthy session to a working office

The architecture is C++23, Qt 6, QML, SQLite, a [per-project engineering policy engine](POLICY.md) and provider adapters. Follow the [engineering standard](ENGINEERING.md) from the first change. Start on one Apple silicon Mac. Estimate delivery after measuring build, packaging and both integration spikes.

| Phase and task sheet | Depends on | What becomes usable |
|---|---|---|
| [01 · Foundation](phases/01.md) | None | Offline replay, profile resolution and project isolation |
| [02 · Agent adapters](phases/02.md) | 01 | Serial Codex and Claude Code sessions, pinned guidance, decision recovery and basic evidence checks |
| [03 · Interface trials](phases/03.md) | 02 for final testing | First configurable release with policy editor, previews and interface trials |
| [04 · Original office](phases/04.md) | 03 | Office with accessible policy badges and shared inspector |
| [05 · Parallel ownership](phases/05.md) | 02 and 03 | Concurrent ownership, Chief and policy-safe handoffs |
| [06 · Verification and release](phases/06.md) | 05 and either 04 or a documented 2D fallback | Local beta with current-policy release checks and rollback |
| [07 · Supervised routines](phases/07.md) | 06 and a proven manual task | Opt-in routine that stops on policy drift |

Phases 04 and 05 can proceed independently after the interface contract stabilizes. Use separate worktrees. Require both initial providers to pass the live baseline before claiming dual-provider support. A partial build may be used internally with explicit limitations. A failed approval safety check blocks release.

## Policy delivery and release boundaries

Keep the engine in the C++ domain as a deterministic evaluator. An external service would introduce deployment and privacy costs for a single operator. Agent instructions alone cannot demonstrate a result. Use the app service to gather evidence separately and retain the existing permission checks.

Phase 01 uses two synthetic projects and an in-memory evidence catalog backed by saved policy snapshots. Phase 02 exercises the same behavior with one authorized project at a time. Phase 03 adds project selection and editing across multiple saved projects. Phase 05 introduces simultaneous writers. The full beta must support the eight rule definitions, including honest unavailable states for optional tools. Custom proof tools and mutation runners are integrations, not planned in-house implementations.

Before accepting a policy change, demonstrate preview, version isolation, reset and recovery. A cross-project leak, fabricated pass or permission escalation stops release. Disable affected managed runs and preserve read-only history until the regression is reproduced and fixed.

Use the [verdict cases](../tests/verdict.cpp) in CTest to protect the policy decision table. Distinguish evaluator correctness from the integration work that establishes trustworthy evidence. Before the first configurable release, demonstrate a project with no automated runner, a failed retry and an active-policy change during verification.

## How to run a phase

1. Read its acceptance cases and write a concrete failure example before implementation. Establish a baseline on the same hardware and provider version.
2. Deliver one vertical change per review. Include the fixture, behavior check, implementation and visible consequence. Run the focused check first and the shared suite before integration.
3. Record the exact revision, commands, results, screenshots or redacted replay, unresolved issues and rollback point. Recheck after integration. A changed revision invalidates the earlier green badge.
4. Review scope with the operator at each release milestone. Keep human judgment for product taste, permissions and ambiguous results. Move repeated mechanical corrections into tests or types.

## Decisions that may change the plan

- **Protocol instability.** The installed Codex CLI labels App Server experimental. Freeze a tested schema and degrade to observation when capabilities are missing. Do not synthesize decisions through terminal input.
- **Experience.** If the room slows triage, keep it as an optional overview. If graphics are expensive, reduce idle rendering before dropping accessibility or accuracy.
- **Capability differences.** A provider lacking in-app approval may use a verified provider-native path or remain observation-only. If it cannot safely finish a baseline task, keep its integration experimental.
- **Distribution.** [Qt Quick 3D](https://doc.qt.io/qt-6/qtquick3d-index.html) lists commercial or GPLv3 licensing. Record the intended distribution model and review all selected modules before linking the room. Keep the 2D client independently buildable. If unresolved, deliver a 2D overview and defer the 3D milestone.
- **Privacy.** If recovery would require storing sensitive payloads, accept an unresolved state and require reconnection. No raw transcript archive by default.

[Architecture](ARCHITECTURE.md) · [Test matrix](ACCEPTANCE.md) · [Research](TALKS.md)
