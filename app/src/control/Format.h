#pragma once

#include <QString>

namespace scope {

// 0.0123, "V", 3 gives "12.3 mV". Chooses among micro, milli, no prefix and kilo.
QString formatValue(double value, const QString &unit, int significantDigits);

// The same without trailing zeros, for preset values: "10 mV", "2 V".
QString formatPreset(double value, const QString &unit);

} // namespace scope
