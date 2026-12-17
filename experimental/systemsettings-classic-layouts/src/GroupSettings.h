// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <KCModule>
#include <KPluginMetaData>

KCModule *createGroupSettings(QWidget *parent, const QString &name, const QList<KPluginMetaData> &pages);
