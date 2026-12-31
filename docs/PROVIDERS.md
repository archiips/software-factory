# Provider conformance

[Phase 02](phases/02.md) uses a local disposable project and one process per run. The test task transforms a random ASCII token. No repository or conversation from the operator is supplied as task input. Local CLI authentication and normal provider usage charges apply. No live calls in CTest.

| Contract | Codex CLI 0.178.0 | Claude Code 2.1.357, 2.1.352 |
|---|---|---|
| Launch | initialize → thread/start → turn/start | restricted print mode, stream-json |
| Project rules | in the turn brief | in the prompt argument |
| Progress | scoped item notifications | system init, assistant messages and tool-use blocks |
| Terminal | matching turn/completed | final result and exit code |
| Failure reason | usage limit and sign-in named, others generic | generic |
| Stop | stop local process, outcome may be unknown | same |
| Decision candidate | one exact disposable marker command | unavailable |
| History and resume | unavailable | unavailable |

## Jobs

The table above covers the small live check. Real jobs are a separate contract, and [phase 05](phases/05.md) makes it equal for both.

| Role | Codex | Claude Code |
|---|---|---|
| Build in a copy | Works | Works |
| Review another bot's work | Works | Works |
| Plan and report as Chief | Works | Works |
| Fence tested with marker files | Works | Works |
| Name a used-up limit | Works | Works |
| Take over from the other | Works | Works |

"Works" means it's tested against a stand-in. Both have also built, reviewed and planned real work. The fence is tested with the real programs, see [5.13](phases/05.md).

## Version pins

This is about the live check. For jobs, the app tests the fence of a new version by itself before using it, and keeps to the last tested one until then. The live check starts the first tested version it finds and refuses to run otherwise. For Claude Code it looks inside `~/.local/share/claude/versions`, so an automatic update does not disable the adapter while a tested version remains installed. For Codex it uses the Homebrew cask path. Provider error text is never displayed or stored. Only recognized reason codes are named.

To accept a new version:

1. Compare `claude --help` for every flag in [trial.cpp](../src/application/trial.cpp), or regenerate the Codex schema with `codex app-server generate-json-schema --out build/schema` and compare ServerRequest and the v2 thread, turn and item schemas.
2. Add the version, run CTest, then run `build/dev/provider_probe` with `claude`, `codex` and `approval`. The approval mode reads `allow` or `deny` from standard input.
3. Record the result with the evidence for that revision.

Sources: [Codex protocol](https://developers.openai.com/codex/app-server/) · [Claude CLI](https://code.claude.com/docs/en/headless). CLI output is separate from the [SDK permission callback](https://platform.claude.com/docs/en/agent-sdk/user-input). The CLI-only path avoids adding a second runtime. A helper would need its own request identity, cancellation and permission tests. Leave it out until a task requires interactive Claude tools.
