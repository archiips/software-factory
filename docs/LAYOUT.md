[Plan](PLAN.md) · [Architecture](ARCHITECTURE.md)

# The new layout

Agreed on 1 January 2027. Built before the beta, so the beta checks run on it.

## Why

Decisions are spread over projects, and you have to open each one to find them. The app should open on what needs you, in every project, and make deciding quick.

## What we considered

| Way | Result |
| --- | --- |
| Restyle the pages we have | Looks calmer, but you still search for decisions |
| Sidebar, one list of decisions, one page to decide on | **Chosen** |
| Copy the bot roles and chat from the picture that started this | Chief already hands out the work, and the office has more character |

## The parts

1. **Needs you.** The first page. Every project's decisions, each with its reason. Below it, only the jobs that are still moving. When nothing needs you, it shows what was merged since you last looked.
   - *Merge it* appears only when the app calls a change safe. Everything else gets *Look*.
2. **Look.** One page per decision. Proof comes first, then what was tested, then the files changed.
   - The proof is pictures before and now. Without pictures: what the tool printed, the test that failed before and passes now, or the changed lines.
   - If nobody could try it, it says so in orange and isn't called safe. Never an empty picture box.
   - A file opens in a panel from the right. Click a line to ask the bot for a change. *Edit it yourself* opens your own editor, and the app checks the work again after you save.
   - There's no editor in the app. An edit cancels the proof, and your own editor is better.
3. **Sidebar.** Needs you, Office, projects, then only the bots that are working or need you. Rules and Live checks at the bottom. Long lists are shortened, and it folds away in small windows. List moves inside Office.
4. **Office with your real bots.** Each one sits with its project, and walks to the front with a hand up when it needs you. Click it to open its job. The samples and their timeline show only until you add a project.
5. **Remembered decisions.** Chief never waits for an answer. It plans with its best guess and shows the question beside the plan. Agree and the answer is kept for the project. Pick something else and it plans again. Skip it and nothing is kept. Every bot gets the answers, and you can change or forget each one under *Remembered*.

**Names.** A bot is called by what it does: Chief, Builder, Tester or Reviewer, next to the job it's on. First names like Ada said nothing, because the same bot builds one job and reviews another. The app still keeps track of who did what, so nobody reviews their own work.

**Pointing.** You can point at what you mean: a line of code, a spot on a picture, or a line in the list of tests. What you pointed at goes to the builder with your words. It also works after the pull request is open: the app builds the change in a fresh copy, checks it again and updates the same pull request.

After the beta: bugs planted in your projects to see if their tests notice, and blind trials of old and new bot instructions.

## Limits

- Merging still follows every rule in [phase 08](phases/08.md). The list never adds a shortcut.
- A pull request is rechecked at the moment you merge it, so an old line in the list can't merge the wrong thing.
- Fonts, bots and the office stay as they are.
