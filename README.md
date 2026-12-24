# Software Factory
A C++23 and Qt 6 desktop workspace for supervising coding agents on Mac. The session monitor replays synthetic events and restores the last projection from SQLite. It shows them as a searchable list, a timeline, or an office with a desk for each session. The Live checks screen runs one harmless task through a signed-in Codex or Claude Code CLI.

[Build and run](docs/BUILD.md) · Evidence for [Phase 01](docs/evidence/PHASE01.md) and [Phase 02](docs/evidence/PHASE02.md) · [Roadmap](docs/PLAN.md)

![Session monitor with one sample session raising its hand](docs/evidence/sessions.png)
![Office view with one bot raising its hand](docs/evidence/office.png)

Use the arrow keys to inspect a session. In the list, press / or ⌘F to search, ← → to change project, N to jump to the next session that needs you, and Esc to clear the filters. Tab to Replay sample and press Return to run the fixture again. Replay needs no provider credentials. Live checks use your CLI sign-in and count toward provider usage.

| If you want to… | Read |
|---|---|
| Understand the product and its limits | [About](docs/ABOUT.md) |
| Configure rules for a managed project | [Engineering policy engine](docs/POLICY.md) |
| Check the proposed verdict rules offline | [C++23 verdict tests](tests/verdict.cpp) |
| Develop Software Factory itself | [Engineering standard](docs/ENGINEERING.md) |
| Review the first milestone | [01 · Foundation](docs/phases/01.md) |
| Check supported CLI versions | [Provider conformance](docs/PROVIDERS.md) |
| Follow all seven phases | [Plan and dependencies](docs/PLAN.md) |
| Trace an event, approval or crash | [Architecture and four diagrams](docs/ARCHITECTURE.md) |
| Evaluate the working product | [Acceptance scenarios](docs/ACCEPTANCE.md) |
| Learn from Lauren Tan | [Talk notes and timestamped links](docs/TALKS.md) |
| Find original sources and tools | [Resources](docs/RESOURCES.md) |
| Revisit the original research | [SAMS UI](SAMS-UI.md) · [Engineering practices](ENGINEERING-RESEARCH.md) |

These documents describe proposed behavior. Mark phase tasks complete only against a tested revision. Keep evidence with that revision and update the decision in the owning document when the design changes.

## License

Software Factory is free software under the [GNU General Public License, version 3](LICENSE). Mali uses the [SIL Open Font License](assets/fonts/mali/OFL.txt). See [Licensing](docs/LICENSING.md) for Qt and fonts.
