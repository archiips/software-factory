#pragma once
#include "store.hpp"
#include <QVariantMap>
namespace office {
void enrollSamples(Store &);
void assignSamples(Store &, const Rows &);
QVariantMap assess(const Store &, const Rows &);
}
