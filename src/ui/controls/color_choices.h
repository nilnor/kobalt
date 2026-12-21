#pragma once
#include "ui/style/scale.h"
#include "ui/style/theme.h"
#include "support/strings.h"
#include <QAbstractButton>
#include <QHBoxLayout>
#include <QPainter>
#include <QVector>
#include <functional>

namespace kobalt::ui {
// One colour as a circle, as the highlight colours are. An invalid colour is
// none: an empty circle with a slash. The colour is the accessible name.
class ColorSwatch : public QAbstractButton
{
public:
    explicit ColorSwatch(QWidget *parent) : QAbstractButton(parent)
    {
        setCheckable(true);
        setFocusPolicy(Qt::NoFocus);
        setFixedHeight(px(76));
        setMinimumWidth(0);
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    }

    void setColor(const QColor &color)
    {
        value = color;
        const auto label = color.isValid() ? color.name(QColor::HexRgb).toUpper()
                                           : strings::get("header_footer.color_none");
        setText(label);
        setAccessibleName(label);
        update();
    }

    QColor color() const { return value; }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        const auto paper = palette().color(QPalette::Window);
        p.fillRect(rect(), isEnabled() && isDown() ? themeColors(this).pressedPaper : paper);
        p.setRenderHint(QPainter::Antialiasing);
        const auto ink = palette().color(QPalette::WindowText);
        const int pen = px(2), ring = px(5);
        const int inset = ring + (pen + 1) / 2 + px(2);
        const int diameter = qMax(px(24), qMin(px(48), qMin(width(), height()) - 2 * inset));
        const QRect chip((width() - diameter) / 2, (height() - diameter) / 2, diameter, diameter);
        p.setPen(QPen(ink, pen));
        p.setBrush(value.isValid() ? value : paper);
        p.drawEllipse(chip);
        if (!value.isValid()) {
            // None: a slash across the empty circle.
            const qreal reach = diameter * .35;
            p.drawLine(QPointF(chip.center()) + QPointF(-reach, reach),
                       QPointF(chip.center()) + QPointF(reach, -reach));
        }
        if (isChecked()) {
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(chip.adjusted(-ring, -ring, ring, ring));
            // The check contrasts with the colour it sits on.
            const bool light = !value.isValid() || value.lightness() > 140;
            const auto check = !value.isValid() ? ink
                    : light                     ? QColor(Qt::black)
                                                : QColor(Qt::white);
            const qreal scale = diameter / qreal(px(48));
            p.setPen(QPen(check, px(3) * scale, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            const QPointF c = chip.center();
            QPolygonF mark;
            mark << c + QPointF(-px(12), 0) * scale << c + QPointF(-px(3), px(10)) * scale
                 << c + QPointF(px(14), -px(13)) * scale;
            p.drawPolyline(mark);
        }
    }

private:
    QColor value;
};

// A row of swatches with one chosen. Presentation only: the owner saves the
// choice and passes it back with setSelected().
class ColorChoices : public QWidget
{
public:
    ColorChoices(const QString &name, const QVector<QColor> &colors, QWidget *parent)
        : QWidget(parent)
    {
        setObjectName(name);
        row = new QHBoxLayout(this);
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(0);
        setColors(colors);
        setFixedHeight(px(76));
    }

    std::function<void(QColor)> chosen;

    // Recolours the swatches in place and hides any left over. New swatches
    // are created only when a list is longer than any before it; they are
    // shown explicitly, since a row on a hidden card page would not show them.
    void setColors(const QVector<QColor> &colors)
    {
        while (swatches.size() < colors.size()) {
            auto *swatch = new ColorSwatch(this);
            row->addWidget(swatch);
            swatches.append(swatch);
            connect(swatch, &QAbstractButton::clicked, this, [this, swatch] {
                setSelected(swatch->color());
                if (chosen)
                    chosen(swatch->color());
            });
        }
        for (int index = 0; index < swatches.size(); ++index) {
            auto *swatch = swatches[index];
            const bool used = index < colors.size();
            const auto color = used ? colors[index] : QColor();
            swatch->setColor(color);
            // A hidden swatch keeps no name a caller could find.
            swatch->setObjectName(!used ? QString()
                                        : objectName() + "_"
                                                  + (color.isValid() ? color.name().mid(1)
                                                                     : QStringLiteral("none")));
            swatch->setVisible(used);
        }
        setSelected(selected);
    }

    void setSelected(const QColor &color)
    {
        selected = color.isValid() ? QColor(color.rgb()) : QColor();
        for (auto *swatch : swatches)
            swatch->setChecked(swatch->color() == selected);
    }

    QColor selectedColor() const { return selected; }

private:
    QHBoxLayout *row;
    QVector<ColorSwatch *> swatches;
    QColor selected;
};
} // namespace kobalt::ui
