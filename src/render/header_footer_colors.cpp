#include "header_footer_colors.h"

namespace kobalt::headerfooter {
QVector<QColor> qColors(const QVector<Rgb> &colors)
{
    QVector<QColor> result;
    result.reserve(colors.size());
    for (const auto color : colors)
        result.append(qColor(color));
    return result;
}

QColor darkBackground(const QColor &color)
{
    if (!color.isValid())
        return color;
    // A quarter of full lightness keeps the hue visible on colour e-paper
    // without glaring beside the dark page.
    constexpr int deepest = 64;
    const auto hsl = color.toHsl();
    return QColor::fromHsl(hsl.hslHue(), hsl.hslSaturation(), qMin(hsl.lightness(), deepest))
            .toRgb();
}

QColor darkInk(const QColor &color)
{
    if (!color.isValid())
        return color;
    // Greys and black follow the page's ink; colours keep their hue.
    constexpr int grey = 48;
    const auto hsl = color.toHsl();
    if (hsl.hslSaturation() >= grey)
        return color;
    return QColor::fromHsl(hsl.hslHue(), hsl.hslSaturation(), 255 - hsl.lightness()).toRgb();
}

StripInks stripInks(const Layout &layout, const Colors &colors, bool footer, bool dark,
                    const QColor &ink, const QColor &paper)
{
    const auto shown = [dark](Rgb color, const QColor &fallback) {
        return !color ? fallback : dark ? darkInk(qColor(color)) : qColor(color);
    };
    StripInks result;
    const auto background = qColor(colors.background(footer));
    result.paper = !background.isValid() ? paper : dark ? darkBackground(background) : background;
    const auto text = shown(colors.text(footer), ink);
    const int first = footer ? 3 : 0;
    for (int slot = 0; slot < 3; ++slot)
        result.inks[slot] = shown(layout.colors[first + slot], text);
    return result;
}

BatteryInks batteryInks(const Colors &colors, const QColor &slotInk, int battery, bool charging,
                        bool dark)
{
    const auto &normal = colors.batteryColors(BatteryState::Normal);
    const auto &state = colors.batteryColors(batteryState(battery, charging, colors.lowBattery));
    const auto chosen = [dark](Rgb first, Rgb second) {
        const auto color = qColor(first ? first : second);
        return dark ? darkInk(color) : color;
    };
    BatteryInks result;
    result.fill = chosen(state.fill, normal.fill);
    if (!result.fill.isValid())
        result.fill = slotInk;
    result.outline = chosen(state.outline, normal.outline);
    if (!result.outline.isValid())
        result.outline = result.fill;
    return result;
}
} // namespace kobalt::headerfooter
