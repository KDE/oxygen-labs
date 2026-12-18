// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "capture.h"
#include <QHash>
#include <QTemporaryDir>
#include <functional>

class QPainter;
class QProcess;
class PageHeadings;

class Stack : public QObject
{
public:
    enum class Separators { Hidden, HeadingsOnly, All };
    Separators separators = Separators::All;
    bool separateTitles = true; // Older PNGs include the page name in the module pixels.
    int width = 880;
    static constexpr int floorLow = 120;
    static constexpr int floorHigh = 1200;
    HeightLimits limits;
    Appearance appearance;
    QList<Panel> panels;
    int completed = 0;
    int failed = 0;
    std::function<void()> changed;

    Stack();
    ~Stack() override;
    void loadPageHeadings();
    void start();
    int panelHeight(int index) const;
    int headerHeight(const QList<int> &indices, int row) const;
    void paintHeader(QPainter &painter, int index, int height) const;
    void paintPanel(QPainter &painter, int index) const;
    bool save(const QString &path, const QList<int> &indices, QString &error) const;
    bool open(const QString &path);

private:
    static constexpr int headingHeight = 36;
    static constexpr int dividerHeight = 13;
    static constexpr int titleHeight = 22;
    int pageTitleHeight(const Panel &panel) const;
    std::unique_ptr<PageHeadings> headings;
    QHash<QString, QImage> savedBands;
    int next = 0;
    QTemporaryDir directory;
    QSet<QProcess *> running;
    void schedule();
    void capture(int index, bool retry);
};
