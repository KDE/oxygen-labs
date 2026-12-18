// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <KPluginMetaData>
#include <QImage>
#include <QMap>
#include <QPointer>
#include <QWidget>
#include <memory>

struct HeightLimits {
    int minimum = 320;
    int maximum = 0; // Zero means that the content decides the full height.

    int apply(int natural) const
    {
        const int h = qMax(minimum, natural);
        return maximum ? qMin(h, maximum) : h;
    }
};

enum class FormFit { Adapted, Page, Detail, Other };

struct Panel {
    FormFit formFit() const;
    KPluginMetaData meta;
    QString id, title, icon;
    QString category;
    QString section;
    QString heading() const { return section.isEmpty() ? category : section; }
    QString kind;
    QString failure;
    QImage image;
    QImage savedTitle; // Top form heading from a reopened capture.
    bool maskedByWorker = false;
    int naturalHeight = 0;
};

QList<Panel> inventory();
QList<Panel> byLayout(QMap<QString, Panel> modules);
struct Appearance {
    QString style;
    QString scheme;
    bool backgrounds = true;
};

void applyTheme(const Appearance &appearance);
int renderPanel(const KPluginMetaData &meta, const QString &path, int width, HeightLimits limits, bool backgrounds);

class QQmlEngine;
class QQuickItem;

class PanelHost : public QWidget
{
public:
    PanelHost(const KPluginMetaData &meta, bool backgrounds, QSize initialSize, QWidget *parent = nullptr);
    void setBackgrounds(bool enabled);
    void setInteractive(bool enabled);
    ~PanelHost() override;
    QString measure(int &naturalHeight) const;
    bool valid() const { return page != nullptr; }

private:
    std::shared_ptr<QQmlEngine> engine;
    QWidget *page = nullptr;
    QList<std::pair<QPointer<QWidget>, Qt::FocusPolicy>> focusPolicies;
    bool quick = false;
    bool backgrounds;
    QList<std::pair<QPointer<QQuickItem>, qreal>> surfaces;
    void collectBackgrounds(QQuickItem *root);
};
