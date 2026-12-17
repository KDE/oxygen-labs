// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <KCModule>
#include <functional>
#include <KPluginMetaData>

class ModuleView;
using OpenGroupPage = std::function<void(const QString &)>;
KCModule *createGroupSettings(ModuleView *parent, const QString &name, const QList<KPluginMetaData> &pages, OpenGroupPage openPage);
