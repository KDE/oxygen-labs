// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <KCModule>
#include <functional>
#include <QPersistentModelIndex>

class ModuleView;
enum class GroupScope { Group, Section };
using OpenGroupPage = std::function<void(const QString &)>;
KCModule *createGroupSettings(ModuleView *parent, const QString &name, const QList<QPersistentModelIndex> &pages,
                              OpenGroupPage openPage,
                              GroupScope scope, const QString &iconName);
