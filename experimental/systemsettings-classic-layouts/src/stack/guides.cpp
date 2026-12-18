// SPDX-License-Identifier: GPL-2.0-or-later
#include "guides.h"
#include <QApplication>
#include <QContextMenuEvent>
#include <QInputDialog>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QQuickPaintedItem>
#include <QToolBar>
#include <QToolButton>

using namespace Qt::StringLiterals;

static int coordinate(Qt::Orientation orientation, QPoint point)
{
    return orientation == Qt::Vertical ? point.x() : point.y();
}

// Keep the guides in the same compositing pass as the transparent KCMs,
// above both their controls and the QWidget pages underneath.
class Guides::Overlay : public QQuickPaintedItem
{
public:
    explicit Overlay(Guides *owner)
        : guides(owner)
    {
    }

    void paint(QPainter *painter) override { guides->drawGuides(*painter); }

private:
    Guides *guides;
};

Guides::Guides(QWidget *parent)
    : QQuickWidget(parent)
    , overlay(new Overlay(this))
{
    setAttribute(Qt::WA_AlwaysStackOnTop);
    setClearColor(Qt::transparent);
    setResizeMode(QQuickWidget::SizeRootObjectToView);
    setContent({}, nullptr, overlay);
    setMouseTracking(true);
    hide();
    reset();
}

void Guides::addTools(QToolBar *tools)
{
    auto *button = new QToolButton;
    button->setText(u"Guides"_s);
    button->setIcon(QIcon::fromTheme(u"draw-line"_s));
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    button->setPopupMode(QToolButton::MenuButtonPopup);
    button->setCheckable(true);
    button->setToolTip(
        u"Turn off Interact to move guides. Drag outside to remove.\nDouble-click to add a vertical guide. Shift+double-click adds a horizontal one."_s);
    connect(button, &QToolButton::toggled, this, &QWidget::setVisible);
    auto *menu = new QMenu(button);
    menu->addAction(u"Add vertical guide…"_s, this, [this, button] {
        button->setChecked(true);
        enterPosition(Qt::Vertical);
    });
    menu->addAction(u"Add horizontal guide…"_s, this, [this, button] {
        button->setChecked(true);
        enterPosition(Qt::Horizontal);
    });
    menu->addSeparator();
    menu->addAction(u"Reset guides"_s, this, [this, button] {
        reset();
        button->setChecked(true);
    });
    menu->addAction(u"Clear guides"_s, this, &Guides::clear);
    button->setMenu(menu);
    tools->addWidget(button);
}

void Guides::place(const QRect &area, qreal zoom)
{
    if (scale != zoom) {
        scale = zoom;
        overlay->update();
    }
    setGeometry(area);
}

int Guides::span(Qt::Orientation orientation) const
{
    return qMax(1, qRound((orientation == Qt::Vertical ? width() : height()) / scale));
}

int Guides::pixel(const Line &line) const
{
    const int size = span(line.orientation);
    if (line.anchor == Middle)
        return size / 2;
    return qBound(0, line.anchor == End ? size - line.offset : line.offset, size - 1);
}

int Guides::hit(QPoint point) const
{
    int best = -1, distance = 6;
    for (int i = lines.size() - 1; i >= 0; --i) {
        const auto &line = lines[i];
        const int d = qAbs(coordinate(line.orientation, point) - qRound(pixel(line) * scale));
        if (d < distance) {
            distance = d;
            best = i;
        }
    }
    return best;
}

void Guides::drawGuides(QPainter &painter)
{
    for (int i = 0; i < lines.size(); ++i) {
        const auto &line = lines[i];
        const int pos = qRound(pixel(line) * scale);
        const QLine segment = line.orientation == Qt::Vertical ? QLine(pos, 0, pos, height()) : QLine(0, pos, width(), pos);
        // The gaps in the blue dashes are white, so there is always a mark
        // visible against light, dark and colored regions of a module.
        painter.setPen(QPen(Qt::white, i == dragging ? 3 : 1));
        painter.drawLine(segment);
        painter.setPen(QPen(QColor(0, 102, 178), 1, i == dragging ? Qt::SolidLine : Qt::DashLine));
        painter.drawLine(segment);
    }
    if (dragging < 0)
        return;
    const auto &line = lines[dragging];
    const int pos = qRound(pixel(line) * scale);
    const auto text = QString::number(pixel(line)) + u" px"_s;
    const int w = painter.fontMetrics().horizontalAdvance(text) + 12;
    const int h = painter.fontMetrics().height() + 6;
    const auto box = visibleRegion().boundingRect();
    const int x = line.orientation == Qt::Vertical ? pos : box.left();
    const int y = line.orientation == Qt::Vertical ? box.top() : pos;
    QRect label(qMin(x + 8, box.right() - w - 4), qMin(y + 8, box.bottom() - h - 4), w, h);
    painter.fillRect(label, QColor(0, 103, 158));
    painter.setPen(Qt::white);
    painter.drawText(label, Qt::AlignCenter, text);
}

void Guides::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;
    dragging = hit(event->pos());
    if (dragging < 0)
        return;
    const auto &line = lines[dragging];
    grabOffset = coordinate(line.orientation, event->pos()) - qRound(pixel(line) * scale);
    overlay->update();
}

void Guides::mouseMoveEvent(QMouseEvent *event)
{
    const int index = dragging >= 0 ? dragging : hit(event->pos());
    if (index < 0) {
        if (testAttribute(Qt::WA_SetCursor))
            unsetCursor();
        return;
    }
    auto &line = lines[index];
    const auto cursorShape = line.orientation == Qt::Vertical ? Qt::SizeHorCursor : Qt::SizeVerCursor;
    if (cursor().shape() != cursorShape)
        setCursor(cursorShape);
    if (dragging >= 0) {
        line.offset = qBound(0, qRound((coordinate(line.orientation, event->pos()) - grabOffset) / scale), span(line.orientation) - 1);
        line.anchor = Start;
        overlay->update();
    }
}

void Guides::mouseReleaseEvent(QMouseEvent *event)
{
    if (dragging < 0 || event->button() != Qt::LeftButton)
        return;
    if (!rect().contains(event->pos()) || !parentWidget()->rect().contains(mapToParent(event->pos())))
        lines.removeAt(dragging);
    dragging = -1;
    unsetCursor();
    overlay->update();
}

void Guides::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;
    const int index = hit(event->pos());
    if (index >= 0) {
        enterPosition(lines[index].orientation, index);
        return;
    }
    const auto orientation = event->modifiers().testFlag(Qt::ShiftModifier) ? Qt::Horizontal : Qt::Vertical;
    add(orientation, qRound(coordinate(orientation, event->pos()) / scale));
}

void Guides::contextMenuEvent(QContextMenuEvent *event)
{
    if (dragging >= 0)
        return;
    const auto point = event->pos();
    const int index = hit(point);
    QMenu menu(this);
    if (index >= 0) {
        menu.addAction(u"Move guide…"_s, this, [this, index] { enterPosition(lines[index].orientation, index); });
        menu.addAction(u"Remove guide"_s, this, [this, index] {
            lines.removeAt(index);
            unsetCursor();
            overlay->update();
        });
        menu.addSeparator();
    }
    menu.addAction(u"Add vertical guide here"_s, this, [this, point] { add(Qt::Vertical, qRound(point.x() / scale)); });
    menu.addAction(u"Add horizontal guide here"_s, this, [this, point] { add(Qt::Horizontal, qRound(point.y() / scale)); });
    menu.addSeparator();
    menu.addAction(u"Reset guides"_s, this, &Guides::reset);
    menu.addAction(u"Clear guides"_s, this, &Guides::clear);
    menu.exec(event->globalPos());
}

void Guides::wheelEvent(QWheelEvent *event)
{
    // Pass the gesture to the scroll area instead of an embedded KCM.
    QWheelEvent wheel(mapToParent(event->position()), event->globalPosition(), event->pixelDelta(), event->angleDelta(),
        event->buttons(), event->modifiers(), event->phase(), event->inverted(), event->source(), event->pointingDevice());
    QApplication::sendEvent(parentWidget(), &wheel);
    event->accept();
}

void Guides::leaveEvent(QEvent *)
{
    if (dragging < 0)
        unsetCursor();
}

void Guides::enterPosition(Qt::Orientation orientation, int index)
{
    const int value = index >= 0 ? pixel(lines[index]) : span(orientation) / 3;
    bool ok;
    const int position = QInputDialog::getInt(this, u"Guide position"_s,
        orientation == Qt::Vertical ? u"Pixels from the left"_s : u"Pixels from the top of the view"_s, value, 0,
        span(orientation) - 1, 1, &ok);
    if (!ok)
        return;
    if (index >= 0) {
        lines[index] = { orientation, position };
        overlay->update();
    } else {
        add(orientation, position);
    }
}

void Guides::add(Qt::Orientation orientation, int value)
{
    for (const auto &line : lines)
        if (line.orientation == orientation && pixel(line) == value)
            return;
    lines.append({ orientation, value });
    overlay->update();
}

void Guides::reset()
{
    clear();
    lines = { { Qt::Vertical, 18 }, { Qt::Vertical, 0, Middle }, { Qt::Vertical, 18, End } };
}

void Guides::clear()
{
    lines.clear();
    dragging = -1;
    unsetCursor();
    overlay->update();
}
