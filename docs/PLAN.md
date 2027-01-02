[Home](../README.md) / Delivery plan

# From a wish to a merged change

You say what you want. Bots build it, test it like a user would, and open a pull request. Once a project has earned it, they merge it too. Every step works the same with Codex and Claude Code.

The app is C++23, Qt 6, QML and SQLite, with a [policy engine per project](POLICY.md). Follow the [engineering standard](ENGINEERING.md) on every change.

## Where we are

Revised 30 December 2026.

| Works today | Missing |
|---|---|
| Chief turns a wish into jobs, and you approve the plan | Nothing suggests work on its own |
| Bots work side by side in separate copies, and one provider can take over from the other | |
| A different bot reviews the change, the app runs the project's tests, and a tester tries it like a user | Mac and phone apps can't be tried yet |
| When you correct the same thing twice, the app reminds every bot and can turn it into a check | |
| The app opens a pull request, says what deserves a careful look, merges a safe one when you press the button, can undo it, and learns from what you change before merging | The app can't merge by itself |

Codex and Claude Code have both done, reviewed and tested real jobs in throwaway projects. One job has gone the whole way on a private test repository on GitHub, from task to merged pull request, in about two minutes.

## Roadmap

| Phase | Needs | What you can do after it |
|---|---|---|
| [01 · Foundation](phases/01.md) | | Done |
| [02 · Agent adapters](phases/02.md) | 01 | Done |
| [03 · Interface trials](phases/03.md) | 02 | Mostly done. Small leftovers. |
| [04 · Original office](phases/04.md) | 03 | Mostly done. Reviews left. |
| [05 · One team, two providers](phases/05.md) | 02, 03 | Done. Give a project Codex, Claude Code or both |
| [06 · Projects that prove themselves](phases/06.md) | 05 | Done. See each change tested in the running project, with pictures |
| [07 · Lessons that stick](phases/07.md) | 06 | Done. Correct a mistake twice at most |
| [08 · Merging on earned trust](phases/08.md) | 06, 07 | Done. Let the app merge safe work, with an Undo |
| [09 · Local beta](phases/09.md) | 05 to 08 | **Now.** Install it like any other app. Comes with the [new layout](LAYOUT.md) |
| [10 · Supervised routines](phases/10.md) | 09 | Let one job run on a schedule |

The leftovers in 03 and 04 don't block 05. Finish them before 09.

```mermaid
flowchart LR
    W[Your wish] --> S[Chief says it back] --> P[You approve the plan]
    P --> B[Bots build it] --> T[Tester runs it] --> R[Another bot reviews it]
    R --> G[Pull request]
    G --> Y[You merge]
    G -.->|trusted project, safe change| A[App merges]
    Y --> M[Your Mac catches up]
    A --> M
    R -.->|sent back| B
    M -.->|a mistake got through| L[Lesson becomes a check]
    L -.-> P
```

## Rules for both providers

1. **One job, one answer.** Both get the same task and reply in the same format. Only the piece that starts the provider's program knows which one it is.
2. **The app does the deciding and the acting.** Bots return work and answers. The app runs tests, drives the browser, pushes and merges. That keeps results comparable and gives neither provider extra power.
3. **One set of tests.** A feature isn't finished until the same tests pass for both. If one can't do something, the app says so.
4. **Shared knowledge lives in the project.** The guide in phase 06 is plain files that both providers receive in the task. It doesn't depend on `AGENTS.md`, `CLAUDE.md` or either provider's skills.
5. **No other providers for now.** The app stays open to more, but we won't build a third until these two are equal.

## What we took from Lauren Tan

Her [pstack](https://github.com/cursor/plugins/tree/main/harness/pstack) files are MIT licensed. We use the ideas and write our own version. Sources and dates are in the [talk notes](TALKS.md).

| Her idea | Where it goes |
|---|---|
| Have the agent restate the request first | 5.20 |
| A verifier that didn't write the code, from a different company | 5.17, 6.7 |
| A project skill that starts and drives the app, with a map of its features | 6.1 to 6.4 |
| Freeze repeated steps into a tool | 6.5, 6.6 |
| Prove the one fact a change is safe because of | 6.8 |
| Turn a repeated correction into structure, a type, a lint or a test | Phase 07 |
| Widen trust in steps, and tie each verdict to an exact change | Phase 08 |

### Two providers: hers and ours

pstack does not officially support Codex. It is written for Cursor, and a script generates the Claude Code copy. A small table translates the names, a step Claude Code can't do is skipped with a note, and her build fails if the copy is out of date. [Requests](https://github.com/cursor/plugins/issues/734) and pull requests for Codex were still open on 29 December 2026. She mixes models from different companies inside Cursor, and her judge always comes from another company than the main model.

| What works for her | What we do |
|---|---|
| One source, translated for each tool | One shared task, plus a small piece per provider (5.11) |
| The build fails when a copy is out of date | One contract test for both (5.14) |
| Say when a step was skipped | Show what a provider can't do, never hide it (5.14) |
| A usual model for each role | Suggested defaults per role that Chief starts from (5.16) |
| The judge comes from another company | The reviewer uses the other provider when allowed (5.17) |
| A note that lets a new agent carry on | The app writes the takeover note from facts (5.18) |

The difference is that her agents follow written instructions, so each tool needs a translation. Here the app does the steps itself, so there is less to translate.

We left out her routing command, the full principle list and large groups of agents. They suit a person steering agents by chat. Here Chief already routes the work, and she warns that too many skills crowd each other out.

Her team reports about 0.5% of pull requests undone. That is their number on their codebase, not a target or a promise for ours.

## How to run a phase

1. Write a failing example first. Record the provider versions and the Mac.
2. Build one visible change at a time: the test, the behavior and what the user sees.
3. Run it with the stand-ins for both providers. Real runs use the owner's allowance, so ask first.
4. Record the commit, commands, results and open problems. A new commit makes earlier results out of date.
5. Show the owner at the end of each phase. Taste, permissions and unclear results stay with a person.

## Decisions

| Question | Answer | Why |
|---|---|---|
| Who controls the fence around tests? | The app | Neither provider's fence covers the project's own server or browser. [What we tried](phases/06.md#what-we-already-tried) |
| Who drives the browser? | The app, from steps a bot suggests | Same behavior for both, repeatable, and bots need no network |
| Where does the project guide live? | In the project, added by a pull request | You review it like any other change |
| Can text in a project start a command? | No. You approve each command once | A changed command needs approval again |
| Who decides that a change is risky? | The app, from fixed rules | A bot can raise the risk but never lower it |

## What could change the plan

- **Claude Code's fence leaks.** Its sandbox covers shell commands only, so file tools need separate rules. If the tests in 5.13 fail, Claude Code can plan and review but not build until that is fixed.
- **Apple removes `sandbox-exec`.** It is marked deprecated but still works on macOS 26. The replacement would be a virtual machine per test run.
- **Checking costs too much.** Lauren's talk puts it at about 70% of daily tokens. Start with one tester and three rounds, then measure.
- **Provider terms.** People must sign in through the provider's own program. Review [Anthropic's rules](https://code.claude.com/docs/en/legal-and-compliance) and OpenAI's before sharing the app in phase 09.
- **The office gets in the way.** Keep it as an optional view.

[Architecture](ARCHITECTURE.md) · [Test matrix](ACCEPTANCE.md) · [Providers](PROVIDERS.md) · [Research](TALKS.md)
