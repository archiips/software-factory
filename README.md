# Software Factory
A C++23 and Qt 6 desktop workspace for supervising coding agents on Mac. Phase 01 is an offline session monitor. It replays synthetic events and restores the last projection from SQLite. Live Codex and Claude Code support is planned for Phase 02.

[Build and run](docs/BUILD.md) · [Verification evidence](docs/evidence/PHASE01.md) · [Roadmap](docs/PLAN.md)

![Offline monitor displaying six synthetic sessions](docs/evidence/offline-replay.png)

Use the arrow keys to inspect a session. Tab to Replay sample and press Return to run the fixture again. No provider credentials are needed.

| If you want to… | Read |
|---|---|
| Understand the product and its limits | [About](docs/ABOUT.md) |
| Configure rules for a managed project | [Engineering policy engine](docs/POLICY.md) |
| Check the proposed verdict rules offline | [C++23 verdict tests](tests/verdict.cpp) |
| Develop Software Factory itself | [Engineering standard](docs/ENGINEERING.md) |
| Review the first milestone | [01 · Foundation](docs/phases/01.md) |
| Follow all seven phases | [Plan and dependencies](docs/PLAN.md) |
| Trace an event, approval or crash | [Architecture and four diagrams](docs/ARCHITECTURE.md) |
| Evaluate the working product | [Acceptance scenarios](docs/ACCEPTANCE.md) |
| Learn from Lauren Tan | [Talk notes and timestamped links](docs/TALKS.md) |
| Find original sources and tools | [Resources](docs/RESOURCES.md) |
| Revisit the original research | [SAMS UI](SAMS-UI.md) · [Engineering practices](ENGINEERING-RESEARCH.md) |

These documents describe proposed behavior. Mark phase tasks complete only against a tested revision. Keep evidence with that revision and update the decision in the owning document when the design changes.
