[Home](../../README.md) / [Phase 02](../phases/02.md)

# Live adapter verification

Tested 23 December 2026 on Apple silicon with macOS 26.2 and Qt 6.9.3.

**Status: open.** Claude Code passed live. Codex reached its account usage limit, so its live baseline and both live decisions still need a recorded run. The dual-provider milestone stays blocked until then.

![Live checks screen before a run](live-checks.png)

## Live runs

Each run is a separate `provider_probe` process with a new temporary folder and database.

| Run | Result |
|---|---|
| Claude Code 2.1.357, response check | Finished · exact match, 5 s |
| Codex 0.178.0, response check | Provider failed · usage limit reached |
| Codex 0.178.0, deny | Not reached, usage limit |
| Codex 0.178.0, allow | Not reached, usage limit |

## Offline record

[test_trial](../../tests/trial.cpp) drives the whole run through a [scripted agent](../../tests/fake_agent.cpp) in a real child process. Both providers use the same native ID in every message.

| Cases | Check and observed result |
|---|---|
| A3, A4 | A stale key and a second answer were ignored. The agent received exactly one decision. When the claim could not be stored it received none. |
| A5 | Disconnecting before or after an answer left Outcome unknown. The ended request could not be claimed again. |
| A6 | Offline only. Deny left the marker absent and allow created it. An agent that ignored a denial was reported as Decision outcome unknown. |
| A13, A20 | Equal results produced equal verdicts for both providers. Both received the same rule IDs. |
| A14 | Split, malformed, oversized and flooded output ended without a fabricated success. |
| A20 | An adapter without guidance support did not launch until acknowledged. The ledger keeps the without guidance label after review. |
| A28, A30 | An empty answer, a success claim in prose, a failing exit code and a late conflicting result could not produce a false match. |
| Exit review | An unrecognized command was never offered as a decision. A decision run on Claude Code was refused before launch. |

Two defects were found and fixed while writing these tests. A request whose agent disconnected stayed claimable in storage. An automatic Claude Code update disabled the adapter.

## Limits

The check covers one fixed task in a temporary folder. There is no project selection, resume or history. The 120 second run timeout is not exercised by a test.
