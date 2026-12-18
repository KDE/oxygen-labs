// SPDX-License-Identifier: GPL-2.0-or-later
#include "widgetform.h"
#include <KLocalizedString>
#include <QBoxLayout>
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <utility>

using namespace Qt::StringLiterals;

// Reuse the live controls and their existing buddies, models and connections.
// WidgetForm handles column widths, section headings and narrow windows.
bool prepareCddbForm(QWidget *tab)
{
    auto *outer = qobject_cast<QVBoxLayout *>(tab->layout());
    auto *server = tab->findChild<QGroupBox *>(Qt::FindDirectChildrenOnly);
    auto *form = server ? qobject_cast<QFormLayout *>(server->layout()) : nullptr;
    auto *item = form && form->rowCount() ? form->itemAt(0, QFormLayout::FieldRole) : nullptr;
    auto *pair = item ? qobject_cast<QHBoxLayout *>(item->layout()) : nullptr;
    auto *name = form && form->rowCount() ? form->itemAt(0, QFormLayout::LabelRole) : nullptr;
    if (!outer || !pair || pair->count() != 3 || !name || !name->widget())
        return false;
    auto *host = qobject_cast<QLineEdit *>(pair->itemAt(0)->widget());
    auto *portLabel = qobject_cast<QLabel *>(pair->itemAt(1)->widget());
    auto *port = qobject_cast<QSpinBox *>(pair->itemAt(2)->widget());
    if (!host || !portLabel || !port)
        return false;

    auto *top = new QFormLayout;
    if (auto *mail = tab->findChild<QLineEdit *>(u"kcfg_emailAddress"_s)) {
        auto *line = tab->findChild<QHBoxLayout *>(u"horizontalLayout_5"_s);
        auto *label = tab->findChild<QLabel *>(u"textLabel1"_s);
        if (!line || !label || outer->indexOf(line) < 0) {
            delete top;
            return false;
        }
        outer->removeItem(line);
        delete line;
        top->addRow(label, mail);
    } else {
        for (auto *option : tab->findChildren<QCheckBox *>(Qt::FindDirectChildrenOnly)) {
            outer->removeWidget(option);
            top->setWidget(top->rowCount(), QFormLayout::FieldRole, option);
        }
        if (auto *separator = tab->findChild<QWidget *>(u"kseparator"_s))
            separator->hide();
        if (auto *parent = tab->findChild<QWidget *>(u"cacheLocationsParent"_s)) {
            if (auto *cache = parent->findChild<QGroupBox *>()) {
                parent->hide();
                outer->addWidget(cache);
            }
        }
    }
    outer->insertLayout(0, top);
    auto row = form->takeRow(0);
    auto *label = row.labelItem->widget();
    delete row.labelItem;
    delete row.fieldItem;
    form->insertRow(0, label, host);
    form->insertRow(1, portLabel, port);
    outer->setAlignment(Qt::AlignTop);
    return true;
}

namespace
{
// KConfig reads the radio group as one setting. Keep its ownership intact.
bool prepareHistory(QWidget *panel)
{
    auto *outer = qobject_cast<QVBoxLayout *>(panel->layout());
    auto *group = panel->findChild<QGroupBox *>(u"kcfg_whatToRemember"_s);
    auto *exclude = panel->findChild<QCheckBox *>(u"kcfg_blockedByDefault"_s);
    auto *row = panel->findChild<QHBoxLayout *>(u"horizontalLayout_1"_s);
    if (!outer || !group || !group->layout() || !exclude || !row || outer->indexOf(row) < 0
        || row->count() != 1 || row->indexOf(exclude) != 0)
        return false;
    group->setContentsMargins(0, 0, 0, 0);
    group->layout()->setContentsMargins(0, 0, 0, 0);
    outer->removeItem(row);
    delete row;
    auto *footer = new QFormLayout;
    footer->setWidget(0, QFormLayout::FieldRole, exclude);
    outer->addLayout(footer);
    return true;
}

bool prepareSpelling(QWidget *panel)
{
    auto *grid = qobject_cast<QGridLayout *>(panel->layout());
    auto *label = panel->findChild<QLabel *>(u"textLabel1"_s);
    auto *dictionary = panel->findChild<QComboBox *>(u"m_langCombo"_s);
    auto *languages = panel->findChild<QGroupBox *>(u"groupBox1"_s);
    auto *options = panel->findChild<QGroupBox *>(u"groupBox2"_s);
    auto *ignored = panel->findChild<QGroupBox *>(u"groupBox"_s);
    auto *warning = panel->findChild<QLabel *>(u"nobackendfound"_s);
    if (!grid || grid->count() != (warning ? 6 : 5) || !label || !dictionary || !languages || !options || !ignored)
        return false;
    auto *checks = options->layout();
    if (!checks || checks->count() == 0)
        return false;
    QList<QWidget *> buttons;
    for (int i = 0; i < checks->count(); ++i) {
        auto *check = qobject_cast<QCheckBox *>(checks->itemAt(i)->widget());
        if (!check)
            return false;
        buttons.append(check);
    }
    delete grid;
    auto *outer = new QVBoxLayout(panel);
    if (warning) {
        warning->setWordWrap(true);
        outer->addWidget(warning);
    }
    auto *first = new QFormLayout;
    first->addRow(label, dictionary);
    outer->addLayout(first);
    for (auto *group : {languages, options, ignored}) {
        group->setFlat(true);
        outer->addWidget(group);
    }
    delete checks;
    auto *form = new QFormLayout(options);
    for (auto *check : std::as_const(buttons))
        form->setWidget(form->rowCount(), QFormLayout::FieldRole, check);
    return true;
}

bool prepareEdges(QWidget *panel)
{
    auto *outer = qobject_cast<QVBoxLayout *>(panel->layout());
    auto *form = panel->findChild<QFormLayout *>(u"formLayout"_s);
    auto *info = panel->findChild<QLabel *>(u"infoLabel"_s);
    if (!outer || !form || !info || form->rowCount() != 10 || outer->indexOf(form) < 0)
        return false;
    for (int i = 5; i < form->rowCount(); ++i) {
        auto *label = form->itemAt(i, QFormLayout::LabelRole);
        auto *field = form->itemAt(i, QFormLayout::FieldRole);
        if (!label || !field || !label->widget() || !field->widget())
            return false;
    }
    panel->setMinimumSize(0, 0);
    info->setAlignment(Qt::AlignHCenter);
    // Keep the monitor's own geometry and pointer handling. The spacer in
    // the original form divides window tiling from desktop switching.
    const int index = outer->indexOf(form);
    outer->removeItem(form);
    form->removeRow(4);
    auto *edges = new QFormLayout;
    while (form->rowCount() > 4) {
        const auto row = form->takeRow(4);
        edges->addRow(row.labelItem->widget(), row.fieldItem->widget());
        delete row.labelItem;
        delete row.fieldItem;
    }
    auto *tiling = new QGroupBox(i18nc("@title:group", "Window tiling"), panel);
    auto *actions = new QGroupBox(i18nc("@title:group", "Screen edges"), panel);
    tiling->setFlat(true);
    actions->setFlat(true);
    tiling->setLayout(form);
    actions->setLayout(edges);
    outer->insertWidget(index, tiling);
    outer->insertWidget(index + 1, actions);
    return true;
}
}

QWidget *preparePanelForm(QWidget *page, const QString &id)
{
    if (id == u"kcm_recentFiles")
        return prepareHistory(page) ? page : nullptr;
    const bool spelling = id == u"kcm_spellchecking";
    auto *panel = page->findChild<QWidget *>(spelling ? u"SonnetConfigUI"_s : u"KWinScreenEdgesConfigUI"_s);
    if (!panel || !(spelling ? prepareSpelling(panel) : prepareEdges(panel)))
        return nullptr;
    page->layout()->setContentsMargins(0, 0, 0, 0);
    return panel;
}
