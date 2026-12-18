// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <QQuickWidget>

class QToolBar;

class Guides : public QQuickWidget
{
public:
    explicit Guides(QWidget *parent);
    void addTools(QToolBar *tools);
    void place(const QRect &area, qreal scale);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void leaveEvent(QEvent *) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    class Overlay;
    Overlay *overlay;
    void drawGuides(QPainter &painter);
    enum Anchor { Start, Middle, End };
    struct Line {
        Qt::Orientation orientation;
        int offset;
        Anchor anchor = Start;
    };
    QList<Line> lines;
    qreal scale = 1;
    int dragging = -1;
    int grabOffset = 0;
    int span(Qt::Orientation orientation) const;
    int pixel(const Line &line) const;
    int hit(QPoint point) const;
    void add(Qt::Orientation orientation, int value);
    void enterPosition(Qt::Orientation orientation, int index = -1);
    void reset();
    void clear();
};
