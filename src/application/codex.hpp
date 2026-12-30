#pragma once
#include "hand.hpp"
namespace live {
QList<QJsonObject> codexModels(const QByteArray &catalog);
const Hand &codex();
}
