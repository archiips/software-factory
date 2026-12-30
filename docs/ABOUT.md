[Home](../README.md) / Product brief

# About Software Factory

I want to open my Mac, see what my coding agents are doing across projects, and know which decision needs my attention. I want to leave a job running, return later, and see what changed, which checks ran and what remains uncertain.

This is a proposed first-person project brief for the owner. It assumes a single developer working locally. No personal biography is implied.

## A day in the office

You ask Chief to fix a broken signup flow. Chief proposes one owner and shows the repository and scope. You start the job. The bot takes a desk. Selecting it reveals the current action and a link to the working tree. A second bot from another project has finished without running tests. Its row says “Finished · unchecked.”

The first bot requests permission to run a command. Its hand goes up. The decision panel shows the exact command, directory and scope. You decline. The request closes, but the bot remains visible until the provider reports what happened next. Returning tomorrow, you can distinguish a declined request from a failed task.

## Product commitments

Build the Mac client with C++ and Qt 6. Use QML for the interface and evaluate Qt Quick 3D for the optional room. The operator chooses a provider per task. A persistent bot is a role, independent of model, account or session. Switching providers creates a new session with an explicit handoff. Earlier context stays private unless the operator selects material to share.

## My projects can have different standards

My library needs independent review. My prototype can accept a missing test runner as a visible warning. I can compare the two policies before starting work, change providers without losing the rules and open a finished task to see why it still needs review. The [engineering policy engine](POLICY.md) applies these choices per project. Only I can activate changes. Approving a change to engineering standards never grants an agent additional permissions.

## What each surface is for

- **Office** gives a quiet overview. Use original characters, pale surfaces, stable seats, restrained movement and readable labels. Group desks by project or specialty without changing permissions.
- **Mission Control** gives a searchable list with direct keyboard access to decisions. It must work without graphics acceleration.
- **Timeline** answers what changed and why. Keep execution, approval and verification events distinct.
- **Chief** summarizes evidence and suggests routing. Every job has a directly reachable owner. Chief cannot grant itself new permissions.

## Boundaries

The first usable release supports one local project and one session at a time. Codex and Claude Code are both initial targets. Each must demonstrate live start, status and outcome. Only providers with verified request handling offer in-app decisions. The office and simultaneous jobs follow. Codex and Claude Code are equal choices, and a project can use both. Other providers wait until these two match. Merging without me is something a project earns, for safe changes only, and I can undo it. Voice, billing, cloud sync, team accounts and unattended deployment remain out of scope.

Success means I can find the right blocked job, explain the consequence of an action, and verify the result without searching through chats. We will measure errors and time to a correct decision before expanding the office. [Acceptance scenarios](ACCEPTANCE.md)
