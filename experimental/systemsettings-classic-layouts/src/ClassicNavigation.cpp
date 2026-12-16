// SPDX-License-Identifier: GPL-2.0-or-later

#include "ClassicNavigation.h"
#include "MenuItem.h"
#include "MenuModel.h"
#include "MenuProxyModel.h"
#include "ModuleView.h"
#include "SidebarMode.h"

#include <KCategorizedView>
#include <KCategoryDrawer>
#include <KConfigGroup>
#include <KLocalizedString>
#include <KPluginMetaData>
#include <KSharedConfig>

#include <algorithm>

#include <QActionGroup>
#include <QApplication>
#include <QBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QShortcut>
#include <QStyledItemDelegate>
#include <QToolBar>
#include <QToolButton>
#include <QTreeView>

using namespace Qt::StringLiterals;

namespace
{
class ClassicFilter final : public QSortFilterProxyModel
{
public:
    explicit ClassicFilter(SidebarMode *controller)
        : QSortFilterProxyModel(controller)
        , m_controller(controller)
    {
    }

    QVariant data(const QModelIndex &index, int role) const override
    {
        switch (role) {
        case Qt::FontRole:
            if (m_controller->defaultsIndicatorsVisible() && index.data(MenuModel::DefaultIndicatorRole).toBool()) {
                auto font = QApplication::font();
                font.setBold(true);
                return font;
            }
            break;
        case Qt::DecorationRole: {
            // Use the original Oxygen artwork where the Plasma 6 icon names
            // would fall through to a different theme.
            if (QIcon::themeName().compare(u"oxygen", Qt::CaseInsensitive) == 0) {
                static const QHash<QString, QString> names{
                    {u"preferences-desktop-theme-global"_s, u"preferences-desktop-theme"_s},
                    {u"preferences-system-disks"_s, u"drive-harddisk"_s},
                    {u"preferences-desktop-touchscreen"_s, u"input-tablet"_s},
                };
                const auto name = names.value(index.data(MenuModel::IconNameRole).toString());
                if (!name.isEmpty() && QIcon::hasThemeIcon(name)) {
                    return QIcon::fromTheme(name);
                }
            }
            break;
        }
        default:
            break;
        }
        return QSortFilterProxyModel::data(index, role);
    }

private:
    SidebarMode *const m_controller;
};

// KCategorizedView expects a flat model. In particular, it cannot handle the
// tree's child-row removals during live searches. Keep the menu indexes for
// activation, rebuilding only the small list of top-level entries.
class Sections final : public QAbstractListModel
{
public:
    enum {
        MenuIndexRole = Qt::UserRole + 50
    };
    Sections(QAbstractItemModel *menu, QObject *parent)
        : QAbstractListModel(parent)
        , m_menu(menu)
    {
        connect(menu, &QAbstractItemModel::modelReset, this, &Sections::refresh);
        connect(menu, &QAbstractItemModel::layoutChanged, this, &Sections::refresh);
        const auto rowsChanged = [this](const QModelIndex &parent) {
            if (!parent.isValid()) {
                refresh();
            }
        };
        connect(menu, &QAbstractItemModel::rowsInserted, this, rowsChanged);
        connect(menu, &QAbstractItemModel::rowsRemoved, this, rowsChanged);
        connect(menu, &QAbstractItemModel::dataChanged, this, [this] {
            if (!m_rows.isEmpty()) {
                Q_EMIT dataChanged(index(0), index(m_rows.size() - 1));
            }
        });
        refresh();
    }
    int rowCount(const QModelIndex &parent) const override
    {
        return parent.isValid() ? 0 : m_rows.size();
    }
    QVariant data(const QModelIndex &index, int role) const override
    {
        if (!index.isValid() || index.row() >= m_rows.size()) {
            return {};
        }
        const auto &entry = m_rows.at(index.row());
        switch (role) {
        case MenuIndexRole:
            return QModelIndex(entry.index);
        case KCategorizedSortFilterProxyModel::CategoryDisplayRole:
            return m_titles.at(entry.section);
        case KCategorizedSortFilterProxyModel::CategorySortRole:
            return entry.section;
        case Qt::ToolTipRole: {
            auto item = entry.index.data(MenuModel::MenuItemRole).value<MenuItem *>();
            if (!item) {
                return {};
            }
            QStringList pages;
            for (int i = 0; i < m_menu->rowCount(entry.index); ++i) {
                pages << m_menu->index(i, 0, entry.index).data().toString();
            }
            return pages.isEmpty() ? item->comment() : pages.join(u'\n');
        }
        default:
            return entry.index.data(role);
        }
    }

private:
    enum Section {
        Common,
        Workspace,
        Network,
        Hardware,
        Administration
    };
    const QStringList m_titles{i18n("Common Appearance and Behavior"),
                               i18n("Workspace Appearance and Behavior"),
                               i18n("Network and Connectivity"),
                               i18n("Hardware"),
                               i18n("System Administration")};
    struct Entry {
        Section section;
        QPersistentModelIndex index;
    };
    QAbstractItemModel *const m_menu;
    QList<Entry> m_rows;

    static Section sectionFor(MenuItem *item)
    {
        const auto &category = item->parent()->category();
        const auto id = item->metaData().pluginId();
        if (category == u"network" || id == u"kcm_bluetooth" || id == u"kcm_kdeconnect") {
            return Network;
        }
        if (category == u"workspace" || item->category() == u"windowmanagement" || id == u"kcm_wallpaper" || id.startsWith(u"kcm_animations")
            || id == u"kcm_activities" || id == u"kcm_nighttime" || id == u"kcm_access") {
            return Workspace;
        }
        if (category == u"hardware" || category == u"input-devices") {
            return Hardware;
        }
        if (id == u"kcm_users") {
            return Common;
        }
        if (item->parent()->isSystemsettingsRootCategory() || category == u"appearance" || category == u"applications" || category == u"personalization"
            || category == u"regionalsettings") {
            return Common;
        }
        return Administration;
    }

    void refresh()
    {
        // KCategorizedView rebuilds its geometry on insertion, not on reset.
        beginResetModel();
        m_rows.clear();
        endResetModel();
        if (!m_menu->rowCount()) {
            return;
        }
        beginInsertRows({}, 0, m_menu->rowCount() - 1);
        for (int row = 0; row < m_menu->rowCount(); ++row) {
            const auto idx = m_menu->index(row, 0);
            auto item = idx.data(MenuModel::MenuItemRole).value<MenuItem *>();
            m_rows.append({item && item->parent() ? sectionFor(item) : Administration, idx});
        }
        std::stable_sort(m_rows.begin(), m_rows.end(), [](const Entry &a, const Entry &b) {
            return a.section < b.section;
        });
        endInsertRows();
    }
};

// Based on KDE's icons/CategoryDrawer.cpp, before the 2018 gradient removal.
// SPDX-FileCopyrightText: 2009 Rafael Fernández López <ereslibre@kde.org>
class OxygenDrawer final : public KCategoryDrawer
{
public:
    using KCategoryDrawer::KCategoryDrawer;

    int leftMargin() const override
    {
        return 7;
    }
    int rightMargin() const override
    {
        return 7;
    }
    int categoryHeight(const QModelIndex &, const QStyleOption &option) const override
    {
        return option.fontMetrics.height() + 14;
    }

    void drawCategory(const QModelIndex &index, int, const QStyleOption &option, QPainter *p) const override
    {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        auto bounds = option.rect;
        bounds.setHeight(categoryHeight(index, option));
        p->translate(bounds.topLeft());
        if (option.direction == Qt::RightToLeft) {
            p->translate(bounds.width(), 0);
            p->scale(-1, 1);
        }

        // Recessed corner, with a second light edge just inside the shadow.
        const int w = bounds.width();
        const int h = bounds.height();
        QPainterPath edge;
        edge.moveTo(0.5, h);
        edge.lineTo(0.5, 3.5);
        edge.quadTo(0.5, 0.5, 3.5, 0.5);
        edge.lineTo(w, 0.5);
        auto fill = edge;
        fill.lineTo(w, h);
        fill.closeSubpath();
        QColor shade = option.palette.window().color();
        shade.setAlphaF(0.42);
        QLinearGradient down(0, 0, 0, h);
        down.setColorAt(0, shade);
        down.setColorAt(1, Qt::transparent);
        p->fillPath(fill, down);
        QLinearGradient across(0, 0, w, 0);
        across.setColorAt(0, Qt::transparent);
        across.setColorAt(1, option.palette.base().color());
        p->fillPath(fill, across);
        auto outline = option.palette.text().color();
        outline.setAlphaF(0.34);
        QLinearGradient fade(0, 0, 1, 1);
        fade.setCoordinateMode(QGradient::ObjectBoundingMode);
        fade.setColorAt(0, outline);
        fade.setColorAt(0.5, Qt::transparent);
        p->strokePath(edge, QPen(fade, 1));
        fade.setColorAt(0, option.palette.base().color());
        p->strokePath(edge.translated(1, 1), QPen(fade, 1));
        p->restore();

        p->save();
        QFont font = p->font();
        font.setBold(true);
        p->setFont(font);
        auto ink = option.palette.text().color();
        ink.setAlphaF(0.72);
        p->setPen(ink);
        const auto title = index.data(KCategorizedSortFilterProxyModel::CategoryDisplayRole).toString();
        p->drawText(bounds.adjusted(8, 0, -8, 0), Qt::AlignLeading | Qt::AlignVCenter, title);
        p->restore();
    }
};

class IconDelegate final : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override
    {
        return static_cast<KCategorizedView *>(parent())->gridSize();
    }

    void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        QStyleOptionViewItem opt(option);
        initStyleOption(&opt, index);
        p->save();
        p->setClipRect(opt.rect, Qt::IntersectClip);
        const auto style = opt.widget->style();
        style->drawPrimitive(QStyle::PE_PanelItemViewItem, &opt, p, opt.widget);
        const auto rect = opt.rect.adjusted(3, 5, -3, -3);
        QRect iconRect(QPoint(), option.decorationSize);
        iconRect.moveCenter(QPoint(rect.center().x(), rect.top() + iconRect.height() / 2));
        opt.icon.paint(p, iconRect, Qt::AlignCenter, opt.state & QStyle::State_MouseOver ? QIcon::Active : QIcon::Normal);
        const auto textRect = rect.adjusted(0, iconRect.height() + 4, 0, 0);
        p->setFont(opt.font);
        p->setPen(opt.palette.color((opt.state & QStyle::State_Selected) && !opt.widget->style()->objectName().contains(u"oxygen"_s, Qt::CaseInsensitive)
                                        ? QPalette::HighlightedText
                                        : QPalette::Text));
        QTextOption text(Qt::AlignHCenter | Qt::AlignTop);
        text.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        p->drawText(textRect, opt.text, text);
        p->restore();
    }
};

KConfigGroup layoutConfig()
{
    return KSharedConfig::openConfig(u"systemsettings-classic-layoutsrc"_s)->group(u"Main"_s);
}

QMenu *menuButton(QToolBar *bar, const QString &icon, const QString &label)
{
    auto button = new QToolButton(bar);
    button->setText(label);
    button->setIcon(QIcon::fromTheme(icon));
    button->setIconSize(bar->iconSize());
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    button->setPopupMode(QToolButton::InstantPopup);
    button->setAutoRaise(true);
    auto menu = new QMenu(button);
    button->setMenu(menu);
    bar->addWidget(button);
    return menu;
}
}

ClassicNavigation::ClassicNavigation(SidebarMode *controller,
                                     QVBoxLayout *window,
                                     QHBoxLayout *content,
                                     QWidget *sidebar,
                                     MenuProxyModel *categories,
                                     const QModelIndex &home)
    : QObject(controller)
    , m_controller(controller)
    , m_sidebar(sidebar)
    , m_categories(categories)
    , m_home(home)
    , m_toolbar(new QToolBar)
    , m_layouts(new QActionGroup(this))
    , m_search(new QLineEdit(m_toolbar))
    , m_filter(new ClassicFilter(controller))
    , m_grid(new KCategorizedView)
    , m_tree(new QTreeView)
    , m_empty(new QLabel(i18n("No settings match your search.")))
{
    window->insertWidget(0, m_toolbar);
    content->insertWidget(0, m_tree);
    content->insertWidget(0, m_grid, 1);
    content->insertWidget(0, m_empty, 1);
    m_empty->setAlignment(Qt::AlignCenter);
    m_toolbar->setIconSize(QSize(22, 22));
    m_toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_back = m_toolbar->addAction(QIcon::fromTheme(u"go-previous"_s), i18n("Overview"), this, &ClassicNavigation::overview);
    m_back->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Home));
    m_toolbar->addSeparator();
    auto configure = menuButton(m_toolbar, u"configure"_s, i18n("Configure"));

    const auto saved = layoutConfig().readEntry("ActiveView", u"systemsettings_icon_mode"_s);
    const auto addLayout = [this, &saved](Layout layout, const QString &key, const QString &text) {
        auto action = m_layouts->addAction(text);
        action->setCheckable(true);
        action->setData(key);
        if (key == saved) {
            m_layout = layout;
        }
        connect(action, &QAction::triggered, this, [this, layout] {
            choose(layout);
        });
    };
    addLayout(Icons, u"systemsettings_icon_mode"_s, i18n("Icon View"));
    addLayout(Tree, u"systemsettings_classic_mode"_s, i18n("Classic Tree View"));
    addLayout(Sidebar, u"systemsettings_sidebar_mode"_s, i18n("Sidebar View"));
    addViewActions(configure);
    configure->addAction(controller->action(u"highlight_changes"_s));
    configure->addAction(controller->action(u"show_irrelevant_modules"_s));

    auto help = menuButton(m_toolbar, u"system-help"_s, i18n("Help"));
    for (const auto &name : {u"help_contents"_s, u"help_report_bug"_s, u"report_bug_in_current_module"_s, u"help_about_app"_s, u"help_about_kde"_s}) {
        if (auto action = controller->action(name)) {
            help->addAction(action);
        }
    }
    m_toolbar->addAction(controller->action(u"quit_action"_s));
    auto spacer = new QWidget;
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolbar->addWidget(spacer);
    // Avoid the Oxygen 6.8 text transition while the live filter relayouts the view.
    m_search->setProperty("_kde_no_animations", true);
    m_search->setPlaceholderText(i18n("Search"));
    m_search->setAccessibleName(i18n("Search settings"));
    m_search->setClearButtonEnabled(true);
    const auto em = m_grid->fontMetrics().height();
    m_search->setFixedWidth(14 * em);
    m_searchAction = m_toolbar->addWidget(m_search);
    auto find = new QShortcut(QKeySequence::Find, m_toolbar);
    connect(find, &QShortcut::activated, this, [this] {
        if (m_layout == Icons && !inOverview() && !overview()) {
            return;
        }
        m_search->setFocus();
        m_search->selectAll();
    });

    // Keep filters local. The QML sidebar has independent search and selection models.
    m_filter->setSourceModel(categories);
    m_filter->setFilterRole(MenuModel::UserFilterRole);
    m_filter->setFilterCaseSensitivity(Qt::CaseInsensitive);

    m_grid->setAccessibleName(i18n("All Settings"));
    m_grid->setCategoryDrawer(new OxygenDrawer(m_grid));
    m_grid->setViewMode(QListView::IconMode);
    m_grid->setMovement(QListView::Static);
    m_grid->setSelectionMode(QAbstractItemView::SingleSelection);
    m_grid->setFrameShape(QFrame::NoFrame);
    m_grid->setMouseTracking(true);
    m_grid->setItemDelegate(new IconDelegate(m_grid));
    m_grid->setIconSize(QSize(32, 32));
    m_grid->setGridSize(QSize(qMax(96, qRound(em * 5.5)), 46 + em * 3));
    m_grid->setCategorySpacing(6);
    auto icons = new KCategorizedSortFilterProxyModel(this);
    icons->setCategorizedModel(true);
    icons->setSourceModel(new Sections(m_filter, icons));
    m_grid->setModel(icons);

    m_tree->setAccessibleName(i18n("Settings pages"));
    m_tree->setHeaderHidden(true);
    m_tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tree->setIconSize(QSize(22, 22));
    m_tree->setFixedWidth(15 * em);
    m_tree->setModel(m_filter);
    connect(controller, &SidebarMode::defaultsIndicatorsVisibleChanged, this, [this] {
        m_grid->viewport()->update();
        m_tree->viewport()->update();
    });
    for (QAbstractItemView *list : {static_cast<QAbstractItemView *>(m_tree), static_cast<QAbstractItemView *>(m_grid)}) {
        if (!list->style()->styleHint(QStyle::SH_ItemView_ActivateItemOnSingleClick, nullptr, list)) {
            connect(list, &QAbstractItemView::clicked, this, &ClassicNavigation::activate);
        }
        connect(list, &QAbstractItemView::activated, this, [this, list](const QModelIndex &index) {
            if (list->isVisible()) {
                activate(index);
            }
        });
    }
    connect(m_search, &QLineEdit::textChanged, this, [this](const QString &text) {
        m_filter->setFilterFixedString(text.trimmed());
        if (m_layout == Tree && !text.isEmpty()) {
            m_tree->expandAll();
        }
        updateWidgets();
    });
    connect(m_search, &QLineEdit::returnPressed, this, [this] {
        activate(inOverview() ? m_grid->model()->index(0, 0) : m_filter->index(0, 0));
    });
    connect(controller->moduleView(), &ModuleView::closeRequest, this, [this] {
        if (m_layout == Icons) {
            overview();
        }
    });
    updateWidgets();
}

void ClassicNavigation::addViewActions(QMenu *menu) const
{
    menu->addActions(m_layouts->actions());
    menu->addSeparator();
}

bool ClassicNavigation::inOverview() const
{
    return m_layout == Icons && !m_hasPage;
}

bool ClassicNavigation::overview()
{
    auto modules = m_controller->moduleView();
    if (!modules->resolveChanges()) {
        return false;
    }
    modules->closeModules();
    modules->hide();
    m_page = QModelIndex();
    m_hasPage = false;
    m_layout = Icons;
    updateWidgets();
    giveFocus();
    Q_EMIT m_controller->viewChanged(false);
    return true;
}

void ClassicNavigation::choose(Layout layout)
{
    if (layout == m_layout) {
        return;
    }
    if (layout == Icons && !overview()) {
        updateWidgets();
        return;
    }
    m_layout = layout;
    m_search->clear();
    if (!m_hasPage && !inOverview()) {
        m_controller->loadModule(m_home.isValid() ? QModelIndex(m_home) : m_categories->index(0, 0));
    }
    updateWidgets();
    giveFocus();
    auto config = layoutConfig();
    config.writeEntry("ActiveView", m_layouts->checkedAction()->data().toString());
    config.sync();
}

void ClassicNavigation::activate(QModelIndex index)
{
    if (index.model() == m_grid->model()) {
        index = index.data(Sections::MenuIndexRole).toModelIndex();
    }
    if (!index.isValid()) {
        return;
    }
    if (m_filter->rowCount(index)) {
        index = m_filter->index(0, 0, index);
    }
    // A subpage must go through the source model, so SidebarMode can resolve
    // both the parent row and the child row when switching back to the sidebar.
    index = m_filter->mapToSource(index);
    if (index.parent().isValid()) {
        index = m_categories->mapToSource(index);
    }
    m_controller->loadModule(index);
    selectPage(); // A cancelled unsaved-changes dialog leaves the old page selected.
}

void ClassicNavigation::pageOpened(QModelIndex index)
{
    if (index.isValid() && m_categories->rowCount(index) > 0) {
        index = m_categories->index(0, 0, index);
    }
    m_page = index;
    m_hasPage = true;
    if (m_layout == Icons) {
        m_search->clear();
    }
    updateWidgets();
}

void ClassicNavigation::selectPage()
{
    if (!m_page.isValid() || m_layout == Sidebar) {
        return;
    }
    const auto page = m_filter->mapFromSource(m_page);
    if (page.isValid()) {
        if (m_layout == Tree) {
            m_tree->expand(page.parent());
        }
        m_tree->setCurrentIndex(page);
    }
}

void ClassicNavigation::updateWidgets()
{
    m_layouts->actions().at(m_layout)->setChecked(true);
    m_toolbar->setVisible(m_layout != Sidebar);
    m_sidebar->setVisible(m_layout == Sidebar);
    m_back->setVisible(m_layout == Icons);
    m_back->setEnabled(m_layout == Icons && !inOverview());
    m_searchAction->setVisible(m_layout == Tree || inOverview());
    m_grid->setVisible(inOverview() && m_filter->rowCount() > 0);
    m_empty->setVisible(inOverview() && m_filter->rowCount() == 0);
    const QModelIndex parent = m_page.parent();
    m_tree->setRootIndex(m_layout == Tree ? QModelIndex() : m_filter->mapFromSource(parent));
    m_tree->setRootIsDecorated(m_layout == Tree);
    m_tree->setVisible(m_layout == Tree || (m_layout == Icons && parent.isValid() && m_categories->rowCount(parent) > 1));
    selectPage();
}

void ClassicNavigation::giveFocus()
{
    if (m_layout == Sidebar) {
        m_sidebar->setFocus();
    } else if (inOverview()) {
        m_grid->setFocus();
    } else if (!m_tree->isHidden()) {
        m_tree->setFocus();
    } else {
        m_controller->moduleView()->setFocus();
    }
}
