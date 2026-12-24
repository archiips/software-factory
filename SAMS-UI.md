# SAMS · How the office works
23 December 2026 · UI and interaction study for Software Factory

The office answers “Who needs me?” The roster answers “Which exact task is that?” Chief answers “Who should do this next?” The same work appears at three levels of detail. That is the design worth preserving.

## Reading the supplied Mac screenshot

The menu says SAMS (Dev). The phone recording crops the right edge. Measurements below are approximate pixels in the 1206-wide image, unsuitable as native Mac points.

- **Roster, x ≈ 20–400.** Traffic lights, Bots count, search, add and a cube icon share the top row. Chief occupies a dedicated position. Department headers carry a count and a small plus. The visible counts add up to ten including Chief. Unassigned bots remain visible. A row uses the robot head as its icon, then role and status, a darker clipped task title, and a quieter line of model, age and branch-like metadata. A separate scroller lets the list grow without moving the room.
- **Office, x ≈ 400 onward.** A pale continuous surface with sparse dotted floor marks, contact shadows and faint desk outlines. No opaque walls obscure the desks. Robot shells carry most of the saturated color. A dark visor and paired light eyes make a tiny head readable even in the list. The desk monitors suggest ongoing work without opening transcripts. Color alone is unreliable for matching a bot across views. The Scene Engineer appears red in the list and orange on the floor.
- **Labels.** Department, count and lead assignment sit above a cluster. Individual labels carry a role and sometimes a state. The standing orange bot is explicitly marked Stopped. A standing pose alone cannot reliably mean approval required.
- **Bottom center.** A Chief prompt floats over a prior work item with an unanswered-message cue and a dismissal option. Talk, Chief, several icons and Chat only occupy one low strip. This suggests a way to resume unfinished work at startup. The trigger and icon actions are unverified.
- **Visual balance.** The list compresses detail into short rows. The floor leaves most of its area empty. A small change in silhouette is easy to spot against that space. Keep status text available for keyboard users, reduced motion and crowded rooms.

## Following a task

The [official demo](https://samsai.co/) distinguishes two kinds of session. SAMS says it reads existing local logs into History. Chief can identify the folder and original agent, but the user returns to that tool to respond. A new job started inside SAMS gets a bot with its own Claude Code or Codex session. Chief can delegate typed or spoken requests. When that session pauses for approval, the bot raises a hand and the user can respond inside the room. This distinction should be visible before presenting an action.

The site also shows department leads, model selection and a second model reviewing work. Its chats are illustrative. The [privacy page](https://samsai.co/privacy) describes local history and opt-in telemetry. These are vendor statements. They do not establish how a voice request is processed or what each model provider receives.

## What the public renderer actually does

REA analyzed the isolated [stage entry](https://samsai.co/stage/stage.js?v=3). The complete dependency graph exceeded REA’s retention limit. Direct static inspection of the entry and its public imports provided the following details.

| Mechanism | Evidence in the public demo | Design consequence |
|---|---|---|
| Scene | WebGL2 with antialiasing, [Three.js renderer](https://samsai.co/stage/chunk-ZLAV72PP.js), shadows, 29° initial perspective camera, default pixel ratio ceiling 1.5 | A narrow view gives depth with modest distortion. The ceiling limits rendering cost on dense screens. |
| Placement | A central Chief anchor, desk offsets relative to the facing direction, camera goals derived from occupied spots and zones | A team can change size without hand-authoring every shot. |
| Labels | HTML elements, interpolated world anchors projected to screen pixels, rounded coordinates and lead text | Text can remain sharp while its subject moves. |
| Props | [Scene module](https://samsai.co/stage/chunk-W5WYRWUY.js) references a glTF loader and GLB assets including a whiteboard and design board | The room can combine reusable 3D objects with live information. |
| Motion | A reduced-motion rule disables specific tag animations | This verifies only those tags. Full scene accessibility is untested. |

One summary in the stage script groups stuck, input and review as Needs you. Working stands alone. Done, stopped and null share a Done bucket there. Sleep also appears as a pose. The screenshot preserves Stopped on the individual row. Do not infer success from the summary or assume this is the desktop state machine.

## Applying it to Software Factory

Imagine asking Chief to ship a signup fix. The developer edits the form, the test writer runs checks and a reviewer asks whether to change the public error message. Only the reviewer attracts attention. Selecting that bot should show the exact question, affected file, proposed change and available actions. On approval, the same session resumes. A failed test remains visible even if the developer is done.

My proposed design uses one session record per running job, a separate persistent role and a stable desk assignment. The list, room and Chief read the same events. Preserve the provider, project, branch, session identifier, last confirmed state, timestamp and pending decision. Keep interrupted, unknown and successful outcomes distinct. Treat imported history as read-only. Tie each approval to one live request and retire it when resolved.

For our C++ and Qt client, prototype the roster with two fake provider profiles, then run Codex and Claude Code separately. Use a shared Qt model for the roster and optional Qt Quick 3D scene. Verify one live blocker among ten bots, duplicate names, a stale connection, a stopped run and a long branch name. The web technologies above describe SAMS’s public demo only. See our [architecture](docs/ARCHITECTURE.md).

## Evidence boundary

No installed SAMS app or public Mac installer was found. The [product page](https://samsai.co/) offers private beta access for Apple silicon. The desktop shell, process bridge, storage format, voice pipeline and exact camera controls remain unknown. The website renderer alone cannot establish Electron, Tauri, Swift or any specific desktop stack. No account was created and no private session data was accessed.

## Our proposed extension to the office

Give the task inspector an [engineering policy](docs/POLICY.md) summary. Keep the bot’s pose tied to its real activity. A finished run with missing review shows a separate text badge linking to the requirement. A failed check never becomes a raised hand requesting command approval. This is our design proposal, independent of the SAMS observations above.

## What the 2D client borrows

The client uses a pale ground, black pill actions, tight headlines and a floating view switcher. Color stays on the bots. The bot with a factory chimney is our own drawing. It raises a hand only for a live decision and closes its eyes when nothing is running, and every state also appears as text. The office seats each session at a desk in list order, up to five across. A lit screen means running, and only a live decision stands the bot up with its hand raised. The list and office share one selection and one details panel. Shared values live in [Theme.qml](src/desktop/Theme.qml). Headlines use Pally, small text uses Mali and commands use Menlo. See [fonts](docs/BUILD.md#fonts).
