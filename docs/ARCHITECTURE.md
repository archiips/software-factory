[Home](../README.md) / Architecture

# One state model, multiple views

**Chosen architecture** · C++23, Qt 6, Qt Quick/QML, SQLite and CMake. Target Apple silicon first. Keep the room optional. The [engineering standard](ENGINEERING.md) defines dependency checks and comment exceptions.

## 1 · Where authority lives

![Desktop components and boundaries](diagrams/system.svg)

[Editable source](diagrams/system.dot)

Bundle trusted QML with the app. A QAbstractListModel exposes immutable view data by stable local ID. A narrow QObject controller accepts typed actions. No arbitrary process launch, file access, provider messages or dynamic QML from agent output. Render external text as plain text. QML shares process privileges with C++. This boundary is for design and validation, not a security sandbox.

Keep models and scene updates on the GUI thread. Pass value snapshots across queued signals. Run async [QProcess](https://doc.qt.io/qt-6/qprocess.html) instances in their owning event loop. Separate stdout and stderr, limit frame size and buffers, cancel explicitly and drain exit output. Use a writer thread with its own SQLite connection. Never block the GUI on a process or database. Keep all provider lifecycle transitions, even when coalescing display updates.

Resolve trusted executable paths, pass separate arguments, restrict inherited environment and verify canonical project roots. Validate the live session, requested operation, scope and permission before dispatch. Retain provider controls. A worktree isolates files, not permissions. Show the destination before sending project material to a remote service.

### Provider contract

The application selects an adapter through a registry. Each adapter declares a versioned capability set for this session. Intersect advertised support with tested features and local policy. Unknown capabilities default off. No provider-specific branches in QML, the reducer or Chief.

| Adapter | First path | Evidence required before enabling more |
|---|---|---|
| Codex | [App Server](https://developers.openai.com/codex/app-server/) over stdio, initialized against the tested schema | Correlate server requests, results and interruptions on the original connection. |
| Claude Code | [CLI](https://code.claude.com/docs/en/headless) structured stream for task execution and progress | Verify a documented permission channel. If needed, evaluate an isolated [SDK helper](https://platform.claude.com/docs/en/agent-sdk/user-input) for callbacks. No helper dependency is assumed. |
| Other agents | Parked until Codex and Claude Code are equal. Later, implement the same local contract or trial [ACP](https://agentclientprotocol.com/get-started/introduction) | Pass conformance fixtures and a live test for each exposed operation. A model endpoint alone does not provide an agent lifecycle. |

Baseline operations are start, observe and report a terminal outcome or uncertainty. Optional operations include cancellation, decisions, resume and history. Model errors, unavailable features and rejection separately. A local run ID binds project, provider, account profile, adapter instance and epoch to provider-specific correlation keys. Keep those keys opaque outside adapters. A CLI with no native thread ID still gets a local run ID. Switching providers starts a fresh run. Never forward context automatically.

## 2 · What a decision means

![Approval from request to outcome](diagrams/decision.svg)

[Editable source](diagrams/decision.dot)

The adapter emits a request with its exact supported choices. The controller resolves the original request through the session registry. Recheck capability and epoch at claim and dispatch. An observation-only provider cannot be driven with simulated keystrokes or chat text. A session without a tested recovery API remains unknown after an ambiguous interruption.

| Record | Identity and minimum data | Rule |
|---|---|---|
| Project | Local ID, canonical root, trust choice | Root changes require renewed trust. |
| Task | ID, project, owner, scope, checks, policy snapshot | One owner at a time. Handoffs retain history. |
| Session | Local run, adapter instance, task, epoch | Reconnection changes epoch. Never use a bot name as a key. |
| Event | Local sequence, source reference, kind, safe fields, receipt time | Preserve distinct deltas. Deduplicate only with a reliable identity. |
| Decision | Run, epoch, opaque request key, state, response class | Only an active request in the current epoch can be claimed. Sensitive content stays in memory. |
| Evidence | Project, task, policy snapshot, tested revision, working diff fingerprint, check, outcome, artifact reference | Dirty changes or revised code invalidate current evidence. |

Keep connectivity, run outcome, outstanding decisions and test results independent. For example a task can be offline, previously finished and unchecked. The room and list consume one projection. Animation never advances the provider state. The projector is a pure function of recorded safe events. Commit each accepted transition and its projection in one database transaction before notifying views.

## 3 · Failure and recovery

![Recovery after a crash or connection loss](diagrams/recovery.svg)

[Editable source](diagrams/recovery.dot)

Claim pending decisions with an atomic conditional update. Persist the claim before attempting a response. If the app dies between claim and delivery, the database alone cannot establish what the provider received. Never retry automatically. Invalidate controls, reload supported session state and reconcile against authoritative events. If no proof exists, display “Outcome unknown” and direct the operator to the provider. A new request requires a fresh choice.

Persist redacted summaries by default. Exclude credentials, command bodies, raw prompts and provider transcripts. Clean diagnostic exports separately. Keep local artifacts outside the repository, allow project deletion, and test deletion across snapshots, logs and backups. Before migrations, create a protected backup and test restoration. On incompatible data, stop writes.

## 4 · Per-project engineering policies

![Resolution, guidance and verification paths](diagrams/policy.svg)

[Editable diagram](diagrams/policy.dot) · [Rule catalog and lifecycle](POLICY.md)

The Qt settings model edits a draft. The application service validates operator authority, resolves the project ID and asks a pure C++ policy module to validate the proposed revision. Save the revision and advance the active pointer in one SQLite transaction only when the expected previous revision matches. An edit conflict never silently overwrites a newer policy.

| Data | Identity | Invariant |
|---|---|---|
| PolicyRevision | Project ID and monotonic revision | Immutable defaults version, schema, overrides, evaluator bindings and redacted change reason |
| ActivePolicy | Project ID | References a valid revision belonging to that project |
| PolicySnapshot | Project, task and snapshot ID | Resolved rules, scope and acceptance criteria fixed before dispatch |
| GuidanceReceipt | Run and snapshot | Delivery status for the selected adapter, separate from evidence |
| Contribution | Task, run and stable actor | Retain handoff lineage for independent-review eligibility |
| Obligation | Assessment, rule and scoped criterion | A recorded mapping identifies the required evidence and authorized evaluator |
| CheckAttempt | Obligation and transactionally allocated sequence | Only the newest started attempt can satisfy the obligation |
| Assessment | Snapshot, revision of work, dirty fingerprint and assessment ID | Per-rule reason, linked evidence, evaluator version and overall verdict |

Use project-scoped foreign keys. Register worktrees against a canonical project before resolving defaults. Save task, snapshot and run association before invoking an adapter. The session registry receives a brief and correlation IDs only. It cannot activate revisions or author a verdict. Active policy changes do not rewrite pending approvals or history.

The evaluator consumes data only. It returns a check plan to the service. A trusted check catalog maps check IDs to fixed implementations and typed arguments. The normal authorization path handles any execution. Attach results only to the matching assessment. Recheck identity and change fingerprint before publishing readiness. A changed revision, lost check process or unreadable snapshot must never turn into a pass. Restore read-only history first, then reconcile evidence without resending checks.

The service first validates scope, origin, attempt order, evaluator version and contributor identity. Feed only normalized results to the [ordered decision table](POLICY.md). Within the single writer, check the active policy pointer and candidate generation before committing release readiness. Invalidate a displayed result on workspace change and recheck the actual candidate before use. Database transactions cannot freeze an external checkout. For release evidence use a fixed integrated revision and isolated inputs. If stability cannot be established, report Pending.

## CMake target boundaries

| Target | Permitted dependencies and responsibility |
|---|---|
| domain | Standard C++ only. Strong IDs, state variants, transitions and capability checks. |
| policy | Standard C++ and domain types. Resolve profiles, produce guidance and evaluate evidence. No I/O, Qt or provider imports. |
| application | Domain, policy and abstract ports. Own activation, claims, check orchestration and evidence. |
| adapters | Individual Qt Core process transports and Qt SQL storage implement the ports. Keep provider codecs private. |
| presentation | Application API and Qt models. No provider SDKs, SQL or process launch. |
| office | Optional Qt Quick 3D view of the same models. Build without this target for 2D use. |
| desktop | Composition root wires concrete implementations, trusted QML and shutdown order. |
| tests | Synthetic fixtures, CTest, Qt Test and Qt Quick Test. Run without credentials by default. |

Check dependency direction in the build graph and header includes. On shutdown disable intents, retire epochs, stop owned processes, drain queued results and close storage on its owner thread. Preserve genuinely uncertain outcomes.

## Project grouping in the office preview

```mermaid
flowchart LR
    R[Roster] --> B[Board]
    S[Sample project assignments] --> B
    B --> L[Sectioned session list]
    B --> G[Project groups and page selection]
    G --> P[Visible station positions]
    P --> D[Labels and flat fallback]
    P --> V[Optional animated View3D]
    L --> C[Shared selection]
    D --> C
    C --> G
    C --> I[Inspector]
```

The sample assigns project names by provider and native ID. Unmatched sessions stay Unassigned. Real adapters still use Live checks. Before integrating them, supply durable project and session IDs from the application layer. Never infer membership from task text, current ordering or provider alone.

The first appearance of each project determines group order. Members retain roster order within a group. The sidebar and room share the same ordered selection and status text. Page Up and Page Down move between pages, and selecting any sidebar session reveals its page. Motion has no authority over session state.

### List

Finder.qml filters the ordered sessions by words, project and whether they need you. Every word must match the job, agent, project or status. Filters apply only to the list, so the office and timeline always show everything. When a session stops matching a filter, the details panel empties instead of moving to another session. The user then chooses again, which prevents acting on the wrong one. Rows draw their own project headings because Qt's list sections can repeat a heading when data and selection change in the same frame.

Sessions that need you form their own group at the top of the list. The office and timeline keep project order.

### Tour

Tour.qml dims the real screens and points at real controls, so it cannot drift from the app the way pictures would. Each step names a view and the items to outline, which are looked up when the step is shown. Escape or Skip leaves at any point. Finishing or skipping saves `toured`, and the ? button replays it.

## Project rules

Rules keeps one draft per project, tagged with the revision it started from, so switching projects cannot move a draft. Saving passes that revision to `Store::activate`, which refuses a stale one. Every save adds a revision. Restoring an old one also adds a revision.

`scout` reads a few known files in the top level of a chosen folder and suggests test commands. It skips symbolic links, files over 1 MB and names with unusual characters, and never runs anything. Bindings store a kind and a target, never shell text. A binding means a check is configured. It does not mean the check has run.

`policy::preview` turns made-up results into a verdict. It has no access to storage, processes or providers.
Each sample task is pinned to the revision active when it started. `assess` combines that revision with stored receipts and the session state. Changing the rules never changes an earlier verdict. Replaying the sample starts the tasks again under the current rules. Receipts are append-only, and an attempt that is not newer than the last one is refused. Real agents do not write receipts yet, and receipts are not tied to an exact file state.

### Timeline

The store keeps every event it receives, including ones the reducer ignores. `history` in the domain replays them and labels each as accepted, a gap, a repeat, late, after the end or unknown. The journal model carries those labels to QML. Timeline.qml draws one lane per session in arrival order and shares the selection with the list and office. Events carry no clock time, so spacing shows order and never duration. The timeline has no decision controls, and finished work reads as not checked until verification events exist.

### Office scene

| File | Responsibility |
| --- | --- |
| Plan.qml | Turns the ordered roster into pages, project groups and seats. No rendering. |
| Rig.qml | Camera maths: fit, orbit, zoom, pan, projection to the screen and back to the floor. No rendering. |
| Room.qml | Input, labels, hit testing and accessibility. Loads the scene, or the flat view when it is absent. |
| Studio.qml, Station.qml, Worker.qml, Bench.qml | The optional View3D, its tiles, bots and desks. |
| Glass.qml, Kit.qml, shaders | Illustrative monitor pictures, shared materials, floor and sky. |
| Flat.qml | The 2D fallback, with its own paging and screen positions. |

A page holds up to ten stations. Projects stay whole when they fit, and larger ones continue on the next page. This is a rendering budget, not a session limit. Each session has a rounded tile, and tiles of one project sit side by side. Back rows are offset by half a tile so their bots show between the ones in front. A session keeps its seat while the window is open, even when others join, leave or change order. A newcomer takes the lowest free seat. Seats move only when enough sessions leave to free a whole page. Seats are keyed by provider and native ID and are not saved between launches. Projects are separated by open floor and staggered in depth.

The camera fits the tiles and bots on the page inside the space left by the sidebar and inspector, at any orbit and window size. Labels, clicks and accessibility bounds use the same projection as the scene. `tests/scene` compares it with Qt's own. Project names move or hide when they would cover a bot.

The waiting bot steps out from its desk and waves. A running bot types. Finished, failed, stopped and disconnected bots hold a still pose. The scene stops redrawing when nothing is waiting or running, when motion is paused, or when the office is hidden.

## Running jobs side by side

The Jobs screen uses these parts with a built-in practice agent, Codex and Claude Code.

`dispatch` decides which queued jobs may start. Two jobs in one project overlap when one path contains the other, ignoring letter case. A job without paths, or with a path that climbs out of the project, counts as touching everything. A paused job keeps its paths. A job waits behind an earlier queued job it overlaps, so it cannot be skipped forever. Ownership moves only while a job is queued or paused, and everyone who worked on it is barred from reviewing it.

`Workspaces` gives each job a git worktree on its own `factory/` branch, a private data folder and ten ports. It refuses a repository with unsaved changes. The original checkout changes only when the operator accepts combined work. Repository hooks are turned off for the commands it runs. Filters set up in the repository still run, so only use projects you trust.

Releasing a workspace refuses if anything is uncommitted, ignored by git or left in the data folder. Commits stay on the branch. The fingerprint covers the base commit and the path, contents and executable bit of every changed file, but not files git ignores.

`Transport` starts every agent in its own process group. Stopping it signals the whole group, first politely and then for certain after one second, so helper programs end with their agent. A helper that starts its own group can still escape.

`Crew` joins these for the Jobs screen. It saves each job in `jobs.sqlite`, starts what `dispatch` allows, and marks a job checked only for the exact fingerprint it read back. The file check confirms that changed files are readable, not empty and not half merged. The next section covers the other rules. A job that changes files it was not given cannot be combined until the operator allows them. This is found after the job ends. The folder is separate, but nothing stops a program from writing elsewhere on the Mac.

Combining merges finished branches in a new worktree and checks the result. The project only moves when the operator accepts, and only if its commit, its files, the combined files and the rules version are all unchanged. Jobs that were running when the app closed come back paused and never count as finished.

`Vigil` asks macOS not to fall asleep on its own while bots work, check, plan or send, and lets go as soon as they stop. The screen can still turn off. macOS can sleep anyway, for example when the lid closes. It warns the app first, so `Crew::doze` stops every bot, saves why, and only then lets the Mac sleep. Checks that were cut off are marked as unfinished. A job that paused for a named reason, such as sleep, a usage limit or closing the app, starts again with the others when you press Continue. A job you paused yourself waits for you.

The built-in practice agent contacts no provider.

## The Jobs page

There is one way in: Add work. You say what you want and Chief decides whether it is one job or several. A quiet link skips Chief. Both lead to the same page, where every job can be changed before it starts. Starting is one press, or the jobs can be saved for later.

- The project is named on the list, on both Add work pages and on each job.
- The panel under the list says what is going on and offers the next step: start, look at a job that needs you, then finish.
- The app decides how many bots work at once: up to three, one for each name. There is no setting for it, because nobody can know the right number up front.
- Less common choices stay closed until asked for, such as limiting which files bots may change. This follows [progressive disclosure](https://nngroup.com/articles/progressive-disclosure/).

Once every job has run, new jobs wait for Start again.

### Real projects

The project menu lists Practice and every folder added in Rules. Sample projects are left out. A project needs its rules turned on first. Opening Rules from Jobs brings you back when you save.

- Bots work in a git worktree in the app's folder. Your files and current branch stay as they are, but each job adds a `factory/` branch to the project's git history.
- The folder must be the top of a git project with a commit and no unsaved changes, apart from Finder's `.DS_Store` files.
- Bots are pretend until you choose who may work on that project. `Crew::accept` refuses pretend work in a real project.
- Each project keeps its own jobs, draft plan, combined work and Start. The three bots are shared by all of them.
- Rules come from the project's own saved version. The app does not run a project's tests yet, so a job that requires them shows "Done, tests not run" and cannot be put together.

### Codex and Claude Code

Codex, Claude Code or both are allowed for one project at a time, on a sheet that names each company the code is sent to. Taking permission back stops that provider's bots and reviews there at once.

`brief` turns a task into the words, answer format, model and files for a bot. It is the same for both. `Hand` is what differs: how to start the program, how to read its output, how to name its problems and where it is installed. `serve` runs any `Hand` as a small translator that takes the task a pretend bot gets and answers in the same format. `Crew` only knows that a project has a maker, so nothing else depends on the provider.

- With both allowed, the one that didn't do the work reviews it. If both worked on a job, or only one is allowed, the result says the reviewer is the same provider.
- When one runs out, its waiting jobs move to the other. A job already under way pauses and offers to continue with the other. The new bot gets a note from the app's own records: which files changed, which checks passed and what is still open. A job's provider can change only while it is paused, and the database enforces that.
- On a real project with no maker chosen, Start and Add work open that sheet first, so pretend bots don't run there by accident.
- Personal Codex settings, plugins, skills, hooks and connected apps are off for these runs. Nothing is saved as a Codex session.
- Helper bots started by a bot are off, so one job never uses more of your limit than it shows.
- A named permission profile lets commands read only the job's copy and basic system files. Bots can write in that copy, and Chief and reviewers can only read. There is no internet.
- Files such as `.env`, keys and `token*.txt` stay closed, unless a job names that file.
- Chief reads a fresh shallow clone of the last commit, so unsaved and ignored files are never shown to it.
- Chief picks a model and a thinking level for each job from the models of every provider the project allows. Unknown choices fall back to the provider's usual model. For Claude Code that is Sonnet. You can change them before the job starts.
- A usage limit, sign-in problem or lost connection pauses the job instead of failing it.

- Claude Code gets the same limits from two layers. Its sandbox covers shell commands and its permission rules cover its own file tools. It refuses to start if the sandbox can't run.
- Fable isn't offered for Claude Code. It can bill extra without asking when run this way.

`tests/fake_codex.sh` and `tests/fake_claude.sh` stand in for the providers, so the tests never contact one. The same table of cases runs against both and must end the same way.

### How much bots do alone

Each project has one mode, kept in the setting `reach:<project>` (`reach.cpp`). Hands-off is suggested, and nothing applies until you pick.

| Mode | What it does without asking |
| --- | --- |
| Ask me | Works on jobs you started |
| Run checks | Also runs the project's tests and tries the work |
| Hands-off | Also starts Chief's plan, lets a job use a few more files, and opens the pull request |
| Full auto | Also merges safe work, once you've merged five in a row unchanged |

Some things come to you in every mode: a plan with an open question, files outside limits you typed, files that hold passwords or keys, and anything in `.git`. Bad news after a merge drops Full auto to Hands-off. Taking permission back returns the project to Ask me.

If a project has exactly one test command, setup picks it and names it before you turn the rules on.

### Reference files and the brand

You can add, drop or paste pictures, videos, sounds and documents when you ask for work (`clips.cpp`). A separate short-lived process reads each one with Apple's own frameworks (`media.mm`), so a broken file can't take the app down:

- Pictures are saved again at a sensible size, which drops hidden details such as where a photo was taken.
- Videos become up to eight stills, and speech becomes text. Speech is only ever read on this Mac, and macOS asks you first.
- PDFs become page pictures and text. Word files become text.
- Files that look like passwords or keys are refused, and secrets inside documents are blanked out.

The results live in the app's folder, never in your project. Chief and the builder get a throwaway copy beside the project, and go when the project does. A brand is the same thing kept for the whole project: a logo, pictures, fonts and notes. The app offers the logo and colors it finds in the project. Both are optional. Reviewers don't see these files yet.

### Trying the fence

`tryFence` checks the real, installed program without an account. It starts a small server on this Mac that plays the model's part and asks for more than 50 forbidden things: reading files outside the copy, `.env` files and keys, git history, the home folder, the internet and other programs. Every way in is tried, from shell commands to built-in tools. A trial counts only if the allowed actions worked too, so a program that does nothing proves nothing. `tests/fence.cpp` also loosens the fence on purpose and expects the holes to be found.

The app runs this trial itself before it uses a program, and again whenever that program changes, such as after an update. It takes a few seconds and happens once per version. If the newest version fails, the app uses an older one that passed. If none passed, no bot starts and the reason is shown. `Crew` in `staff.cpp` decides this.

This shows the limits work as set up. It can't prove that a sandbox has no bugs.

### Running a project's tests

`Cell` runs one approved command on one exact commit. The app starts it, so neither provider's sandbox covers it. It uses `sandbox-exec` with rules that deny everything first.

- **Files.** A fresh copy of the commit, made in `/private/tmp` and deleted afterwards. The run can write only there. It can read that copy, macOS, developer tools and Homebrew. It can't read `.env` files, keys or anything in your home folder. Installed packages are cloned in: see below.
- **Network.** Only this Mac. Ports that were already in use when the run started are blocked, so a test can't reach your local database.
- **Programs.** It can't open apps, start background services or signal programs outside the run. When the run ends, the app finds everything still inside its fence, even programs that detached themselves, and stops them.
- **Packages.** `Pantry` keeps finished installs in the app's data folder, named after the exact lock file. If your project folder already has the same ones, those are used. Otherwise the app asks to run `npm ci` or `pip install -r requirements.txt`. That step runs in the same fence with one opening: secure web addresses. Its copy holds only the package lists, never the project's code or its own install scripts. Projects that install packages from their own folders skip this step. Only the newest six installs are kept.
- **Crashes.** A small watcher ends the run if the app disappears. The next start clears anything that got away.
- **Limits.** Five minutes, 5 GB of disk and 400 extra programs.
- **Keys.** If a test or a page prints something shaped like a password or key, the app replaces it with [hidden] before it's shown, saved or sent to a bot (`secrets.*`). It knows the common shapes, not every one. Pictures aren't checked, so they stay on this Mac.

`Exam` decides what the result means. A failure is compared with the starting commit. A bug fix is also tried with its new tests on the old code, where they have to fail.

Known limits: packages can run their own install scripts, which have the internet but find nothing of yours to send. A port opened by another app after the run starts isn't blocked. A run can tell whether a file outside exists, but can't read it. Apple calls `sandbox-exec` deprecated, though macOS still uses the same fence itself.

### Trying a project like a user

`Guide` reads `.factory/` from one exact commit: how to start the project, and one page per feature. Under "Try it", a page lists steps from a short fixed list:

```
- open /
- type "Ada" into "Your name"
- choose "Large" in "Size"
- click "Say hello"
- press Enter
- see "Hello Ada"
- don't see "Error"
```

Any other step makes the whole page untried. Every page must say what you should see.

A command-line tool says `"run": "node todo.js"` instead of `"start"`. Its pages use three steps:

```
- run add "Buy milk"
- see "1 to do"
- don't see "Error"
```

You approve the tool's command once. A page can only pass words to it, exactly as written, so it can't start anything else. `see` looks at what the latest run printed. The steps of one page share one copy, and every page starts from a clean one (`drill.cpp`). A run that waits for an answer gets none, and each page has one minute. The job card shows what was printed where a website shows a picture.

For a website, `Walk` starts the project in the fence on a free port, waits until its ready page answers, then tries each feature in a clean browser window. `Browser` drives the Chrome that's already on this Mac, using real clicks and typing. A button that's covered or switched off fails, as it would for you.

Chrome runs beside the fence with its own sandbox on, an empty profile and one reachable address: the project's. It never sees your Chrome profile. macOS makes a second launch wait about ten seconds after the first, so back-to-back tries start slower.

Not covered yet: frames inside a page, new tabs and downloads. Each finished job is tried after its tests pass, and the combined work is tried again. The rules of blame are the same as for tests:

- A feature that fails now but worked on the starting commit goes back to the bot, twice at most. So does a page the job itself wrote or changed. So does work the bot stopped halfway, if it changed something. The bot gets the reason in the reviewer's own words.
- A feature that was already failing is shown, but doesn't hold the job up.
- A browser crash, a busy port or a missing Chrome is never the job's fault. The app says it wasn't tried.
- After about 19 seconds, any open Chrome starts Google's updater, which works on the person's own copy. Many at once could leave it half written, and macOS then warned about malware. `--disable-updater-scheduler` stops that for the app's Chromes only.
- A Chrome that doesn't answer for 20 seconds while opening is replaced once. The project's time to get ready doesn't run out while the browser is still opening.

When everything works, the app also opens the starting commit and takes the same pictures. The job card shows before and now side by side if they differ.

You can say "It's fine like this" for one job, or "Not now" when the app asks to start the project. Neither skips the tests.

One failure isn't proof, because a busy Mac can cause one. So everything that fails gets one more try before anyone is blamed. A feature is tried again alone on a freshly started copy, so one feature can't spoil the next. A project that stopped is started again. Tests that failed run again, and if they pass the second time the app says they may be unreliable and leaves it to you.

### The tester

Tests and reviewers miss things. In the first real run, the tests passed and the reviewer approved a page that said "undefined finished". The reviewer had only seen the changed lines.

So once the tests pass and the guide works, a bot that didn't do the job tries to break it (`tester.*`, `probe.cpp`). It uses the other provider when it can. It gets the wish, the promises, the guide and what the pages show, but no code. It writes steps, the app does them, and the bot sees what happened. It gets three turns.

- A problem counts only if the app's own try failed. The bot can explain a failure, but it can't make one up. If it says its own step was wrong, that try proves nothing either way.
- A failure outside the promises is tried on the starting commit too. If it was already broken, the job isn't blamed.
- A failed job goes back with the exact steps. The next round starts by repeating them.
- It sees the page as it was right after starting, and what each guide page left behind, each marked as such. Otherwise it reports leftovers as bugs.
- A job that only changes guide pages isn't given to a tester, because it can't break the project.
- Every try starts from a clean copy, so none depends on another. Up to two that prove a promise become feature pages when jobs are put together.
- If no bot could finish, the job says so. It never counts as tested.
- A reviewer only reads, so it is often unsure about things like "fits a phone". It then gets the steps and what the pages showed, and answers just those questions again, once (`Crew::weigh`). A passed try never settles a promise by itself.
- When two or more jobs that change code are put together, a tester that worked on none of them looks for problems between them (`Crew::mingle`). It is told what each job did, and each try has to use at least two of them. If the app's own try fails and the tester says the project is wrong, nothing is sent. You can still say it's fine. If no such tester is free, the pull request says nobody looked.

You can ask for a change to finished work in your own words (`Crew::redo`). The bot, the reviewer and the tester all get them. Where they disagree with the task, your latest words win. They are saved in the job's history as `wants: `, and the pull request lists them.

Tries share one Chrome, each in its own private window. It closes after two quiet minutes. A page can reach only the project's own port.

A guide page can say "## Broken today" when the project already has a bug. The step stays right, the job isn't blamed, and the note goes away when a job fixes the bug. If the page worked before the job, the note hides nothing.

"Teach the app to try this project" adds a normal job that writes the guide. The guide counts only once the app has started the project and every page works.

### End to end

A person decides twice: once on the plan, and once on the pull request. Everything between is the bots' work.

On a project with GitHub, a sheet asks once if the app may open pull requests by itself. After that, `Crew::gather` puts finished and checked work together in a copy, and `Crew::offer` opens the pull request. The project on this Mac doesn't change yet. Choosing "Ask me first" adds a Finish button instead, which can also keep the work on this Mac only.

`Courier` does the sending, never a bot. It uses the [GitHub CLI](https://cli.github.com) and its sign-in, and only appears when that is installed and the project's `origin` is on GitHub.

- It sends to a new `software-factory/` branch. It never forces a push or touches the default branch.
- It fixes the commit first, then reads every change GitHub doesn't have, including files that were added and later deleted. A key shape, a secret file name or a value from the project's own `.env` files stops the send. The message names the file, never the value.
- The pull request lists each job, who did it, who checked it, each check's result and the bot's note.
- While a pull request is open, the app asks GitHub about it at most once a minute.
- "Merge it" (`Crew::merge`, `Courier::merge`) shows only on advice that starts "Safe to merge." It fetches the default branch and stops if that has commits the tested work doesn't. Then it runs `gh pr merge --match-head-commit` with the commit that was sent, never `--admin`. GitHub checks the commit at that moment, but main could still move in the second between the fetch and the merge. Whatever `gh` answers, the app reads the pull request again and believes only that.
- If main has moved, `Crew::renew` merges the pull request's commit onto the new main in a fresh copy, proves it like any finished work and pushes to the same branch. It needs this Mac's copy to match GitHub first. If the two changed the same lines, or the result fails, the pull request says so and stays yours.
- The app merges by itself (`trust.cpp`) only after you merged five in a row unchanged and said yes for that project. It uses the same path and the same advice as the button, only for pull requests opened after you said yes, and never in their first minute, since GitHub takes a moment to list its checks. An undo, or a merge whose files differ from what was tested, takes that away. "Stop merging" is one setting for every project, and cancels a merge that hasn't reached GitHub yet.
- `Courier` reads the checks on GitHub before every merge. A failed or running one stops it, and "Merge it" comes back when they pass. If the GitHub sign-in can't read checks, the app still notices merges but doesn't make any.
- After a merge, `after.cpp` compares main with what was tested. If they differ, it tests main against the commit before it. An undo starts only if main's newest commit is this merge.
- "Undo it" (`undo.cpp`) uses the merge commit GitHub reported, kept in the setting `landed:<project>`. `git merge-tree` first checks that it comes out cleanly, before any job exists. The revert then becomes a normal job whose files the app wrote, so nothing skips review. If GitHub added the commits one by one, the app can't tell which ones to take out, so it doesn't offer Undo. If the result matches the project as it was before the merge, apart from new things to try, its pull request can be called safe even though it removes checks (`Workspaces::restored`). Once an undo is merged, the first job counts as undone and you're asked what was wrong. An undo can't itself be undone.
- After a merge, the project is fast-forwarded if it is on the default branch with nothing unsaved. Finder's `.DS_Store` files don't count. Otherwise the app says to run `git pull`. Closing the pull request leaves the work out.

`tests/fake_gh.sh` and a local bare repository stand in for GitHub.

## Learning from corrections

A correction is saved when you ask for a change, or say what was wrong with work you left out or closed (`Crew::regret`). A plain Send back isn't one, because a check already caught that problem. Each keeps your words, the exact commit you turned down and the files it had changed. A hidden git reference (`refs/factory/correction-N`) keeps that commit available, and is never pushed.

- After each new correction, a bot looks for repeats (`Crew::ponder`). It sees only your words and the known lessons, and answers with numbers. The app ignores numbers it didn't send. Two of the same make a lesson, and you can also press "Always remember".
- Until a lesson has a check, every builder and reviewer in that project is told about it, whichever provider they use.
- "Make a check" adds a normal job. The app runs the new check on every version you turned down (`Exam::relive`). The output has to show the lesson's name, so failing for another reason doesn't count. If it catches none of them it isn't accepted. If it catches only some, that's your call. It also has to pass on the project as it is now.
- Once that job is in the project, the reminder stops, because the check does the work. If a later job trips it, the job's history and the lesson both say so.
- The job can't change `AGENTS.md`, `CLAUDE.md` or any hidden folder, like `.factory` and `.github`. Lessons stay in the project they came from.
- If the app can't run a project's tests, its lessons stay reminders.
- Commits you added to a pull request before merging it count too (`Courier::compare`, `Crew::noticed`). The app reads only commits on top of the exact one it sent, and skips merges. Their messages become your words, unless they say nothing, like "Update server.js". Then the job asks what was wrong. The commit the app sent stays pinned as `refs/factory/job-N`.
- Overruling a reviewer never teaches reviewers to look away. After three jobs on the same version of the rules, the app says so and links to the rule.

## What deserves a careful look

`risk.cpp` sorts a finished change with fixed rules: sign-in, payments, keys, stored data, packages, build files, the guide, existing tests, files outside the plan, and size. It reads file names and changed lines, never a bot's opinion. Each pull request names what it found. A change the app can't read completely says so instead of looking safe.

## Rules that check themselves

When a practice job finishes, `Crew::examine` saves the work, takes its fingerprint and goes through every Warn or Require rule that applies. Only bug fixes get "Fix the cause".

| Who checks | How |
|---|---|
| The app | The file check runs at once, for Practice only. |
| A different bot | `Errand` starts an agent in an empty folder and sends it the questions and the added lines, with their numbers. It is not told where the work is. It also sees up to 400 removed lines per file. Lines from files that usually hold secrets, or that look like a key, are hidden, and it is told so. |
| You | Your checklist, one step at a time. Ticks count only for the files as they were when you ticked. |
| Nobody | Dependency, mutation and proof checks have no tool yet, so they never pass. |

"Proof before done" asks one question per "done when" line. A job without any uses its goal.

The reviewer also gets up to 40 unchanged lines from elsewhere that use something the job changed or removed (`Workspaces::uses`). Names come from the changed lines and the function around them, so the list can miss some, and the reviewer is told that. Files that hold secrets, and lines with a key in them, are left out.

`readAnswer` treats a reviewer's reply as untrusted. No answer, two different answers, an unknown word or a crash never counts as a pass. For "Few comments", saying no only counts with a line that is really in the change. Other rules need a line or a reason. If the files change while they are read, the answers are out of date.

A reviewer must never have owned or worked on the job. If every bot has, the question goes to you. You can overrule a bot, but not the file check. Every answer is a new row in `findings`, which cannot be edited or deleted. The newest row counts, and only when its fingerprint matches the work.

Sending work back starts the same agent with the rule and the places that failed. The reviewer's own words are not passed on. Checks cut off when the app closes are marked as unfinished, and you choose when to run them again. Combined work gets the file check again, but bots do not read it a second time.

The Practice rules live in `jobs.sqlite` with the jobs. Rules opens that file next to its own, so they can be edited like any other project.

## Old copies

Only jobs that were added or left out are considered. Open jobs, open pull requests and `factory/` branches the app has no record of are never listed.

- A copy can be removed with others in one click only when its branch is contained in the branch you have checked out, and its folder has no unsaved, ignored or temporary files.
- Combined work counts as safe when every change in it is also in your project or in a job's own copy.
- Anything else is listed by name with what would be lost, and takes two clicks each.
- `Copy::seal` identifies what was shown. `Workspaces::purge` looks again and refuses if anything differs, if the folder was moved, or if its data folder is a link.

## Chief

Chief is an `Errand` too. It gets your words, the files you allowed and the names of the bots, and works in an empty folder. `readPlan` keeps only names, goals, agents, files, "done when" lines and the bug flag. Anything else in the reply is ignored, so Chief cannot name a rule, a version or a wider limit.

The suggestion is a draft in the `plan` setting. It survives closing the app, and adding the jobs clears it in the same transaction. `flaw` checks each draft when it is shown and again when you add it. One bad job stops the whole list. Files outside the ones you allowed are refused, and only you can change that limit. Suggested jobs then run like any others, with the project's rules and the same checks.

Every plan opens with one sentence saying what Chief understood. You can correct it, and Chief plans again with your wish, its last sentence and your corrections. The old plan is locked but kept until the new one arrives.

The usage a provider reports is saved as a note on the job, for work and for checks. `Crew::bill` adds it up. Missing numbers are shown as unknown.

For an update, Chief gets the status of each open job and must return the job, the status it claims and any finding behind it. `readUpdate` drops a claim that names an unknown job, a different status or someone else's finding, and the screen says how many were dropped. Claims disappear once the job moves on.
