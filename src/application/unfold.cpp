#include "crew.hpp"
#include <algorithm>
namespace live {
using office::Work;
std::pair<QString, QString> Crew::origin(const Work &w) const {
    if (const auto space = spaces.find(w.space))
        return {space->tree, space->base};
    const auto place = home(w.project);
    for (const auto &one : landings(w.project))
        if (one.jobs.contains(w.id) && !one.commit.isEmpty())
            return {place, one.commit + "^1.." + one.commit};
    for (const auto &pull : w.project == project ? pulls : recorded(w.project))
        if (pull.jobs.contains(w.id) && !pull.head.isEmpty())
            if (const auto load = outgoing(place, post); load && !load->base.isEmpty())
                return {place, load->base + "..." + pull.head};
    return {};
}
void Crew::unfold(int id) {
    opened.clear();
    const auto found = std::ranges::find(works, id, &Work::id);
    if (found == works.end())
        return publish();
    const auto [place, range] = origin(*found);
    const auto pages = range.isEmpty() ? std::nullopt : spaces.pages(place, range);
    QVariantList files;
    for (const auto &page : pages.value_or(std::vector<Page>{})) {
        QVariantList lines;
        for (const auto &one : page.lines)
            lines.append(QVariantMap{{"kind", QString(QChar(one.kind))},
                                     {"at", one.kind == '-' ? one.was : one.now},
                                     {"text", one.text}});
        files.append(QVariantMap{{"file", page.file},
                                 {"made", page.made},
                                 {"gone", page.gone},
                                 {"guarded", page.guarded},
                                 {"unreadable", page.unreadable},
                                 {"cut", page.cut},
                                 {"added", page.added},
                                 {"removed", page.removed},
                                 {"lines", lines}});
    }
    opened = {{"job", id}, {"known", pages.has_value()}, {"files", files}};
    publish();
}
}
