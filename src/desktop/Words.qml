import QtQuick

QtObject {
    readonly property var rules: ["Few comments", "Fix the cause", "Tests pass", "Respect the structure", "Proof before done", "Tests catch mistakes", "Proven correct", "Second opinion"]
    readonly property var modes: ["Off", "Guide", "Warn", "Require"]
    readonly property var checks: ["No check", "Your checklist", "Automatic tests", "Dependency check", "Goal tracker", "Mutation run", "Proof tool", "A different bot"]
    readonly property var verdicts: ["Verified", "Blocked", "Waiting for proof", "Not verified"]
    readonly property var results: ["Passed", "Failed", "Not done yet", "Out of date", "Refused", "Check broke", "Checking", "Can't be checked", "Skipped", "Not sure"]
    readonly property var steps: ["Check the comments", "Show what caused the bug", "Run the tests", "Check the structure", "Prove every goal", "Run the mutation check", "Run the proof tool", "Get a second opinion"]
    readonly property var repairs: ["Fix the comments", "Fix the real cause", "Fix the failed tests", "Fix the structure", "Fix the goal that failed", "Fix the missed mistakes", "Fix the failed proof", "Resolve the review"]
    function verdict(proof: var): string {
        if (!proof)
            return "No rules yet"
        const warnings = (proof.rules ?? []).filter(entry => entry.mode === 2 && entry.result !== 0).length
        return verdicts[proof.verdict] + (warnings ? ", " + warnings + (warnings === 1 ? " warning" : " warnings") : proof.warning ? ", with a warning" : "")
    }
    function next(proof: var): string {
        if (!proof || proof.next < 0)
            return "Nothing"
        const rule = proof.rules.find(entry => entry.rule === proof.next)
        return rule.result === 1 ? repairs[proof.next] : steps[proof.next]
    }
    readonly property var troubles: ({ strayed: "It changed files it wasn't given.", broken: "Something in it isn't right yet.", ruleless: "The rules it started with are gone.", lost: "It stopped before it finished.", failed: "It couldn't finish.", held: "It paused, and can carry on.", asking: "The reviewer isn't sure, so it's up to you.", ticking: "Your checklist is waiting.", permit: "The app needs your OK before it runs the tests.", unchecked: "It's done, but nobody has checked it." })
    function many(count: int, word: string): string {
        return count + " " + word + (count === 1 ? "" : "s")
    }
    function why(need: var): string {
        return need.kind === "job" ? need.reason || (troubles[need.standing] ?? "") : need.kind === "pull" ? need.advice || "A pull request is waiting for your review." : need.kind === "plan" ? "Chief planned " + many(need.count, "job") + ". Nothing starts until you say so." : need.kind === "ready" ? many(need.count, "job") + " done and checked." : "Put together. Your project hasn't changed yet."
    }
    function doing(job: var): string {
        return ({ waiting: "waiting to start", paused: "paused", working: "a builder is on it" })[job.standing] ?? (job.stage === 1 ? "a tester is trying it" : "a reviewer is reading it")
    }
}
