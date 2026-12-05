#pragma once
#include <QColor>
#include <QJsonObject>
#include <QString>
#include <QVector>
#include <array>

namespace kobalt::headerfooter {
// The text of a page total. An estimated one shows with a mark, such as
// ~300.
QString pageTotal(int pages, bool estimated);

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

struct SlotOptions
{
    bool uppercase = false;
    bool alignToMargin = false;
    bool greyscale = false;
    // Drawn only on colour displays. Invalid uses the strip's text colour.
    QColor color;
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
    std::array<QColor, slotCount> colors{};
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
    // Invalid falls back: a low or charging colour to the normal one, the
    // normal fill to the slot's text colour and an outline to the fill.
    QColor fill, outline;

    bool operator==(const BatteryColors &other) const
    {
        return fill == other.fill && outline == other.outline;
    }

    bool operator!=(const BatteryColors &other) const { return !(*this == other); }
};

// Colours for both strips and the battery. They apply to every book and
// preset, and draw only on colour displays. An invalid colour is none: the
// reader's own paper or ink.
struct Colors
{
    QColor headerBackground, headerText, footerBackground, footerText;
    std::array<BatteryColors, 3> battery{};
    int lowBattery = batteryWarningBelow;

    QColor background(bool footer) const { return footer ? footerBackground : headerBackground; }

    QColor text(bool footer) const { return footer ? footerText : headerText; }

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
QString colorValue(const QColor &color);
QColor color(const QJsonValue &value);

BatteryState batteryState(int battery, bool charging, int lowBattery);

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
// The fill and outline of a battery drawn in a slot with `slotInk`.
BatteryColors batteryInks(const Colors &colors, const QColor &slotInk, int battery, bool charging,
                          bool dark);

// The choices the colour pickers offer. The first is none. They suit colour
// e-paper, which mutes colours and shows little colour in thin lines.
QVector<QColor> textSwatches();
QVector<QColor> backgroundSwatches();
QVector<QColor> batterySwatches(BatteryState state);
QVector<QColor> outlineSwatches(BatteryState state);
// The low battery levels the picker offers.
inline constexpr int lowBatteryLevels[] = { 10, 15, 20, 25, 30 };

// What the reader knows about the book and the device. Pages count from 1.
// A negative estimate has no time to show. `learningPace` marks an estimate
// that still needs reading history, or the native fallback's learning delay.
struct Values
{
    QString title, author, chapter, time;
    QString matterPage, printedPage;
    bool useScreens = false;
    int chapterPage = 0, chapterPages = 0, page = 0, pages = 0;
    // True for a total that is an estimate. It shows with a mark.
    bool pagesEstimated = false, chapterPagesEstimated = false;
    // The percent of the book that is read, when the book has no page
    // numbers: the engine has the text of only a part of it. Each page
    // field then shows its percent form in the same place: the book page
    // shows "N% read", pages left in the chapter shows "N% left", and a
    // page beside a name shows a percent. Negative when the page numbers
    // are known. chapterPercentTenths is the same for the chapter, or
    // negative when it is not known.
    int percentTenths = -1, chapterPercentTenths = -1;
    bool chapterPagesPending = false;
    int battery = -1;
    bool charging = false;
    // False on hosts that hide device status, such as the desktop app. It
    // hides the battery; the time still shows.
    bool deviceStatus = true;
    qint64 chapterMilliseconds = -1, bookMilliseconds = -1;
    bool learningPace = false;
    bool approximateTime = false;
    bool decimalPercentages = false;
    // How long the last page turn took, from the accepted tap to the new
    // page image, and how long the engine took to load the last chapter or
    // part of a chapter. Negative when not known: before the first turn, and
    // for the chapter load when the engine has the whole book.
    qint64 pageTurnMilliseconds = -1, chapterLoadMilliseconds = -1;
    // The Book status field: whether the whole book is laid out, how far
    // its build is in percent (-1 when none runs), how long the whole book
    // took from the opening or the last new layout (-1 when not known), and
    // whether its build failed.
    bool wholeBook = false;
    int wholeBookPercent = -1;
    qint64 wholeBookMilliseconds = -1;
    bool wholeBookFailed = false;
};

// One slot's text, and a battery icon drawn after it when `batteryIcon` is set.
struct Content
{
    QString text;
    // Keep the combined chapter field's parts so fitting can preserve its page count.
    QString chapterTitle, chapterPosition;
    bool batteryIcon = false;
    int battery = -1;
    bool charging = false;

    bool empty() const { return text.isEmpty() && !batteryIcon; }

    bool operator==(const Content &other) const
    {
        return text == other.text && chapterTitle == other.chapterTitle
                && chapterPosition == other.chapterPosition && batteryIcon == other.batteryIcon
                && battery == other.battery && charging == other.charging;
    }

    bool operator!=(const Content &other) const { return !(*this == other); }
};

Content content(Field field, const Values &values, bool uppercase);
// A page count alone, such as 5 / 33, which is drawn with half-width spaces.
bool pageCount(Field field);

QString fieldLabel(Field field, bool useScreens = false);
// A line that explains a field whose name does not, or an empty string.
QString fieldDescription(Field field);
QString slotLabel(int slot);
QString presetLabel(Preset preset);
} // namespace kobalt::headerfooter
