// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <QString>
class QFont;
class QObject;
class QQmlEngine;
class QWidget;

QFont sectionFont(QFont font, const QObject *metrics);
bool prepareAudioForm(QWidget *page);
bool prepareCddbForm(QWidget *tab);
QWidget *preparePanelForm(QWidget *page, const QString &id);
void attachWidgetForm(QWidget *page, QQmlEngine *engine, const QString &id, const QString &iconName = {});
