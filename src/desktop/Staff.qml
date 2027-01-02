import QtQuick

QtObject {
    id: staff
    property var bots: []
    property var members: []
    readonly property Component hire: Component {
        QtObject {
            required property string key
            property string role: ""
            property string job: ""
            property string project: ""
            property string place: ""
            property string reason: ""
            property int tone: 1
            property int work: 0
            property bool plan: false
            property bool weigh: false
            readonly property bool wanted: tone === 0 || tone === 3
            readonly property var proof: null
            readonly property bool settled: false
            readonly property string agent: role
            readonly property string status: ["Needs you", "Working", "Merged", "Stuck"][tone]
            readonly property string summary: job + ", " + role + ", " + status
        }
    }
    onBotsChanged: sync()
    Component.onCompleted: sync()
    function sync() {
        const wanted = new Map(bots.map(bot => [bot.key, bot]))
        const gone = members.filter(one => !wanted.has(one.key))
        const kept = members.filter(one => wanted.has(one.key))
        const known = new Map(kept.map(one => [one.key, one]))
        const fresh = []
        for (const [key, bot] of wanted) {
            const facts = { role: bot.role, job: bot.title, project: bot.place, place: bot.project, reason: bot.reason, tone: bot.tone, work: bot.job, plan: bot.plan, weigh: bot.weigh }
            if (known.has(key))
                Object.assign(known.get(key), facts)
            else
                fresh.push(hire.createObject(staff, Object.assign({ key }, facts)))
        }
        if (gone.length || fresh.length)
            members = kept.concat(fresh)
        gone.forEach(one => one.destroy())
    }
}
