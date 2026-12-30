#pragma once
#include "hand.hpp"
#include <QJsonArray>
namespace live {
inline const Hand &relay() {
    static const Hand hand{"Relay",
                           "relay login",
                           [](const Brief &brief, const Room &) {
                               return Order{{"go", brief.model.isEmpty() ? QString("r1") : brief.model}};
                           },
                           [](const QJsonObject &frame, const Room &, Heard &heard) {
                               if (frame["k"] == "do")
                                   heard.steps.append(frame["v"].toString());
                               else if (frame["k"] == "end") {
                                   heard.finished = true;
                                   heard.answer = frame["v"].toObject();
                                   heard.read = frame["in"].toInt(-1);
                                   heard.wrote = frame["out"].toInt(-1);
                               }
                           },
                           [](const QString &) {
                               return QList<QJsonObject>{{{"type", "model"},
                                                          {"id", "r1"},
                                                          {"name", "Relay One"},
                                                          {"about", "Made up."},
                                                          {"efforts", QJsonArray{"low"}}}};
                           },
                           nullptr,
                           [] { return QStringList{}; }};
    return hand;
}
}
