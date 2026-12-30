[Home](../README.md) / [Architecture](ARCHITECTURE.md) / Product specification

# Engineering policy engine

**Purpose** · Give each project a predictable definition of verified work across agents. The policy belongs to the project, independent of the bot, model and provider. The Rules tab edits and saves these rules. Sample tasks show the verdict these rules produce. Jobs done by practice bots and by Codex are checked against them [automatically](ARCHITECTURE.md#rules-that-check-themselves). Claude Code joins in [phase 05](phases/05.md). [Engineering standards](ENGINEERING.md) govern development of Software Factory itself.

## First project setup

Start on a summary card showing the project, applicable defaults, missing checks and what would prevent verification. Offer **Use defaults**, **Customize** and **Keep read-only**. Detect candidate test commands without running them. The operator must select and authorize a binding. Untrusted repository text never becomes an executable instruction by discovery.

A new project with no automated runner can bind a manual behavior checklist. Require explicit steps, expected outcomes and attributed observations for the exact change. Label that evidence **Manual**. A general “looks good” cannot satisfy it. Alternatively the operator can deliberately change tests to Warn with a recorded reason. Do not downgrade on their behalf. Acceptance evidence uses a built-in criterion tracker. Empty criteria stay Pending. These options avoid requiring a completed build system before asking an agent to create one.

Keep advanced controls collapsed. Show one primary next step on the task card, such as **Bind a test**, **Request independent review** or **Recheck changed files**. The inspector lists every reason, evidence source and responsible actor. Show what passed automatically, what a human attested and what was never checked.

## What the operator sees

Open **Project → Engineering policies**. The header names the project, canonical folder and active revision. Each row shows its effective mode, inherited or overridden source, evidence requirement and evaluator availability. Filter to overrides or unresolved checks. Inspect the exact agent guidance and planned checks before running anything.

1. Choose a rule and select **Inherit**, **Off**, **Guide**, **Warn** or **Require**. Inherit removes the override. It is never a final mode.
2. For Warn or Require, choose a compatible check or human review from the trusted catalog. Show the check scope, expected artifact and missing prerequisites. An unbound warning may remain active with an explicit coverage warning. An unbound requirement cannot be activated.
3. Preview the before-and-after result against a synthetic example or redacted past evidence. Preview never invokes a provider, executes code or changes the original verdict.
4. Confirm the diff. Weakening a requirement needs an explicit reason. Save atomically against the revision shown when editing. On an edit conflict, reload and compare. Cancel leaves the current version intact.
5. Reset one rule or all overrides to the pinned defaults. Restore an earlier version by creating a new revision. The history shows author, time, reason, affected rules and previous revision. Offer keyboard controls and textual status throughout.

## Modes and initial defaults

| Rule | Default | What it means |
|---|---|---|
| Minimal comments | Guide | Ask for clear names and executable constraints. Preserve legal notices, required API docs and essential rationale. A stricter project can require human diff review. Never count comments as a quality score. |
| Root-cause fixes | Guide | For bug fixes request a reproduction, the failed assumption and a regression case. A reviewer can judge the causal claim. |
| Behavioral tests | Require | For code changes bind a project-approved behavior check to the exact change. A manual checklist requires explicit binding at setup. |
| Architecture boundaries | Warn | Report violations from a configured dependency check. Flag unavailable coverage explicitly. |
| Evidence before completion | Require | Require current evidence for the declared acceptance criteria. A narrative from an agent cannot certify itself. |
| Mutation testing | Off | Opt in for selected modules with a configured mutation check and project-specific threshold. |
| Formal verification | Off | Bind an explicit property, model version and checker. Report the scope of the result. |
| Independent review | Off | Require a verified reviewer who did not own or contribute to the change, including before a handoff. An unverifiable identity cannot satisfy the rule. |

**Guide** supplies instructions and records delivery status. **Warn** displays failing or missing evidence without blocking the verdict. **Require** blocks verification on failed, missing, stale, unsupported or errored evidence. **Off** removes the rule from new evaluations. A rule can only be made checkable by attaching a supported evaluator. An agent receiving text is never proof that it complied.

These defaults are a proposed starting point. Profiles apply to code, bug fixes, documentation and read-only work through explicit scope predicates. A documentation-only change may use a link check for acceptance evidence. If actual changed paths exceed the declared scope, require reclassification and re-evaluation. Unknown scope cannot exclude a required rule.

## One engine, two projects

| Situation | Amber · C++ library | Birch · prototype |
|---|---|---|
| Overrides | Require dependency boundaries and independent review | Behavioral tests warn, independent review off |
| Completed run | Tests, boundaries and acceptance passed, reviewer missing | Manual acceptance evidence current, boundaries passed, behavioral runner missing |
| Display | Finished · Pending review | Finished · Verified with warning |
| Next step | Obtain review for this revision | Open the missing test coverage warning |

Switch the agents between projects and these outcomes must remain the same for equivalent evidence. The illustrative project names are local fixtures.

## Resolution and lifecycle

1. **Resolve.** Use a versioned built-in default profile plus local overrides keyed by stable project ID. New projects pin the current defaults. Updating defaults requires a per-project diff and confirmation. No global live edits, implicit directory inheritance or provider overrides. Linked worktrees share the project ID after explicit registration. A new clone starts separately.
2. **Validate.** Reject unknown modes, conflicting IDs, missing required bindings and unsupported schema versions. Preserve the last valid revision. With no valid policy, show setup required and prevent managed dispatch. A known binding temporarily missing its tool is an unavailable check, never a pass.
3. **Pin.** Persist an immutable resolved snapshot before dispatch. Include schema, defaults version, project revision, rule IDs, modes, scope, evaluator versions and acceptance criteria. Bind the task and every child run to the snapshot. A handoff within the same task preserves it. A different project requires a new task and policy.
4. **Deliver.** Produce a concise brief for applicable rules, independent of provider syntax. Send only through a tested adapter channel. Record delivered, unsupported or failed separately from check outcomes. Show unavailable guidance and require explicit operator acknowledgement before starting without it. Unattended starts cannot acknowledge it.
5. **Evaluate.** Match evidence to project, task, snapshot, tested revision, dirty changes, check version and scope. Include tracked, staged and relevant untracked changes. Invalidate on change. Use stable IDs to avoid duplicate evidence and keep unrelated projects isolated. Record why each rule passed, failed, was excluded or lacks evidence.
6. **Explain.** Show run outcome and policy verdict separately. A failed requirement for the current assessment means Blocked. Missing, stale, unsupported or errored required evidence means Pending unless another requirement already failed. Both outrank warnings. Only a successful run with all applicable requirements satisfied and current supporting evidence can display Verified. Append “with warnings” when needed. For a completed run with valid scope and no applicable requirements, show Finished · Unverified. An empty set cannot certify work.
7. **Revisit.** Changes apply to new tasks. An old task retains its original verdict and shows “Earlier policy” when the active revision differs. A current-policy release check must evaluate the integrated change under the active version. Re-evaluation creates a new assessment, preserves history and never silently reruns tools.

## What counts as current evidence

**Scope first.** Classify the actual change against the declared task. Include created, modified, renamed and deleted paths, staged and unstaged edits, relevant untracked inputs and changes to check definitions. Unclassified paths, unavailable baseline or a scope expansion invalidate the current assessment. Show Pending until scope is resolved. Never let a guessed “docs only” label skip a code check. A confirmed expansion starts a successor task with a new snapshot and a link to the original.

**One result per obligation.** Expand each applicable rule into named obligations by criterion, module or property. Require every assigned obligation to pass. Use only explicit, recorded scope exclusions. A skipped check, an empty test discovery result or zero listed acceptance criteria yields missing evidence. A trusted result may support multiple criteria only through an explicit mapping. Evidence-before-completion checks those mappings, never its own verdict. Reject circular dependencies and ambiguous duplicate bindings during activation.

**Attempt order.** Allocate a monotonic attempt number before execution, scoped to the assessment and obligation. Starting a retry immediately makes the prior result historical. A late event from an older attempt cannot replace the latest result. Deduplicate identical receipts. Conflicting terminal receipts for the same attempt produce an error and require investigation. Keep all prior failures visible. A failing test is a failure. A runner crash is an error. Both prevent verification of a requirement.

**Evidence origin.** Accept machine results only from registered check invocations. A reviewing bot's answer counts only for a rule set to use one, and is read as untrusted data. Agent summaries, arbitrary logs and delivery receipts cannot serve as trusted results. Capture the evaluator version, configuration, baseline and candidate fingerprints. Recheck before publishing. If an agent edits its own acceptance checks, require operator review of the changed definition and a fresh assessment. A changed checkout cannot inherit a prior green badge.

**Review identity.** Record owners and contributors throughout the task. A renamed bot, a new session or a different model does not prove independence. Check the reviewer's stable identity against the contributor history at assessment time. Unresolved identity keeps review Pending. Reviewers may answer that they are unsure, which also stays Pending until the operator decides. Explicit rejection blocks it. A solo operator may choose a different policy for future work, but cannot self-certify independent review of their own contribution.

## Verdict order

Apply the first matching row below to a single assessment. Keep the execution result, policy verdict and warnings in separate fields. A warning persists alongside any verdict. Guidance delivery issues have their own indicator.

| Order | Condition | Verdict and next action |
|---|---|---|
| 1 | Snapshot, scope or candidate cannot be matched | Pending · resolve identity or reassess |
| 2 | Any current required result explicitly failed | Blocked · inspect failures |
| 3 | No applicable requirements | Unverified · show coverage gap |
| 4 | Required evidence incomplete, or run still active or unknown | Pending · show missing checks or reconcile |
| 5 | Run failed or was cancelled despite passing checks | Unverified · inspect execution |
| 6 | Successful run with at least one requirement and all required results passing | Verified · display any warnings |

A prior verdict remains true only for its recorded inputs. A separate release assessment uses the current policy and integrated revision, even when an earlier task passed. A policy revision change during assessment invalidates publication as current readiness. Preview is always hypothetical and never writes evidence.

### Executable decision examples

The [C++23 verdict tests](../tests/verdict.cpp) exercise the policy library on already normalized inputs. They check seven examples and 12,960 two-rule combinations. Every real job goes through the same checks, whichever provider did it. The app runs the project's own tests for the test rule. See [the fence for tests](ARCHITECTURE.md#running-a-projects-tests).

```sh
cmake --preset core
cmake --build --preset core
ctest --preset core
```

## Authority and privacy

The engine controls Software Factory’s own verification and readiness labels. It cannot guarantee changes outside the app or override provider restrictions. Approval, trust, path checks and privilege limits apply even when every configurable rule is off. A passed check never authorizes a command, merge or deployment by itself. In [phase 08](phases/08.md) the operator can allow the app to merge safe changes in one project. That permission is separate from the rules, passed checks are only one condition for using it, and it never covers deployment.

Keep editable policy revisions in local SQLite outside managed repositories. Treat repository suggestions, prompts and provider output as untrusted. Only the operator can activate a revision. Do not write AGENTS.md, CLAUDE.md or provider settings. Store check IDs and typed parameters only. No arbitrary shell text or executable policy files. A check that runs repository code still needs the ordinary trust and execution approvals. A denied check stays incomplete.

Store redacted decisions and evidence references. Never retain raw prompts, secret values or private review bodies in the policy history. Export and delete policy records under the same project retention rules as evidence. Defer shared profiles, remote configuration and exception waivers until the local model is proven.

[Delivery plan](PLAN.md) · [Acceptance cases A18–A33](ACCEPTANCE.md)
