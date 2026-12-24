import QtQuick

QtObject {
    readonly property var rules: ["Few comments", "Fix the cause", "Tests pass", "Respect the structure", "Proof before done", "Tests catch mistakes", "Proven correct", "Second opinion"]
    readonly property var modes: ["Off", "Guide", "Warn", "Require"]
    readonly property var checks: ["No check", "Your checklist", "Automatic tests", "Dependency check", "Goal tracker", "Mutation run", "Proof tool", "A reviewer who didn't work on it"]
    readonly property var verdicts: ["Verified", "Blocked", "Waiting for proof", "Not verified"]
    readonly property var results: ["Passed", "Failed", "Not done yet", "Out of date", "Refused", "Check broke", "Checking", "Can't be checked", "Skipped"]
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
}
