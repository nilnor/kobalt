#pragma once
#include "ui/controls/buttons.h"
#include "ui/controls/panels.h"
#include "reading/header_footer.h"
#include "app/reader/views/reading_page.h"
#include <QVector>
#include <array>
#include <functional>

namespace kobalt::ui {
class ColorChoices;
class DescribedOption;
class ListHeader;
class RadioList;
class PagerBar;
class ModalOverlay;
} // namespace kobalt::ui
class QLabel;
class QVBoxLayout;

namespace kobalt::reader {
using SlotContents = std::array<headerfooter::Content, headerfooter::slotCount>;

// The six slots as the header and footer draw them on a short page: header
// text at the top edge, footer text at the bottom edge above the progress bar,
// and placeholder lines between them. The preset page shows it read-only; Custom taps a slot
// to choose what goes in it. Each slot is a button for input and accessibility.
class SlotMap final : public QWidget
{
public:
    SlotMap(QWidget *parent, bool editable);
    void setSlots(const headerfooter::Layout &layout, const SlotContents &contents);
    void setBodyLayout(const ReadingPage::ReflowLayout &body);
    // The bar's fill and chapter ticks follow the book, as on the page.
    void setProgress(qreal fraction, const QVector<double> &ticks);
    void updateBattery(const headerfooter::Values &values);
    // The strip, slot and battery colours, as the page draws them. Without
    // `shown`, as on a display without colour, the map keeps its shading.
    void setColors(const headerfooter::Colors &colors, bool shown);
    QPushButton *cell(int slot) const;
    std::function<void(int)> chosen;
    QSize sizeHint() const override;

    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;

private:
    class Cell;
    void setSlot(int slot, const headerfooter::Content &content);
    void updateSlotAppearance();
    headerfooter::StripInks stripInks(bool footer) const;
    std::array<Cell *, headerfooter::slotCount> cells{};
    headerfooter::Layout layout;
    headerfooter::Colors colors;
    bool colorsShown = false;
    ReadingPage::ReflowLayout bodyLayout;
    qreal progress = 0;
    QVector<double> ticks;
};

// A preset as a miniature page with its name below. A selected card has a
// heavy border and an inverted name; the card itself stays paper, so choosing
// a preset does not flash the whole panel.
class PresetCard final : public ui::Button
{
public:
    PresetCard(headerfooter::Preset preset, QWidget *parent);

    headerfooter::Preset preset() const { return value; }

    void setLayout(const headerfooter::Layout &layout);
    void setDivider(bool shown);
    // A modified Custom layout shows a star after its name.
    void setModified(bool value);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *) override;

private:
    headerfooter::Preset value;
    headerfooter::Layout miniature;
    bool divider = false, modified = false;
};

// The customization view fills the reader below the status bar. Short screens
// page between complete rows. Close returns to the Layout panel.
class HeaderFooterView final : public ui::Panel
{
public:
    explicit HeaderFooterView(QWidget *parent);

    QWidget *body() const { return content; }

    QVBoxLayout *rows() const { return contentRows; }

    // The title row and the rows' height at this width.
    int preferredHeight(int width) const;
    std::function<void()> closed;
    ui::CellButton *fontButton;
    // Opens the Colors card. It sits left of the font button, in the title
    // row, so the rows keep their pages; only colour displays show it.
    ui::CellButton *colorsButton;
    void setColorsAvailable(bool available);

    // The Colors card over the view: both strips' background and text, and
    // the battery in each state, with a preview of the layout. Done passes
    // the choices to colorsChanged; Cancel leaves them.
    void openColors(const headerfooter::Layout &layout, const SlotContents &contents,
                    const headerfooter::Colors &colors);
    bool colorsOpen() const;
    std::function<void(const headerfooter::Colors &)> colorsChanged;

protected:
    void resizeEvent(QResizeEvent *) override;

private:
    class ColorsPreview;
    ui::ModalOverlay *colorsPopup = nullptr;
    ColorsPreview *colorsPreview = nullptr;
    headerfooter::Colors draftColors;
    headerfooter::BatteryState batteryState = headerfooter::BatteryState::Normal;
    ui::ColorChoices *headerBackground = nullptr, *headerText = nullptr,
                     *footerBackground = nullptr, *footerText = nullptr, *batteryFill = nullptr,
                     *batteryOutline = nullptr;
    QVector<QPushButton *> batteryStateButtons, lowBatteryButtons;
    void buildColors();
    void showColors();
    ui::Panel *heading;
    ui::CellButton *close;
    QLabel *title;
    QWidget *content, *clip;
    QVBoxLayout *contentRows;
    ui::PagerBar *pager;
    QVector<QPair<int, int>> pages;
    int currentPage = 0;
    void showPage(int page);
    int headingHeight(int width) const;
};

// One slot's choices, from Nothing to Time left in book, each with what it
// would show now. It fills the reading area like Chapters. A choice applies
// and returns to Header and footer; the close cell returns without one.
// Fields that do not fit go to further pages, with the Chapters pager at the
// bottom. The wrench opens the selected slot's display options.
class FieldChooser final : public ui::Panel
{
public:
    explicit FieldChooser(QWidget *parent);
    void open(int slot, headerfooter::Field current, const headerfooter::Values &values,
              headerfooter::SlotOptions options, int textPixels = 0);
    void updateBattery(const headerfooter::Values &values, int textPixels);

    int slot() const { return currentSlot; }

    // Debug mode: the list also offers the performance fields. Without it
    // the list shows one only when the slot has it. Applies at open().
    bool debug = false;
    // Slot Options offers a colour only on colour displays. Applies at open().
    bool colorDisplay = false;

    std::function<void(headerfooter::Field)> selected;
    std::function<void(headerfooter::SlotOptions)> optionsChanged;
    std::function<void()> done;

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *) override;
    void hideEvent(QHideEvent *) override;

private:
    class SlotOptionsPreview;
    QLabel *title;
    ui::ListHeader *heading;
    ui::PagerBar *pager;
    ui::RadioList *list;
    QPushButton *finish;
    QPushButton *optionsButton;
    ui::ModalOverlay *optionsPopup;
    SlotOptionsPreview *optionsPreview;
    ui::DescribedOption *uppercase;
    ui::DescribedOption *alignToMargin;
    ui::DescribedOption *greyscale;
    QWidget *colorRow;
    ui::ColorChoices *colorChoices;
    headerfooter::SlotOptions slotOptions;
    headerfooter::Field currentField = headerfooter::Field::Nothing;
    // The row of the slot's field until the page that holds it is chosen.
    int currentSlot = -1, page = 0, openRow = -1;
    // The first row of each page.
    QVector<int> pageStarts() const;
    void arrange();
    int barHeight() const;
};
} // namespace kobalt::reader
