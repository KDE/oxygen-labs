// SPDX-License-Identifier: GPL-2.0-or-later
#include "privacy.h"
#include <QApplication>
#include <QPainter>
#include <QQuickItem>
#include <QQuickWidget>
#include <QSet>

using namespace Qt::StringLiterals;

bool maskPage(const QString &id)
{
    // Only keep pixels for known generic control pages. New plugins, device
    // and account lists, custom content and Info Center default to masked.
    static const QSet<QString> generic { u"kcm_kwinscreenedges"_s, u"kcm_kwinscreenedges_x11"_s, u"kcm_kwintouchscreen"_s,
        u"kcm_kwintouchscreen_x11"_s, u"kcm_virtualkeyboard"_s, u"kwincompositing"_s, u"kcm_netpref"_s, u"kcm_animations"_s,
        u"kcm_animations_x11"_s, u"kcm_qtquicksettings"_s, u"kcm_style"_s, u"kcm_kwindecoration"_s, u"kcm_kwindecoration_x11"_s,
        u"kcm_fonts"_s, u"kcm_notifications"_s, u"kcm_kwinoptions"_s, u"kcm_kwinoptions_x11"_s, u"kcm_kwintabbox"_s,
        u"kcm_kwintabbox_x11"_s, u"kcm_kwin_effects"_s, u"kcm_kwin_effects_x11"_s, u"kcm_workspace"_s, u"kcm_krunnersettings"_s,
        u"kcm_kwinxwayland"_s, u"kcm_feedback"_s, u"kcm_updates"_s };
    return !generic.contains(id);
}

namespace
{
// Reconstruct only approximate layout. Never sample pixels, string values,
// model roles, checked states, current selections or images on these pages.
void placeholder(QPainter &painter, QRectF bounds, bool text)
{
    if (bounds.width() < 4 || bounds.height() < 4)
        return;
    if (text) {
        const auto center = bounds.center().y();
        bounds.setWidth(qMin(bounds.width(), qBound(24., int(bounds.width() / 32.) * 32., 192.)));
        bounds.setHeight(8);
        bounds.moveTop(center - 4);
    } else {
        bounds.adjust(1, 1, -1, -1);
    }
    painter.setOpacity(text ? .19 : .10);
    painter.drawRoundedRect(bounds, 4, 4);
}

void quickLayout(QPainter &painter, QQuickItem *item, const QRectF &clip)
{
    if (!item || !item->isVisible() || item->opacity() == 0 || clip.isEmpty())
        return;
    const auto bounds = item->mapRectToScene(item->boundingRect());
    const auto visible = bounds.intersected(clip);
    const bool text = item->inherits("QQuickText");
    if (text || item->inherits("QQuickImage") || item->inherits("QQuickTextInput") || item->inherits("QQuickTextEdit")
        || item->inherits("QQuickAbstractButton") || item->inherits("QQuickComboBox") || item->inherits("QQuickSlider")
        || item->inherits("QQuickSpinBox") || item->inherits("QQuickIconImage")) {
        placeholder(painter, visible, text);
        return;
    }
    const auto childClip = item->clip() ? visible : clip;
    for (auto *child : item->childItems())
        quickLayout(painter, child, childClip);
}
}

QImage maskedPanel(const QSize &size, QWidget *host)
{
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    const auto palette = qApp->palette();
    image.fill(Qt::transparent);
    const auto ink = palette.color(QPalette::WindowText);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    if (host) {
        painter.save();
        painter.setClipRect(image.rect().adjusted(0, 27, 0, 0));
        painter.setPen(Qt::NoPen);
        painter.setBrush(ink);
        for (auto *widget : host->findChildren<QWidget *>()) {
            if (!widget->isVisibleTo(host))
                continue;
            const auto origin = widget->mapTo(host, QPoint());
            if (auto *view = qobject_cast<QQuickWidget *>(widget)) {
                painter.save();
                painter.translate(origin);
                quickLayout(painter, view->rootObject(), view->rect());
                painter.restore();
                continue;
            }
            const bool text = widget->inherits("QLabel");
            if (text || widget->inherits("QAbstractButton") || widget->inherits("QAbstractSpinBox") || widget->inherits("QComboBox")
                || widget->inherits("QLineEdit") || widget->inherits("QAbstractItemView") || widget->inherits("QTextEdit")
                || widget->inherits("QPlainTextEdit") || widget->inherits("QAbstractSlider"))
                placeholder(painter, QRect(origin, widget->size()), text);
        }
        painter.restore();
    }

    painter.setPen(ink);
    auto font = painter.font();
    font.setPixelSize(12);
    painter.setFont(font);
    const auto label = u"Personal details hidden"_s;
    const auto area = QRect(16, 0, size.width() - 32, 27);
    painter.setOpacity(.72);
    painter.drawText(area, Qt::AlignVCenter | Qt::AlignRight, label);
    painter.end();
    return image;
}
