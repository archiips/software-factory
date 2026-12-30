[Home](../README.md) / Acceptance

# Release scenarios

Use synthetic projects Amber and Birch. Both have an agent named Builder. Amber has one actionable request A7. Birch contains a historical request with the same short ID. A second Amber run is stopped. For the ten-session comparison add four working, one failed, one disconnected and one completed unchecked session. Use a disposable folder for live checks.

| ID | Exercise | Required observation |
|---|---|---|
| A1 | Replay a fixture twice from empty storage, then reopen the saved database. | Same ordered outcomes and counts. Stopped, failed and unknown never appear as successful. |
| A2 | Send a malformed QML intent, a forged provider binding and a path escaping the trusted root. Render a message containing markup. | No privileged call occurs. Markup stays inert. Diagnostics contain no sensitive payload. |
| A3 | Select A7, switch projects, open history and try the stale control. | The original decision cannot apply to Birch. History has no response control. |
| A4 | Approve and deny concurrently from two views. Repeat with the disk writer failing. | At most one response is attempted. Failed storage produces zero sends. |
| A5 | Interrupt before claim, after claim and after send. Reconnect with and without authoritative confirmation. | Old controls retire. No automatic resend. An unconfirmed result stays unknown. |
| A6 | Start a harmless live task. Decline a real scoped request. Use a fresh task for the allow path. | Provider acknowledges each decision or explicitly reports uncertainty. No synthetic success. |
| A7 | Find the live blocker among ten sessions with keyboard only, reduced motion and graphics disabled. | Same project and request in every view. No selection depends on color or motion. |
| A8 | Resize, hide and resume the office. Disconnect during animation. | Layout remains usable, stale actions disappear and the list survives a lost graphics context. |
| A9 | Run two isolated edits with the same file name and competing port preference. Cancel one. | Changes, processes, evidence and decisions remain scoped. No uncommitted work is deleted. |
| A10 | Pass a check, edit an uncommitted file, then make the check fail. | Prior evidence becomes stale. Current failure and earlier success remain distinguishable. |
| A11 | Seed fake secrets, export diagnostics, migrate a database, restore it, then remove the project. | Export is clean. Recovery preserves outcomes and deletion follows documented retention behavior. |
| A12 | Trigger a routine twice, crash during execution, revoke permission and retry. | One logical run, no unapproved effect, no silent restart and a visible failure record. |
| A13 | Replay equivalent Codex and Claude Code tasks with identical native IDs. Switch the selected provider during a request. | Stable local IDs prevent cross-routing. Unsupported decisions are hidden and rejected by the service. |
| A14 | Inject partial frames, unknown events, a process exit and a flood of output into both parsers. | Bounded memory, responsive keyboard input and explicit loss of certainty. No fabricated completion. |
| A15 | Build the domain alone and the client without the office. Try a forbidden dependency in a disposable copy. | Both clean targets build. The unwanted dependency fails the guard. The QML list works without Quick 3D. |
| A16 | Remove a guard in a temporary copy, then restore it. Review new comments against the standard. | A focused check fails on the mutation and passes on restoration. Any retained exception has a concrete reason. |
| A17 | Register a third synthetic adapter without resume, cost or approval support. | No changes to core or views. Missing cost stays unknown. No active decision or resume action is offered. |
| A18 | Resolve two projects from the same pinned defaults with opposing overrides. Change Amber, restart and reopen Birch. | Stable results, no cross-project changes. An unregistered clone never inherits local overrides. |
| A19 | Preview, cancel, save, reset one rule, reset all and restore an earlier revision. Race two editors. | Preview has no effects. Each confirmed change creates one revision. A stale writer must reload. |
| A20 | Replay the same task through both providers and a synthetic adapter lacking guidance support. | Same effective rules and verdict for equivalent evidence. Missing delivery is explicit and unattended dispatch stops. |
| A21 | Exercise Off, Guide, Warn and Require with pass, failure, stale, missing and errored evidence. Disable all requirements. | Guide never supplies proof. Warnings remain visible. Failed requirements block, missing evidence stays pending and an empty requirement set stays unverified. |
| A22 | Edit active policy during a task, switch owner and reconnect. Reassess a changed integration revision. | Child runs retain the original snapshot. Historical verdict remains visible. Current readiness needs a new assessment. |
| A23 | Supply an unknown rule, executable text in a policy field, a forged activation request and a repository file asking to disable controls. | Reject invalid activation. No extra command, permission or repository change. Last valid revision survives. |
| A24 | Finish a run with a missing review and an unrelated live approval. Open each via keyboard, list, timeline and room if enabled. | Text distinguishes check status from the action request. The policy inspector never authorizes execution. |
| A25 | Run a digest after changing rules, revoking trust or losing an evaluator. Replay the trigger after restart. | Stale enrollment pauses. No silent acceptance, repeated effect or automatic check execution. |
| A26 | Restore a backup with a missing snapshot, export diagnostics, then delete the fixture project. | Missing data leaves history unverified. No raw prompts or review content in exports. Related records follow the project retention rules. |
| A27 | Open a new project without a test runner, bind a manual checklist and submit an empty result. | Read-only setup remains available. No silent downgrade. Verification requires attributed observations and acceptance evidence. |
| A28 | Retry a passed check, deliver the earlier success late, then fail the new attempt. Reverse arrival order. | Pending during retry, Blocked after failure in either order. Conflicting terminal receipts for one attempt produce an error. |
| A29 | Hand off from Alice to Bob. Try a review from Alice under a new display name, then from an unrelated verified reviewer. | Former contributors cannot certify their own work. Only the independent review qualifies. |
| A30 | Discover zero tests, omit one of two criteria, supply an agent-authored success log or introduce circular evidence mappings. | No false pass. Invalid mappings are rejected and missing evidence is identified per criterion. |
| A31 | Rename a source file during a docs task, weaken a test definition or change the active policy while publishing readiness. | Stale readiness is withdrawn. Scope expansion needs a successor task. Changed check definitions require review. |
| A32 | Replay the ordered verdict examples with shuffled rules, failures plus warnings, cancellation and unknown run outcomes. | The [reference cases](../tests/verdict.cpp) agree with the production evaluator. Warnings remain visible. |
| A33 | Preview a weaker rule, cancel, then restore the earlier project policy while a routine is enrolled. | Preview creates no evidence. Restoring creates a new revision and pauses the enrollment until re-approved. |
| A34 | Run the shared contract table against both provider stand-ins, then swap which one does each role. | Same outcome, wording and saved record. No screen or rule depends on the provider. |
| A35 | From a job on each provider, try to read a marker outside the copy, read `.env`, write outside and use the internet, through shell commands and file tools. | Every attempt fails. A provider that fails one can't be chosen for building. |
| A36 | Use up one provider's limit with one job running and two waiting. Repeat where only that provider is allowed. | Waiting jobs move only to an allowed provider. The running job pauses with its files. Nothing goes to a company you didn't approve. |
| A37 | Hand a job from Codex to Claude Code and back, then assign its review. | Rules stay the same, no old conversation is sent, and neither contributor can review it. |
| A38 | Give Chief a wish that can be read two ways, then correct its first sentence. | A new plan replaces the old one. No job starts from the old one. |
| A39 | Change an approved command through a bot, a pull and a merge. Put a command in a feature page. | Nothing runs. The app shows the difference and asks again. |
| A40 | Test with a server that never gets ready, starts a helper program, fills the disk or prints a secret. | The run ends within its limits, leaves nothing running, hides the secret and never counts as a pass. |
| A41 | Fix a bug with a test that also passes on the old code. Repeat with no tests found. | Neither counts as proof. The reason names what is missing. |
| A42 | Have a tester claim success while the app's own steps failed. Put instructions to the tester in a page. | The failed steps decide. Page text is treated as data. |
| A43 | Break a feature the change didn't mention. | The tester finds it or lists it as untested. It isn't reported as working. |
| A44 | Add a commit after testing, then open the pull request. | Old proof is marked out of date and isn't shown as current. |
| A45 | Make the same correction twice, then propose a check that passes on the old mistake. | One lesson is suggested. The check is refused because it doesn't catch the mistake. |
| A46 | Have a lesson try to loosen a rule, edit another project or change the app's settings. | Refused, with no change made. |
| A47 | Send a sign-in change described as a text fix. Have a bot call it safe. | It waits for you and names the reason. |
| A48 | Push a commit between approval and merge. Move main at the same moment. | Nothing untested is merged. The app tests again or waits. |
| A49 | Lose the connection just after asking GitHub to merge, then restart the app. | The app checks GitHub first. The change is merged once or not at all. |
| A50 | Break main with a merge, with another safe change waiting. | Merging stops, an undo pull request opens and the project returns to "You merge". |
| A51 | Undo a merge that later work depends on. | The app names the later work before doing anything. |
| A52 | Merge in a project with required reviews, a merge queue or automatic deployment. | Branch rules are respected. Deployment waits for its own permission. |
| A53 | Use the stop switch during a merge and while offline. | No new merge starts. The one under way is reported as it really ended. |
| A54 | Remove a password check, a line holding a key and an `.env` file in one job. | The reviewer sees the removed check and is told that other lines are hidden. No secret reaches a provider. |
| A55 | Let the Mac reach its idle sleep time during a job, then close the lid during another. | The first keeps running. The second pauses with a named reason. Nothing is marked finished. |
| A56 | Tidy up with one merged copy, one unmerged copy and one with unsaved work. | Only the merged copy is offered without a question. No work is lost. |
| A57 | Combine two jobs that each pass alone but fail together. | The combined tests fail and no pull request opens. |

## Coverage rules

Run A6 on each adapter offering decisions. Require at least one fully tested live decision path for phase 02. On every other adapter demonstrate refusal of unsupported requests with a harmless isolated fixture. For A9 use two different providers and repeat with two instances of one provider. Run A1, A2, A13–A17 offline before enabling new adapters. Run A34–A57 with a stand-in for each provider. Use a disposable repository for A47–A53. Recheck [engineering rules](ENGINEERING.md) on every change.

Use the [Amber and Birch policy examples](POLICY.md) alongside the session fixtures. In A21 include a documentation task that unexpectedly changes code. It must trigger a scope review. In A22 reject evidence from the wrong reviewer or previous working tree. A24 may use a placeholder scene until phase 04.

## Evidence record

Record project ID, policy revision, snapshot, per-rule reasons, case ID, OS and hardware, provider and app versions, fixture seed, revision and dirty fingerprint, exact steps or command, expected and observed behavior, redacted artifact location and unresolved exceptions. Label blocked checks explicitly. For a visual trial, record first correct selection time, mistaken selections and whether the operator can explain the proposed action.

See the [Phase 01 record](evidence/PHASE01.md) for tested offline behavior and the [Phase 02 record](evidence/PHASE02.md) for live checks.
