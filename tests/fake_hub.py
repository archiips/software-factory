#!/usr/bin/python3
import fcntl
import json
import os
import subprocess
import sys

here = os.path.dirname(os.path.abspath(sys.argv[0]))
hub = here + "/hub/me/shop.git"
args = sys.argv[1:]
what = " ".join(args[:2])


def git(*words):
    who = ["-c", "user.name=Hub", "-c", "user.email=hub@localhost"]
    done = subprocess.run(["/usr/bin/git", "-C", hub, *who, *words], capture_output=True, text=True)
    return done.stdout.strip() if done.returncode == 0 else ""


def after(name):
    return args[args.index(name) + 1]


def mood():
    try:
        with open(here + "/mood") as file:
            word = file.read()
    except OSError:
        return ""
    if word == "vanish" and what == "pr create":
        with open(here + "/mood", "w") as file:
            file.write("offline")
        return "lose"
    if word in ("refuse " + what, "lose " + what):
        os.remove(here + "/mood")
        return word.split()[0]
    return "refuse" if word == "offline" else ""


lock = open(here + "/lock", "w")
fcntl.flock(lock, fcntl.LOCK_EX)
now = mood()
if now == "refuse":
    sys.exit(1)
book = here + "/pulls"
pulls = json.load(open(book)) if os.path.exists(book) else []


def save():
    with open(book + ".new", "w") as file:
        json.dump(pulls, file)
    os.rename(book + ".new", book)


def tip(pull):
    return git("rev-parse", "--verify", "--quiet", "refs/heads/" + pull["branch"])


def one():
    return pulls[int(args[2].rsplit("/", 1)[1]) - 1]


if what == "repo view":
    print(json.dumps({"defaultBranchRef": {"name": "main"}, "viewerPermission": "ADMIN", "mergeCommitAllowed": True,
                      "squashMergeAllowed": True, "rebaseMergeAllowed": True}))
elif what == "pr create":
    branch = after("--head")
    if any(pull["branch"] == branch and pull["state"] == "OPEN" for pull in pulls):
        sys.exit(1)
    pulls.append({"branch": branch, "state": "OPEN", "made": None, "body": sys.stdin.read()})
    save()
    if now == "lose":
        sys.exit(1)
    print("file://%s/hub/me/shop/pull/%d" % (here, len(pulls)))
elif what == "pr edit":
    one()["body"] = sys.stdin.read()
    save()
elif what == "pr list":
    print(json.dumps([{"url": "file://%s/hub/me/shop/pull/%d" % (here, at + 1), "isCrossRepository": pull.get("fork", False)} for at, pull in enumerate(pulls)
                      if pull["branch"] == after("--head") and pull["state"] == "OPEN"]))
elif what in ("pr merge", "pr close"):
    pull = one()
    head = tip(pull)
    if pull["state"] != "OPEN":
        sys.exit(1)
    if what == "pr close":
        pull["state"] = "CLOSED"
        save()
        sys.exit(0)
    if "--match-head-commit" in args and after("--match-head-commit") != head:
        sys.exit(1)
    tree = git("merge-tree", "--write-tree", "main", head)
    if not tree:
        sys.exit(1)
    pull["made"] = git("commit-tree", tree, "-p", "main", "-p", head, "-m", "Merge")
    pull["head"] = head
    pull["state"] = "MERGED"
    git("update-ref", "refs/heads/main", pull["made"])
    save()
    with open(here + "/mains", "a") as file:
        file.write("%s %s %s\n" % (pull["made"], "app" if "--merge" in args else "you", head))
    if now == "lose":
        sys.exit(1)
elif what == "pr view":
    pull = one()
    made = {"oid": pull["made"]} if pull["made"] else None
    print(json.dumps({"mergeCommit": made, "state": pull["state"], "headRefName": pull["branch"], "baseRefName": "main",
                      "headRefOid": pull.get("head") or tip(pull), "number": pulls.index(pull) + 1,
                      "statusCheckRollup": []}))
else:
    sys.exit(1)
