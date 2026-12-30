[Home](../README.md) / Research

# Lauren Tan · listening guide

Research cut on 23 December 2026. These are original notes from accessible transcript passages and publisher chapters. They are not full transcripts or an audio-verified record. Third-party captions can misidentify names, numbers and speakers. The decisions below are ours.

## AI Engineer · All Code Is Slop (Except Mine)

[Video](https://www.youtube.com/watch?v=O_zcc6Xl12g) · [Transcript mirror](https://viewrankai.com/tools/youtube-transcript/O_zcc6Xl12g)

- [03:10](https://www.youtube.com/watch?v=O_zcc6Xl12g&t=190s) Recurring corrections reveal places where a deterministic constraint could prevent the same error. Turn a duplicate approval bug into a replay case before changing the implementation.
- [04:47](https://www.youtube.com/watch?v=O_zcc6Xl12g&t=287s) Agents imitate nearby examples. Remove obsolete provider paths once migration is complete. Keep one canonical adapter fixture.
- [09:49](https://www.youtube.com/watch?v=O_zcc6Xl12g&t=589s) Review can draw on visible artifacts. Require a recording or screenshot for interaction changes and a machine-checkable result for the underlying state.
- [11:01](https://www.youtube.com/watch?v=O_zcc6Xl12g&t=661s) Different problems merit different verification methods. Start with reordered event sequences. Escalate to model checking only if unexplained concurrency failures persist.

## Latent Space · Why AI Agents Are Turning Into Bots

[Video with Matt Palmer](https://www.youtube.com/watch?v=wyM8cSv85hk) · [Speaker-labeled transcript mirror](https://ulisten.ai/channels/latent-space/why-ai-agents-are-turning-into-bots-lauren-tan-matt-palmer_wyM8cSv85hk/transcript)

- [06:26](https://www.youtube.com/watch?v=wyM8cSv85hk&t=386s) Lauren describes how connections expand the tasks a bot can handle. Start with a project directory and a provider. Add another connection only for a repeated manual task.
- [16:45](https://www.youtube.com/watch?v=wyM8cSv85hk&t=1005s) and [17:26](https://www.youtube.com/watch?v=wyM8cSv85hk&t=1046s) A small restatement can reveal a vocabulary mismatch. Chief should restate the desired outcome and boundaries before complex delegation. Skip the extra step for routine commands.

## Matt Palmer · Software factories, the future of engineering, and mindset

[December 10 video and chapters](https://www.youtube.com/watch?v=7_kbBlaCQ9k). Chapter-level coverage only. These are questions to test, without attributing a particular answer to either speaker.

- [18:53](https://www.youtube.com/watch?v=7_kbBlaCQ9k&t=1133s) Which part of a manual workflow already works consistently enough to automate?
- [32:24](https://www.youtube.com/watch?v=7_kbBlaCQ9k&t=1944s) Can generated UI actions expose a race between a pending decision and switching projects?
- [39:25](https://www.youtube.com/watch?v=7_kbBlaCQ9k&t=2365s) Which instruction could become a type, a test or a small command?
- [47:39](https://www.youtube.com/watch?v=7_kbBlaCQ9k&t=2859s) What evidence lets an operator reconstruct a failed run?

## Syntax 1064 · Poteto’s secret to quality AI Code

[December 16 video](https://www.youtube.com/watch?v=oUxt3qG3QvE) · [Publisher transcript](https://syntax.fm/show/1064/stop-writing-markdown-for-your-ai/transcript) · [Chapters](https://syntax.fm/show/1064/stop-writing-markdown-for-your-ai)

- [03:42](https://www.youtube.com/watch?v=oUxt3qG3QvE&t=222s) Code structure carries durable context. Use meaningful directory names and keep provider-specific details behind a stable interface.
- [06:52](https://www.youtube.com/watch?v=oUxt3qG3QvE&t=412s) and [08:16](https://www.youtube.com/watch?v=oUxt3qG3QvE&t=496s) Documentation can drift. Keep intent, tradeoffs and safety rationale in prose. Generate protocol references from the tested CLI. Preserve required comments about external synchronization.
- [12:19](https://www.youtube.com/watch?v=oUxt3qG3QvE&t=739s) Reinforce naming with CMake target boundaries. A provider header leaking into the domain should fail a build check.

## Corrections to the implementation plan

[08:09 in All Code Is Slop](https://www.youtube.com/watch?v=O_zcc6Xl12g&t=489s) describes the team eliminating nearly all comments. The preceding timer example shows how explanations can normalize a bad pattern. In Qt, model a state change once and expose it to QML. Avoid per-row polling timers that simulate provider activity. Test idle wakeups and a burst of real events.

The [engineering standard](ENGINEERING.md) converts repeated advice into checks. Keep one canonical adapter fixture and a feature-to-test map in [acceptance](ACCEPTANCE.md). Retire superseded examples once migrations are tested.

## Added 29 December 2026

Read from an [unofficial collection](https://poteto.fyi/en/interviews/) of her talks, which links each point to a timestamp. We did not check the recordings.

- [09:27](https://www.youtube.com/watch?v=O_zcc6Xl12g&t=567s) Once enough corrections have become checks, little is left to review and agents can merge most of their own pull requests. Checks come first, so phase 07 comes before phase 08.
- [10:10](https://www.youtube.com/watch?v=O_zcc6Xl12g&t=610s) A map of the product from the user's side gives agents shared words for its features. This became the project guide.
- [12:05](https://www.youtube.com/watch?v=O_zcc6Xl12g&t=725s) Checking takes about 70% of daily tokens. Plan for that cost.
- [14:21](https://www.youtube.com/watch?v=O_zcc6Xl12g&t=861s) Her team reports about 0.5% of pull requests undone. We track our own number and don't aim for theirs.
- [15:40](https://www.youtube.com/watch?v=O_zcc6Xl12g&t=940s) Automating a loop that makes poor work only makes more of it.

Read directly from [pstack](https://github.com/cursor/plugins/tree/main/harness/pstack), MIT, © 2026 Lauren Tan:

- `create-verification-skill` runs its own instructions once before handing them over. Ours does the same in 6.3.
- `blast-radius` asks for the one fact a change is safe because of, then runs code to prove it.
- `correct` acts on a mistake the second time, at the strongest level that works, and proves the check on a real past mistake.
- `shipping` and `autopilot-full` let only a verifier that didn't write the code approve it, tie that to one exact change, and never merge on green CI alone.

## What to test

Take the same saved task and compare baseline and proposed workflows with the same model and inputs. Record result correctness, elapsed time, retries and cost when available. Repeat with a second task that should be unaffected. A technique earns a permanent place if it fixes its target without making ordinary work harder. Published PR volumes are not our targets.

## From engineering practice to product behavior

The [policy engine](POLICY.md) makes the distinction between coaching and proof visible. A concise comment guideline can improve a prompt. A regression test can demonstrate an observable outcome. When comparing providers, fix the policy revision and task inputs, then compare evidence and cost. These are product decisions inspired by the talks.
