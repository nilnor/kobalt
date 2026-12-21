#pragma once
#include "settings/header_footer_layout.h"
#include <QColor>
#include <QVector>
#include <array>

namespace kobalt::headerfooter {
// A saved colour as Qt draws it: none is an invalid QColor.
inline QColor qColor(Rgb color)
{
    return color ? QColor::fromRgb(color) : QColor();
}

inline Rgb rgb(const QColor &color)
{
    return color.isValid() ? Rgb(color.rgb() | 0xff000000u) : noColor;
}

QVector<QColor> qColors(const QVector<Rgb> &colors);

// Dark mode keeps hues but swaps the page's colours: a background becomes a
// deep shade of itself, and a grey or black ink becomes its light opposite,
// as the reader's own ink does. Coloured inks stay as they are.
QColor darkBackground(const QColor &color);
QColor darkInk(const QColor &color);

// The resolved colours of one strip. `ink` and `paper` are the reader's own.
struct StripInks
{
    QColor paper;
    std::array<QColor, 3> inks;
};

StripInks stripInks(const Layout &layout, const Colors &colors, bool footer, bool dark,
                    const QColor &ink, const QColor &paper);

// The resolved fill and outline of a battery.
struct BatteryInks
{
    QColor fill, outline;
};

// The fill and outline of a battery drawn in a slot with `slotInk`.
BatteryInks batteryInks(const Colors &colors, const QColor &slotInk, int battery, bool charging,
                        bool dark);
} // namespace kobalt::headerfooter
