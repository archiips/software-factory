#pragma once
#include <QtTest>
#undef QTRY_VERIFY
#undef QTRY_COMPARE
#define QTRY_VERIFY(what) QTRY_VERIFY_WITH_TIMEOUT(what, 30000)
#define QTRY_COMPARE(what, wanted) QTRY_COMPARE_WITH_TIMEOUT(what, wanted, 30000)
