#include "control/Format.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace scope {
namespace {

struct Scaled {
    double value;
    QString suffix;
};

Scaled scale(double value, const QString &unit, int significantDigits)
{
    struct Prefix {
        double factor;
        QStringView symbol;
    };
    static constexpr std::array<Prefix, 4> kPrefixes{{{1e-6, u"µ"}, {1e-3, u"m"}, {1.0, u""}, {1e3, u"k"}}};

    // Round first, so 999.96 with 4 digits becomes 1.000 k and not 1000.
    const double magnitude = std::abs(value);
    std::size_t chosen = value == 0.0 ? 2 : 0;
    if (value != 0.0) {
        const double digits = std::ceil(std::log10(magnitude) + 1e-12);
        const double unitInLastPlace = std::pow(10.0, digits - significantDigits);
        const double rounded = std::round(magnitude / unitInLastPlace) * unitInLastPlace;
        while (chosen + 1 < kPrefixes.size() && rounded >= kPrefixes[chosen + 1].factor * (1 - 1e-9))
            ++chosen;
    }
    return {value / kPrefixes[chosen].factor,
            QStringLiteral(" %1%2").arg(kPrefixes[chosen].symbol, unit)};
}

} // namespace

QString formatValue(double value, const QString &unit, int significantDigits)
{
    const Scaled scaled = scale(value, unit, significantDigits);
    const double magnitude = std::abs(scaled.value);
    int decimals = significantDigits - 1;
    for (double limit = 10.0; decimals > 0; limit *= 10.0, --decimals) {
        // Compare the value as it will be printed: 9.996 prints as 10.0.
        if (magnitude < limit - 0.5 * std::pow(10.0, -decimals))
            break;
    }
    return QString::number(scaled.value, 'f', decimals) + scaled.suffix;
}

QString formatPreset(double value, const QString &unit)
{
    const Scaled scaled = scale(value, unit, 3);
    return QString::number(scaled.value, 'g', 3) + scaled.suffix;
}

} // namespace scope
