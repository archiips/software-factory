# Software Factory engineering decisions
23 December 2026 · Research recommendation · No implementation yet

**Keep the room. Give each task one owner. Make completion independently checkable.** This revises the fixed department workflow suggested after the [SAMS study](SAMS-UI.md). A department can organize the screen without owning a mandatory step in a process.

## What Lauren Tan is arguing

X blocked direct timeline access. I read public reproductions of selected posts through December 22, linked the original posts below, and checked the engineering themes against [Lauren's pstack repository](https://github.com/cursor/plugins/tree/main/pstack). The [early December archive](https://poteto.fyi/en/prompts/), [December 7 reproduction](https://xoutlier.com/u/poteto) and [later timeline mirror](https://nitter.gq/poteto) are secondary sources. This is a sample. Her personal workflow is practitioner evidence, without a controlled comparison.

| Post | Takeaway | Decision for this project |
|---|---|---|
| [Dec 3 · instructions](https://x.com/poteto/status/2128595523787431957) | Audit what agents must read and test whether the prose helps. | Put repeatable constraints in checks. Retain concise rationale, permission boundaries and unusual project conventions. Test any proposed removal with matched tasks. |
| [Dec 6 · centralization](https://x.com/poteto/status/2129382835240710394) and [Dec 7 · concrete techniques](https://x.com/poteto/status/2130046873268334977) | Preserve individual ownership. Improve the code and tools available to each worker. | Chief can suggest an owner, summarize and escalate. A developer can go straight to the task. Keep quality checks in the repository so another agent or a person can run them. |
| [Dec 16 · exploration](https://x.com/poteto/status/2132991639727849748) | Explore sharply different throwaway designs before polishing. | Put three views over identical session data. Test them on finding one blocked task. Keep only what helps. |
| [Dec 17 · metrics](https://x.com/poteto/status/2133398629218210138) | Unusual output can prompt investigation. Counts alone are weak targets. | Investigate unusually fast or slow work alongside scope, defects and rework. Avoid an agent leaderboard. |

One disagreement matters. Lauren personally favors executable specifications over planning. Keep the short discovery and critique loop in your operating rules, especially for irreversible choices. End it with a failing example or a prototype that can settle the uncertainty.

## Engineering choices in order

1. **Small vertical changes.** [DORA's small-batch research](https://dora.dev/capabilities/working-in-small-batches/) supports short feedback cycles. Start with one real session from start to finish. A roster, renderer and orchestration service built separately could all pass tests while disagreeing about the same task.
2. **A shared representation of work.** The current design uses a C++ domain, Qt views and independent Codex and Claude Code adapters. Keep provider IDs scoped to each connection. A finished run can still leave a failing build. Imported history must have no response controls. See the [architecture](docs/ARCHITECTURE.md).
3. **Checks close to the code.** Use types to require a request ID for an actionable approval. Restrict provider imports to adapters. Validate incoming events at runtime. Run formatting, type checks and focused behavior tests locally, then repeat in CI. Add a rule when a repeated failure justifies its maintenance cost.
4. **Independent evidence.** Tie a check result to the revision tested. For a bug, show the failure before the change and the pass after. For UI work, run the interaction and inspect the result. Use a second reviewer for ambiguity, consequential decisions or blind spots. A second opinion cannot establish that a test passed.
5. **Isolation and recovery.** [OpenAI's harness case study](https://openai.com/index/harness-engineering/) describes per-worktree app instances and local diagnostics. Give concurrent writers separate worktrees, ports and test data. Recheck the integrated revision. Keep logs local and omit prompts, secrets and raw transcripts by default. Start with manual external actions.
6. **Escalate testing where failures warrant it.** Replay reordered, duplicate and missing events against the same transition function. Generate event sequences to test invariants. Consider formal modeling only if concurrent approvals or recovery remain hard to reason about. A model proves properties of its assumptions. Integration tests still matter.

## First experiment

Replay the same ten-session scenario in three views. Use an attention-first list, a SAMS-inspired room with a roster, and a project timeline showing dependencies. Vary which session is blocked and rotate view order to limit memorization. Include a stopped session, a disconnected session, an old imported request and exactly one live approval. Ask the operator to identify the live request, inspect the affected change and decide. Use simulated actions first.

Measure time to the correct decision, wrong selections, missed requests and ability to explain what will run. Ask which view the operator wants to leave open. A room might be useful for ambient monitoring even if the list wins for precision. Preserve keyboard access and a reduced-motion view. Do not claim a general result from one operator.

### Release checks for the first live integration

| Scenario | Required behavior |
|---|---|
| Approval arrives twice | One visible request. A second click cannot send a second decision. |
| Connection drops during approval | Show uncertainty. Reconcile with the provider before allowing another action. |
| Agent exits or reports success while tests fail | Show execution outcome and verification result separately. |
| New edit after a passing check | Mark the earlier result as belonging to the previous revision. |
| Restart with historical sessions | Show history without reviving obsolete permissions. |
| Two views show the same bot | Selecting either opens the same project, session and pending request. |

Exercise both initial providers serially against one contract before introducing concurrency. Apply the [comment policy](docs/ENGINEERING.md) to each adapter. Compare manual and automated work on matched tasks, accepted outcomes, time, rework and cost. Keep regression cases for consequential misses.

## Applying the research across repositories

Use [project policies](docs/POLICY.md) to hold the acceptance standard constant when comparing agents. Vary one rule at a time on saved evidence, then test the change on a new task before adopting it. Keep the implementation local and versioned. Prompt-only enforcement cannot establish compliance. A general scripting system adds avoidable execution authority.
