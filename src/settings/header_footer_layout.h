#pragma once
#include <QJsonObject>
#include <QString>
#include <QVector>
#include <array>

namespace kobalt::headerfooter {
// What one slot shows. Saved layouts name fields by fieldValue.
enum class Field {
    Nothing,
    BookTitle,
    Author,
    Chapter,
    ChapterPage,
    BookPage,
    ChapterPagesLeft,
    ChapterAndPage,
    TitleAndPage,
    BatteryPercent,
    Battery,
    Time,
    ChapterTimeLeft,
    BookTimeLeft,
    ChapterPercent,
    BookPercent,
    BatteryWarning,
    BatteryPercentOnly,
    PageTurnTime,
    ChapterLoadTime,
    BookStatus,
    BookPagesLeft,
};
// Every field, for reading saved layouts.
inline constexpr Field fields[] = {
    Field::Nothing,          Field::BookTitle,       Field::Author,
    Field::Chapter,          Field::ChapterPage,     Field::BookPage,
    Field::ChapterPagesLeft, Field::ChapterAndPage,  Field::TitleAndPage,
    Field::BatteryPercent,   Field::Battery,         Field::Time,
    Field::ChapterTimeLeft,  Field::BookTimeLeft,    Field::ChapterPercent,
    Field::BookPercent,      Field::BatteryWarning,  Field::BatteryPercentOnly,
    Field::PageTurnTime,     Field::ChapterLoadTime, Field::BookStatus,
    Field::BookPagesLeft,
};
// The picker groups book details, the chapter and pages left, whole-book
// progress, device fields, described fields and performance times.
inline constexpr Field choosableFields[] = {
    Field::Nothing,       Field::BookTitle,      Field::Author,
    Field::Chapter,       Field::ChapterPage,    Field::ChapterPagesLeft,
    Field::BookPagesLeft, Field::ChapterPercent, Field::ChapterAndPage,
    Field::BookPage,      Field::BookPercent,    Field::TitleAndPage,
    Field::Time,          Field::BatteryPercent, Field::BatteryPercentOnly,
    Field::Battery,       Field::BatteryWarning, Field::ChapterTimeLeft,
    Field::BookTimeLeft,  Field::PageTurnTime,   Field::ChapterLoadTime,
    Field::BookStatus,
};

// The performance fields. The picker offers them only in debug mode; a
// layout that has one keeps it.
inline constexpr bool debugField(Field field)
{
    return field == Field::PageTurnTime || field == Field::ChapterLoadTime
            || field == Field::BookStatus;
}

inline constexpr bool batteryField(Field field)
{
    return field == Field::Battery || field == Field::BatteryPercent
            || field == Field::BatteryPercentOnly || field == Field::BatteryWarning;
}

// What the field list shows for the page turn time before the first turn.
inline constexpr qint64 samplePageTurnMilliseconds = 12;
// Battery warning shows the battery only below this percentage.
inline constexpr int batteryWarningBelow = 20;

// Slots 0 to 2 are the header's left, centre and right. Slots 3 to 5 are the footer's.
inline constexpr int slotCount = 6;

inline constexpr bool footerSlot(int slot)
{
    return slot >= 3;
}

enum class Preset { Default, AlternativeA, AlternativeB, Phone, Custom };
inline constexpr Preset presets[] = { Preset::Default, Preset::AlternativeA, Preset::AlternativeB,
                                      Preset::Phone, Preset::Custom };

// Both strips use the same sizes in 300 PPI pixels.
inline constexpr int smallSize = 24, mediumSize = 26, largeSize = 28, maximumSize = 48;
inline constexpr int maximumExtraHeight = 48;
inline constexpr qreal greyscaleOpacity = 0.60;
inline constexpr int offSize = smallSize - 1;
int legacySize(const QString &value);

// A colour as 0xffrrggbb, or none. Settings keep colours without Qt Gui;
// render/header_footer_colors.h converts them.
using Rgb = quint32;
inline constexpr Rgb noColor = 0;

struct SlotOptions
{
    bool uppercase = false;
    bool alignToMargin = false;
    bool greyscale = false;
    // Drawn only on colour displays. None uses the strip's text colour.
    Rgb color = noColor;
};

// Resolved slot configuration and independent text sizes.
struct Layout
{
    std::array<Field, slotCount> slotFields{};
    int headerSize = mediumSize, footerSize = mediumSize;
    int stripPadding = 0;
    bool headerEnabled = true, footerEnabled = true;
    // Each slot chooses its own case.
    std::array<bool, slotCount> uppercase{ { true, true, true, true, true, true } };
    std::array<bool, slotCount> alignToMargin{};
    std::array<bool, slotCount> greyscale{};
    std::array<Rgb, slotCount> colors{};
    SlotOptions slotOptions(int slot) const;
    void setSlotOptions(int slot, SlotOptions options);
    bool progressBar = true;
    // The bar sits along the bottom edge, or along the top edge when this is set.
    bool progressBarTop = false;
    // Ticks on the bar where chapters start.
    bool progressTicks = false;
    // A strip is drawn when enabled and one of its slots shows something.
    bool header() const;
    bool footer() const;
    bool operator==(const Layout &other) const;

    bool operator!=(const Layout &other) const { return !(*this == other); }
};

// Where the progress bar is drawn, if at all.
enum class BarEdge { None, Top, Bottom };

inline BarEdge progressEdge(const Layout &layout)
{
    return !layout.progressBar      ? BarEdge::None
            : layout.progressBarTop ? BarEdge::Top
                                    : BarEdge::Bottom;
}

// The preset is saved per book. Custom is one layout shared by every book.
inline constexpr auto presetKey = "header_footer";
inline constexpr auto customKey = "header_footer_custom";
inline constexpr auto textKey = "header_footer_text";
inline constexpr auto percentageFormatKey = "header_footer_percentage_format";

// Missing and invalid values keep the existing whole-percent display.
inline bool decimalPercentages(const QJsonObject &preferences)
{
    return preferences.value(percentageFormatKey).toString() == "decimal";
}

QJsonObject textSettings(const Layout &layout);

Layout presetLayout(Preset preset);
QString presetValue(Preset preset);
// An unknown value is Default.
Preset preset(const QString &value);
QString fieldValue(Field field);
// An unknown value is Nothing.
Field field(const QString &value);
QJsonObject toJson(const Layout &layout);
// Missing or unknown values keep the fallback's value.
Layout fromJson(const QJsonObject &object, const Layout &fallback);

struct Selection
{
    Preset preset = Preset::Default;
    Layout layout;
};

// The preset a book uses and the layout it draws. A book saved before presets
// existed has no preset. Its old header, footer, clock and progress bar
// settings select Default when they match the old defaults, and Custom otherwise. Custom is
// then the saved custom layout, or those old settings when none is saved yet.
Selection select(const QJsonObject &preferences, bool phone = false);
// The layout that the old header, footer, clock and progress bar settings describe.
Layout legacyLayout(const QJsonObject &preferences);
// The custom layout, or `fallback` when none is saved.
Layout customLayout(const QJsonObject &preferences, const Layout &fallback);

// The battery's colours by state. Low applies at or below the low level
// while not charging, and charging applies at any level.
enum class BatteryState { Normal, Low, Charging };
inline constexpr BatteryState batteryStates[] = { BatteryState::Normal, BatteryState::Low,
                                                  BatteryState::Charging };

struct BatteryColors
{
    // None falls back: a low or charging colour to the normal one, the
    // normal fill to the slot's text colour and an outline to the fill.
    Rgb fill = noColor, outline = noColor;

    bool operator==(const BatteryColors &other) const
    {
        return fill == other.fill && outline == other.outline;
    }

    bool operator!=(const BatteryColors &other) const { return !(*this == other); }
};

// Colours for both strips and the battery. They apply to every book and
// preset, and draw only on colour displays. None is the reader's own paper
// or ink.
struct Colors
{
    Rgb headerBackground = noColor, headerText = noColor, footerBackground = noColor,
        footerText = noColor;
    std::array<BatteryColors, 3> battery{};
    int lowBattery = batteryWarningBelow;

    Rgb background(bool footer) const { return footer ? footerBackground : headerBackground; }

    Rgb text(bool footer) const { return footer ? footerText : headerText; }

    const BatteryColors &batteryColors(BatteryState state) const
    {
        return battery[std::size_t(state)];
    }

    bool operator==(const Colors &other) const;

    bool operator!=(const Colors &other) const { return !(*this == other); }
};

inline constexpr auto colorsKey = "header_footer_colors";
QJsonObject toJson(const Colors &colors);
// Missing, unknown or invalid values are none.
Colors colorsFromJson(const QJsonObject &object);
Colors savedColors(const QJsonObject &preferences);
// A saved colour: #rrggbb, or empty for none.
QString colorValue(Rgb color);
Rgb color(const QJsonValue &value);

BatteryState batteryState(int battery, bool charging, int lowBattery);

// The choices the colour pickers offer. The first is none. They suit colour
// e-paper, which mutes colours and shows little colour in thin lines.
QVector<Rgb> textSwatches();
QVector<Rgb> backgroundSwatches();
QVector<Rgb> batterySwatches(BatteryState state);
QVector<Rgb> outlineSwatches(BatteryState state);
// The low battery levels the picker offers.
inline constexpr int lowBatteryLevels[] = { 10, 15, 20, 25, 30 };
} // namespace kobalt::headerfooter
