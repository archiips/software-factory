#include "walk.hpp"
#include <QRegularExpression>
#include <QUuid>
namespace live {
using policy::Result;
namespace {
constexpr int patience = 60000;
QString quoted(QString text) {
    return "'" + text.replace("'", "'\\''") + "'";
}
QString called(const Command &command) {
    return command.kind == "npm" ? "npm run --silent " + command.target + " --" : command.target;
}
QString recipe(const Command &command, const std::vector<Act> &acts, const QString &mark) {
    QString text;
    for (const auto &act : acts) {
        if (act.kind != Act::run)
            continue;
        QStringList words;
        for (const auto &word : spelled(act.what).value_or(QStringList{}))
            words.append(quoted(word));
        text += "printf '\\n" + mark + "\\n'; /bin/sh -c " + quoted(called(command) + " \"$@\"") +
                " run " + words.join(' ') + " </dev/null 2>&1; printf '\\n" + mark + " %s\\n' \"$?\"\n";
    }
    return text;
}
QString even(const QString &text) {
    return text.simplified().toCaseFolded();
}
}
void Walk::drill() {
    const auto &features = journey.guide.features;
    looking = !journey.apart && first.isEmpty();
    for (; !looking && page < features.size(); ++page) {
        const auto &feature = features[page];
        if (all.size() == page)
            all.push_back({feature.file,
                           feature.title,
                           Result::missing,
                           0,
                           static_cast<int>(feature.acts.size()),
                           {},
                           feature.trouble});
        if (feature.trouble.isEmpty())
            break;
    }
    if (page == features.size())
        return wrap();
    mark = QUuid::createUuid().toString(QUuid::Id128);
    auto order = journey.order;
    order.command = {
        "run",
        recipe(*journey.guide.start,
               looking ? std::vector{Act{Act::run, "--help", {}, "run --help"}} : features[page].acts,
               mark),
        {},
        {}};
    if (journey.packages)
        order.installed = journey.keep;
    stage = Stage::trying;
    limits.patience = qMin(limits.patience, patience);
    host(order);
}
void Walk::drilled() {
    static const QRegularExpression color("\x1b\\[[0-9;?]*[A-Za-z]");
    const auto parts = QString(cell->everything()).remove(color).split("\n" + mark);
    const bool late = cell->outcome().how == Ran::late;
    const auto screen = [&](qsizetype at, const QString &line) {
        const auto code = parts.value(at + 1).section('\n', 0, 0).trimmed();
        return QJsonObject{{"ran", line},
                           {"text", parts.value(at).trimmed().left(4000)},
                           {"ended", code.isEmpty() ? "it had to be stopped"
                                     : code == "0"  ? "without an error"
                                                    : "with error " + code}};
    };
    if (looking) {
        first = screen(1, "run --help");
        return drill();
    }
    const auto &acts = journey.guide.features[page].acts;
    auto &now = all[page];
    now.result = Result::pass;
    now.note.clear();
    now.done = 0;
    qsizetype at = -1;
    for (const auto &act : acts) {
        now.step = act.line;
        if (act.kind == Act::run) {
            at += 2;
            now.screen = screen(at, act.line);
            if (parts.size() <= at + 1)
                now.note =
                    late ? "It took too long, so it was stopped." : "It stopped before it was done.";
        } else if (even(now.screen["text"].toString()).contains(even(act.what)) !=
                   (act.kind == Act::see))
            now.note = act.kind == Act::see ? "It never appeared." : "It's still there.";
        if (!now.note.isEmpty()) {
            now.result = Result::fail;
            break;
        }
        ++now.done;
    }
    if (now.result == Result::pass || !doubted.insert(page).second)
        ++page;
    drill();
}
}
