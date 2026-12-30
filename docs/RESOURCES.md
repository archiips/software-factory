[Home](../README.md) / Resource directory

# Project resources

Reviewed 23 December 2026, with the Claude Code and pstack rows updated 29 December. Recheck version-sensitive interfaces before adopting them. No new packages or agent skills were installed for this plan.

| Question | Starting point | How to use it |
|---|---|---|
| What makes the office readable? | [SAMS](https://samsai.co/) · [Local findings](../SAMS-UI.md) | Study the public rendering and task hierarchy. Desktop internals remain unverified. |
| What should agents learn from? | [Lauren’s pstack](https://github.com/cursor/plugins/tree/main/harness/pstack) · [Talk guide](TALKS.md) | Compare verification techniques with existing skills before adding any. |
| How should we structure small changes? | [DORA](https://dora.dev/capabilities/working-in-small-batches/) · [Engineering research](../ENGINEERING-RESEARCH.md) | Keep each behavior independently demonstrable. |
| How can an agent inspect its work? | [OpenAI engineering case study](https://openai.com/index/harness-engineering/) | Evaluate per-worktree app instances and narrowly scoped diagnostics. |
| How does a session reach the UI? | [Codex App Server](https://developers.openai.com/codex/app-server/) · [Protocol background](https://openai.com/index/unlocking-the-codex-harness/) | Compare the local schema with published lifecycle and approval semantics. |
| How does Claude Code connect? | [Programmatic CLI](https://code.claude.com/docs/en/headless) · [SDK approval callback](https://platform.claude.com/docs/en/agent-sdk/user-input) | Distinguish streamed output from verified permission handling. |
| What does Claude Code's sandbox cover? | [Overview](https://code.claude.com/docs/en/sandboxing) · [Setup](https://code.claude.com/docs/en/sandbox-setup) · [Permission rules](https://code.claude.com/docs/en/permissions) | Shell commands only. File tools need their own deny rules. |
| May the app run Claude Code for someone? | [Legal and compliance](https://code.claude.com/docs/en/legal-and-compliance) | Recheck before sharing the app. Each person signs in through the official program. |
| How can other agents connect? | [Agent Client Protocol](https://agentclientprotocol.com/get-started/introduction) | Trial an optional adapter after native integrations. |
| How should Qt run processes? | [QProcess](https://doc.qt.io/qt-6/qprocess.html) · [Qt Quick Test](https://doc.qt.io/qt-6/qtquicktest-index.html) | Verify asynchronous I/O and user interaction. |
| Can we distribute the office? | [Qt Quick 3D](https://doc.qt.io/qt-6/qtquick3d-index.html) | Commercial or GPLv3. See the [open decision](LICENSING.md). |
| What belongs in comments? | [Our standard](ENGINEERING.md) · [AI Engineer talk](https://www.youtube.com/watch?v=O_zcc6Xl12g&t=489s) | Prefer executable constraints and short necessary rationale. |

## Policy implementation references

Use the [rule catalog and resolution contract](POLICY.md) for defaults, [architecture](ARCHITECTURE.md) for the storage and process boundaries, and [acceptance fixtures](ACCEPTANCE.md) for parity checks. The [talk notes](TALKS.md) explain the motivation. No provider plugin or external policy service is needed for the local design.

## Local inventory

Observed locally during planning: Apple Clang 21.0.0, CMake 4.3.2, Claude Code 2.1.352, Codex CLI 0.178.0 and Graphviz 16.1.2. The [build guide](BUILD.md) pins the project-local Qt kit and analyzer. CLI presence does not establish live authorization.

Compare `claude --help`, `codex app-server --help` and `codex app-server generate-json-schema --help` with the pinned versions during phase 02. Rebuild each diagram with `dot -Tsvg docs/diagrams/system.dot -o docs/diagrams/system.svg`, substituting decision or recovery as needed.
