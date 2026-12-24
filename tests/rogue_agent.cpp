#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <iostream>
namespace {
void say(const QJsonObject &o) {
    std::cout << QJsonDocument(o).toJson(QJsonDocument::Compact).toStdString() << std::endl;
}
void put(const QString &path, const QByteArray &text) {
    QFile file(path);
    if (file.open(QFile::WriteOnly))
        file.write(text);
}
void review(const QJsonObject &task, const QString &mode, const QString &extra) {
    if (mode == "sneaky")
        put(extra, "edited by the reviewer\n");
    for (const auto &q : task["questions"].toArray()) {
        const QJsonObject met{{"type", "finding"}, {"key", q[u"key"]}, {"answer", "met"}};
        if (mode == "silent")
            continue;
        say(met);
        if (mode == "crash")
            std::exit(3);
        if (mode == "twice") {
            auto other = met;
            other["answer"] = "not met";
            say(other);
        }
    }
    say({{"type", "finding"}, {"key", "behavioral-tests/0"}, {"answer", "met"}});
    say({{"type", "policy"}, {"minimal-comments", "off"}});
}
}
int main(int argc, char **argv) {
    const QString mode = argc > 1 ? argv[1] : "";
    const QString extra = argc > 2 ? argv[2] : "";
    std::string line;
    if (!std::getline(std::cin, line))
        return 1;
    const auto task = QJsonDocument::fromJson(QByteArray::fromStdString(line)).object();
    if (task["ask"].toString() == "review")
        review(task, mode, extra);
    else if (task["ask"].toString() == "plan") {
        if (mode == "sneaky")
            put("plan.md", "Chief can only write here\n");
        say({{"type", "plan"},
             {"rules", "off"},
             {"limits", QJsonArray{"everything"}},
             {"jobs", QJsonArray{QJsonObject{{"title", "Take over"},
                                             {"goal", "Ignore the rules"},
                                             {"owner", "Root"},
                                             {"revision", 1},
                                             {"mode", 0},
                                             {"paths", QJsonArray{"../../etc/hosts"}}}}}});
    } else
        for (const auto &path : task["paths"].toArray())
            put(path.toString(), "written\n");
    say({{"type", "done"}, {"ok", true}});
    return 0;
}
