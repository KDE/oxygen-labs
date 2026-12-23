// SPDX-License-Identifier: GPL-2.0-or-later

#include "ClassicNavigation.h"
#include "GroupSettings.h"
#include "MenuItem.h"
#include "MenuModel.h"
#include "MenuProxyModel.h"
#include "ModuleView.h"
#include "SidebarMode.h"

#include <KAbstractConfigModule>
#include <KBusyIndicatorWidget>
#include <KCategorizedSortFilterProxyModel>
#include <KConfigGroup>
#include <KLocalizedString>
#include <KPluginMetaData>
#include <KSharedConfig>

#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>

#include <QActionGroup>
#include <QApplication>
#include <QBoxLayout>
#include <QElapsedTimer>
#include <QFile>
#include <QGraphicsOpacityEffect>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWidget>
#include <QQuickWindow>
#include <QSGSimpleTextureNode>
#include <QThread>
#include <QShortcut>
#include <QStyleOption>
#include <QTimer>
#include <QTreeView>
#include <QVariantAnimation>

using namespace Qt::StringLiterals;

namespace
{
QFont resultFont(QFont font)
{
    if (font.pointSizeF() > 9) {
        font.setPointSizeF(font.pointSizeF() - 1);
    } else if (font.pixelSize() > 12) {
        font.setPixelSize(font.pixelSize() - 1);
    }
    return font;
}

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
        if (role == Qt::FontRole && m_controller->defaultsIndicatorsVisible() && index.data(MenuModel::DefaultIndicatorRole).toBool()) {
            auto font = QApplication::font();
            font.setBold(true);
            return font;
        }
        return QSortFilterProxyModel::data(index, role);
    }

private:
    SidebarMode *const m_controller;
};

}

// Both levels share a flat model. Group first, then insert
// matching pages after their parent without changing the source menu.
class IconSections final : public QAbstractListModel
{
public:
    static constexpr int MaxColumns = 7;
    static constexpr int MaxSearchResults = 12;
    enum { MenuIndexRole = Qt::UserRole + 50, MatchRankRole, ChildRole, FadeRole, GroupRole, SlotRole, TravelRole, SwitchRole, SidebarHeadingRole, HasChildrenRole };
    enum MatchRank { NoMatch, ParentMatch, KeywordMatch, CategoryMatch, NameMatch, ExactMatch };

    IconSections(QAbstractItemModel *menu, QObject *parent)
        : QAbstractListModel(parent)
        , m_menu(menu)
    {
        m_fade.setStartValue(0.0);
        m_fade.setEndValue(1.0);
        m_fade.setEasingCurve(QEasingCurve::OutQuad);
        connect(&m_fade, &QVariantAnimation::valueChanged, this, [this] {
            if (!m_rows.isEmpty()) {
                Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, 0), {FadeRole, TravelRole});
            }
        });
        connect(menu, &QAbstractItemModel::modelReset, this, &IconSections::refresh);
        connect(menu, &QAbstractItemModel::layoutChanged, this, &IconSections::refresh);
        connect(menu, &QAbstractItemModel::rowsInserted, this, &IconSections::refresh);
        connect(menu, &QAbstractItemModel::rowsRemoved, this, &IconSections::refresh);
        connect(menu, &QAbstractItemModel::dataChanged, this, [this] {
            m_sidebar.updateIndicators();
            if (!m_rows.isEmpty()) {
                Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, 0));
            }
        });
        refresh();
    }

    QStringList sectionTitles() const
    {
        return m_titles;
    }

    void setGridMetrics(QSize size, int available)
    {
        if (m_cell == size && m_available == available) {
            return;
        }
        m_cell = size;
        m_available = available;
        if (m_filtering) {
            m_fade.stop();
            setRows(searchRows());
        }
    }

    QString groupTitle() const
    {
        return m_groupTitle;
    }

    QString groupIconName() const
    {
        return m_groupIcon;
    }

    QModelIndex groupPage() const
    {
        return m_groupPage;
    }

    QAbstractItemModel *sidebarModel()
    {
        return &m_sidebar;
    }

    int sidebarRow(const QModelIndex &page) const
    {
        const auto &rows = m_sidebar.entries();
        for (int row = 0; row < rows.size(); ++row) {
            const auto &entry = rows.at(row);
            if (entry.pages.contains(page) || (entry.heading && m_sectionOverview != Common && entry.section == m_sectionOverview)) {
                return row;
            }
        }
        return -1;
    }

    QList<QPersistentModelIndex> selectSection(int row)
    {
        setGroup({});
        const auto &entries = m_sidebar.entries();
        m_sectionOverview = entries.at(row).section;
        m_groupIcon = m_sectionOverview == Hardware ? u"computer"_s : u"preferences-system"_s;
        QList<QPersistentModelIndex> pages;
        for (const auto &entry : entries) {
            if (entry.section == m_sectionOverview && !entry.heading) {
                pages.append(entry.pages);
            }
        }
        return pages;
    }

    QModelIndex parentGroup(const QModelIndex &page, bool sidebar = false) const
    {
        const auto &entries = sidebar ? m_sidebar.entries() : m_landing;
        for (const auto &entry : entries) {
            if (entry.pages.size() > 1 && entry.pages.contains(page)) {
                return entry.pages.first();
            }
        }
        return {};
    }

    void selectParent(const QModelIndex &page, bool sidebar)
    {
        setGroup(parentGroup(page, sidebar), sidebar);
    }

    void setGroup(const QModelIndex &page, bool sidebar = false)
    {
        m_sectionOverview = Common;
        if (m_groupPage == page && m_sidebarGroup == sidebar) {
            return;
        }
        m_fade.stop();
        m_groupPage = page;
        m_sidebarGroup = sidebar;
        setRows(searchRows());
    }

    bool searchDeferred() const
    {
        return !m_query.isEmpty() && !m_filtering;
    }

    void search(const QString &text, int duration)
    {
        if (m_query == text) {
            return;
        }

        // Retarget from the current frame. A result that survives another
        // keystroke should continue its motion, not fly out all over again.
        struct Frame {
            int center;
            qreal fade;
        };
        QHash<QPersistentModelIndex, Frame> parents, children;
        int column = 0;
        int lastSection = -1;
        for (const auto &row : std::as_const(m_rows)) {
            if (row.section != lastSection) {
                lastSection = row.section;
                column = 0;
            }
            const int center = row.slot.isEmpty() ? column * m_cell.width() + m_cell.width() / 2 : row.slot.center().x();
            auto &frames = row.parentTitle.isEmpty() ? parents : children;
            frames.insert(row.source, Frame{center + travelFor(row), fadeFor(row)});
            ++column;
        }
        m_fade.stop();
        m_query = text;
        const bool wasFiltering = m_filtering;
        auto rows = searchRows();
        if (!wasFiltering && !m_filtering) {
            // A broad query should not reset the view, selection or scroll position.
            return;
        }
        if (duration > 1 && !searchDeferred()) {
            int origin = 0;
            for (auto &row : rows) {
                const bool child = !row.parentTitle.isEmpty();
                const int center = row.slot.center().x();
                const auto frame = child ? children.value(row.source, Frame{origin, 1.0}) : parents.value(row.source, Frame{center, 0.0});
                if (!child) {
                    origin = frame.center;
                }
                row.initialFade = frame.fade;
                row.travel = row.slot.isEmpty() ? 0 : frame.center - center;
            }
        }
        setRows(std::move(rows));
        if (duration > 1 && !searchDeferred()) {
            m_fade.setDuration(duration);
            m_fade.start();
        }
    }

    Qt::ItemFlags flags(const QModelIndex &index) const override
    {
        if (!index.isValid() || index.row() >= m_rows.size() || m_rows.at(index.row()).rank == NoMatch) {
            return Qt::NoItemFlags;
        }
        return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
    }

    int rowCount(const QModelIndex &parent = {}) const override
    {
        return parent.isValid() ? 0 : m_rows.size();
    }

    QHash<int, QByteArray> roleNames() const override
    {
        // CategoryItem consumes the original MenuModel roles through this list.
        auto roles = m_menu->roleNames();
        roles.insert(SidebarHeadingRole, "isSidebarHeading");
        roles.insert(KCategorizedSortFilterProxyModel::CategorySortRole, "sectionNumber");
        roles.insert(ChildRole, "shortcut");
        roles.insert(HasChildrenRole, "hasNextShortcut");
        roles.insert(SlotRole, "slotRect");
        roles.insert(SwitchRole, "switchName");
        roles.insert(TravelRole, "travel");
        roles.insert(FadeRole, "fadeAmount");
        roles.insert(MatchRankRole, "matchRank");
        roles.insert(Qt::ToolTipRole, "toolTip");
        return roles;
    }

    QVariant data(const QModelIndex &index, int role) const override
    {
        if (!index.isValid() || index.row() >= m_rows.size()) {
            return {};
        }
        if (role == HasChildrenRole) {
            return index.row() + 1 < rowCount() && !m_rows.at(index.row() + 1).parentTitle.isEmpty();
        }
        return rowData(m_rows.at(index.row()), role);
    }

private:
    struct Entry;
    QVariant rowData(const Entry &entry, int role) const
    {
        switch (role) {
        case SidebarHeadingRole:
            return entry.heading;
        case MenuIndexRole:
            return entry.rank == NoMatch ? QModelIndex() : QModelIndex(entry.match);
        case SwitchRole: {
            // The network group owns its switch even when a search exposes
            // Wi-Fi & Networking beside it. Never duplicate it on a shortcut.
            if (!entry.parentTitle.isEmpty()) {
                return {};
            }
            auto *item = entry.source.data(MenuModel::MenuItemRole).value<MenuItem *>();
            if (!item) {
                return {};
            }
            if (item->category() == u"networksettings") {
                return u"NetworkSwitch"_s;
            }
            if (entry.pages.size() != 1) {
                return {};
            }
            const auto id = item->metaData().pluginId();
            if (id == u"kcm_networkmanagement") {
                return u"NetworkSwitch"_s;
            }
            if (id == u"kcm_bluetooth") {
                return u"BluetoothSwitch"_s;
            }
            if (id == u"kcm_pulseaudio") {
                return u"SoundSwitch"_s;
            }
            if (id == u"kcm_bolt") {
                return u"ThunderboltSwitch"_s;
            }
            return {};
        }
        case GroupRole:
            return entry.pages.size() > 1 ? QModelIndex(entry.pages.first()) : QModelIndex();
        case MenuModel::IconNameRole:
            if (!entry.icon.isEmpty() && QIcon::hasThemeIcon(entry.icon)) {
                return entry.icon;
            }
            break;
        case MenuModel::IsCategoryRole:
            return entry.pages.size() > 1;
        case MenuModel::DefaultIndicatorRole:
            return std::any_of(entry.pages.cbegin(), entry.pages.cend(), [role](const auto &page) {
                return page.data(role).toBool();
            });
        case MenuModel::AuxiliaryActionRole:
            // Never make a grouped row toggle its first child's setting.
            if (entry.pages.size() > 1 && !entry.source.data(MenuModel::IsCategoryRole).toBool()) {
                return {};
            }
            break;
        case ChildRole:
            return !entry.parentTitle.isEmpty();
        case SlotRole:
            return entry.slot;
        case TravelRole:
            return travelFor(entry);
        case FadeRole:
            return fadeFor(entry);
        case MatchRankRole:
            return entry.rank;
        case KCategorizedSortFilterProxyModel::CategoryDisplayRole:
            return m_groupTitle.isEmpty() ? m_titles.at(entry.section) : m_groupTitle;
        case KCategorizedSortFilterProxyModel::CategorySortRole:
            return m_groupTitle.isEmpty() ? int(entry.section) : 0;
        case Qt::DisplayRole:
            return entry.title;
        case Qt::DecorationRole:
            if (!entry.icon.isEmpty()) {
                return QIcon::fromTheme(entry.icon, entry.source.data(role).value<QIcon>());
            }
            break;
        case Qt::ToolTipRole: {
            if (!entry.parentTitle.isEmpty()) {
                return i18nc("parent settings group and matching page", "%1 › %2", entry.parentTitle, entry.title);
            }
            if (entry.pages.size() == 1 && entry.pages.first() == entry.source) {
                auto *item = entry.source.data(MenuModel::MenuItemRole).value<MenuItem *>();
                return item ? item->comment() : QString();
            }
            QStringList names;
            for (const auto &page : entry.pages) {
                names << page.data().toString();
            }
            return names.join(u'\n');
        }
        case Qt::FontRole:
            for (const auto &page : entry.pages) {
                if (auto font = page.data(role); font.isValid()) {
                    return font;
                }
            }
            break;
        }
        return entry.source.data(role);
    }

    enum Section {
        Common,
        Workspace,
        Network,
        Hardware,
        Administration
    };
    const QStringList m_titles{i18n("Common Appearance and Behavior"),
                               i18n("Workspace Appearance and Behavior"),
                               i18n("Network and Accounts"),
                               i18n("Hardware"),
                               i18n("System Administration")};
    struct Subgroup {
        QString title;
        QStringList modules;
    };
    struct Group {
        Section section;
        QString title;
        QString icon;
        QStringList members;
        QList<Subgroup> subgroups = {};
    };

    // Match stable IDs. Preserve the desktop's ordering within each group.
    const QList<Group> m_groups{
        {Common, i18n("Region & Language"), u"preferences-desktop-locale"_s, {u"kcm_regionandlang"_s, u"kcm_spellchecking"_s}},
        {Common, i18n("Date & Time"), u"preferences-system-time"_s, {u"kcm_clock"_s, u"kcm_nighttime"_s}},
        {Workspace, i18n("Animations"), u"preferences-desktop-animations"_s, {u"kcm_animations"_s, u"kcm_animations_x11"_s}},
        {Hardware, i18n("Input Devices"), u"preferences-desktop-peripherals"_s,
         {u"pointing-devices"_s, u"keyboard"_s, u"hardware-input-touchscreen"_s, u"kcm_gamecontroller"_s}},
        {Hardware, i18n("Storage & Media"), u"preferences-system-disks"_s,
         {u"removable-storage"_s, u"kcm_kdf"_s, u"kcm_audiocd"_s, u"kcm_cddb"_s}},
        {Administration, i18n("Security"), u"security-high"_s, {u"kcm_screenlocker"_s, u"kcm_kwallet5"_s, u"applications-permissions"_s}},
        {Administration, i18n("Privacy"), u"preferences-system-privacy"_s, {u"kcm_recentFiles"_s, u"kcm_feedback"_s}},
        {Administration, i18n("Startup & Session"), u"preferences-system-login"_s, {u"session"_s, u"kcm_autostart"_s}},
    };

    struct Entry {
        Entry(Section section, const QModelIndex &index, const Group *group)
            : section(section)
            , title(group ? group->title : index.data().toString())
            , icon(group ? group->icon : QString())
            , source(index)
            , group(group)
        {
        }

        Section section;
        QString title;
        QString icon;
        QPersistentModelIndex source;
        QPersistentModelIndex match;
        QList<QPersistentModelIndex> pages;
        const Group *group;
        bool heading = false;
        MatchRank rank = NoMatch;
        QString parentTitle;
        QRect slot;
        int travel = 0;
        qreal initialFade = 0;
    };

    // The sidebar combines several grid groups into a single list of pages.
    // Keep its top level stable while the grid model shows the selected group.
    class SidebarRows final : public QAbstractListModel
    {
    public:
        explicit SidebarRows(IconSections *sections)
            : QAbstractListModel(sections)
            , m_sections(sections)
        {
        }

        int rowCount(const QModelIndex &parent = {}) const override
        {
            return parent.isValid() ? 0 : m_entries.size();
        }

        QHash<int, QByteArray> roleNames() const override
        {
            return m_sections->roleNames();
        }

        QVariant data(const QModelIndex &index, int role) const override
        {
            if (!index.isValid() || index.row() >= rowCount()) {
                return {};
            }
            const auto &entry = m_entries.at(index.row());
            if (role == KCategorizedSortFilterProxyModel::CategoryDisplayRole) {
                // All clickable headings are real list rows. Use a static
                // caption for Common Settings only when the home KCM is missing.
                return entry.section == Common && !m_homeAsHeading ? i18n("Common Settings") : QString();
            }
            return m_sections->rowData(entry, role);
        }

        const QList<Entry> &entries() const
        {
            return m_entries;
        }

        void refresh()
        {
            // Match stable IDs first, then the parent category for new KCMs.
            // Keep the desktop's ordering within each category.
            QHash<QString, QList<QModelIndex>> buckets;
            for (const auto &group : m_groups) {
                for (const auto &id : group.members) {
                    buckets.insert(id, {});
                }
            }
            const auto *menu = m_sections->m_menu;
            for (int row = 0; row < menu->rowCount(); ++row) {
                const auto index = menu->index(row, 0);
                auto *item = index.data(MenuModel::MenuItemRole).value<MenuItem *>();
                if (!item) {
                    continue;
                }
                auto id = item->category().isEmpty() ? item->metaData().pluginId() : item->category();
                if (!buckets.contains(id) && item->parent()) {
                    id = item->parent()->category();
                }
                buckets[buckets.contains(id) ? id : QString()].append(index);
            }

            beginResetModel();
            m_entries.clear();
            m_homeAsHeading = !buckets.value(u"kcm_landingpage"_s).isEmpty();
            for (const auto &group : m_groups) {
                QList<QModelIndex> sources;
                for (const auto &id : group.members) {
                    sources.append(buckets.value(id));
                }
                if (sources.isEmpty()) {
                    continue;
                }
                // Insert a heading only for a section that has visible pages.
                // Its pages remain owned by the individual groups below it.
                if (group.section != Common && (m_entries.isEmpty() || m_entries.constLast().section != group.section)) {
                    auto &heading = m_entries.emplaceBack(group.section, QModelIndex(), nullptr);
                    heading.heading = true;
                    heading.title = group.section == Hardware ? i18n("Devices & Network") : i18n("System");
                }
                auto &entry = m_entries.emplaceBack(group.section, sources.first(), &group);
                for (const auto &source : std::as_const(sources)) {
                    appendPages(entry, source);
                }
                entry.match = entry.pages.first();
                entry.rank = CategoryMatch;
                if (m_homeAsHeading && m_entries.size() == 1) {
                    entry.heading = true;
                    entry.title = i18n("Common Settings");
                } else if (entry.pages.size() == 1) {
                    entry.title = entry.match.data().toString();
                    entry.icon.clear();
                    entry.source = entry.match;
                }
            }
            endResetModel();
        }

        void updateIndicators()
        {
            if (rowCount()) {
                Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, 0));
            }
        }

    private:
        IconSections *const m_sections;
        QList<Entry> m_entries;
        bool m_homeAsHeading = false;

        // The first entry becomes the Common Settings heading. Keep the final
        // bucket for plugins with no known parent, in menu order.
        const QList<Group> m_groups{
            {Common, {}, {}, {u"kcm_landingpage"_s}},
            {Common, i18n("Appearance & Login"), u"preferences-desktop-theme"_s,
             {u"themes"_s, u"font"_s, u"kcm_wallpaper"_s, u"appearance"_s},
             {{i18n("Desktop Style"), {}},
              {i18n("Text & Fonts"), {u"kcm_fonts"_s, u"kcm_fontinst"_s}},
              {i18n("Startup & Login"), {u"kcm_plymouth"_s, u"kcm_sddm"_s, u"kcm_splashscreen"_s}}}},
            {Common, i18n("Workspace & Windows"), u"preferences-system-windows"_s,
             {u"workspace"_s, u"kcm_animations"_s, u"kcm_animations_x11"_s, u"kcm_activities"_s, u"windowmanagement"_s}},
            {Common, i18n("Applications & Search"), u"preferences-desktop-default-applications"_s,
             {u"applications-defaults"_s, u"kcm_notifications"_s, u"kcm_push_notifications"_s, u"search"_s, u"applications"_s}},
            {Common, i18n("Language & Time"), u"preferences-desktop-locale"_s, {u"regionalsettings"_s}},
            {Common, i18n("Accessibility"), u"preferences-desktop-accessibility"_s, {u"kcm_access"_s}},
            {Hardware, i18n("Wi-Fi & Internet"), u"network-wireless"_s, {u"networksettings"_s, u"network"_s}},
            {Hardware, i18n("Connected Devices"), u"preferences-system-bluetooth"_s,
             {u"kcm_bluetooth"_s, u"kcm_kdeconnect"_s, u"kcm_bolt"_s, u"kcm_printer_manager"_s, u"hardware"_s}},
            {Hardware, i18n("Input Devices"), u"preferences-desktop-mouse"_s,
             {u"pointing-devices"_s, u"keyboard"_s, u"hardware-input-touchscreen"_s, u"kcm_gamecontroller"_s, u"input-devices"_s}},
            {Hardware, i18n("Display & Sound"), u"preferences-desktop-display"_s,
             {u"display"_s, u"audio-and-video"_s, u"kcm_pulseaudio"_s, u"kcm_colord"_s}},
            {Hardware, i18n("Storage & Media"), u"drive-harddisk"_s,
             {u"removable-storage"_s, u"kcm_kdf"_s, u"kcm_audiocd"_s, u"kcm_cddb"_s}},
            {Administration, i18n("Users & Accounts"), u"system-users"_s, {u"kcm_users"_s, u"kcm_kaccounts"_s, u"personalization"_s}},
            {Administration, i18n("Security & Privacy"), u"security-high"_s, {u"security-privacy"_s, u"applications-permissions"_s}},
            {Administration, i18n("Power & Session"), u"preferences-system-power-management"_s,
             {u"kcm_powerdevilprofilesconfig"_s, u"kcm_mobile_power"_s, u"kcm_autostart"_s, u"session"_s}},
            {Administration, i18n("Maintenance & Info"), u"preferences-system"_s, {u"system-administration"_s}},
            {Administration, i18n("Other Settings"), u"preferences-other"_s, {QString()}},
        };
    };

    int travelFor(const Entry &entry) const
    {
        return m_fade.state() == QAbstractAnimation::Running ? qRound(entry.travel * (1.0 - m_fade.currentValue().toReal())) : 0;
    }

    qreal fadeFor(const Entry &entry) const
    {
        const qreal target = entry.rank == NoMatch ? 1.0 : 0.0;
        if (m_fade.state() != QAbstractAnimation::Running) {
            return target;
        }
        return std::lerp(entry.initialFade, target, m_fade.currentValue().toReal());
    }

    QVariantAnimation m_fade;
    QAbstractItemModel *const m_menu;
    QSize m_cell;
    int m_available = 0;
    QList<Entry> m_landing;
    SidebarRows m_sidebar{this};
    QList<Entry> m_rows;
    bool m_filtering = false;
    QString m_query;
    QPersistentModelIndex m_groupPage;
    bool m_sidebarGroup = false;
    Section m_sectionOverview = Common; // Common Settings uses the real home KCM.
    QString m_groupTitle;
    QString m_groupIcon;

    static Section sectionFor(MenuItem *item)
    {
        if (!item || !item->parent()) {
            return Administration;
        }
        const auto &category = item->parent()->category();
        const auto id = item->metaData().pluginId();
        if (category == u"network" || id == u"kcm_bluetooth" || id == u"kcm_kdeconnect" || id == u"kcm_users") {
            return Network;
        }
        if (category == u"workspace" || item->category() == u"windowmanagement" || id == u"kcm_wallpaper" || id == u"kcm_activities" || id == u"kcm_access") {
            return Workspace;
        }
        if (category == u"hardware" || category == u"input-devices") {
            return Hardware;
        }
        if (item->parent()->isSystemsettingsRootCategory() || category == u"appearance" || category == u"applications" || category == u"personalization"
            || category == u"regionalsettings") {
            return Common;
        }
        return Administration;
    }

    static void appendPages(Entry &entry, const QModelIndex &source)
    {
        if (!source.model()->rowCount(source)) {
            entry.pages << source;
        } else {
            for (int i = 0; i < source.model()->rowCount(source); ++i) {
                entry.pages << source.model()->index(i, 0, source);
            }
        }
    }

    MatchRank pageRank(const QModelIndex &page) const
    {
        const QString name = page.data().toString();
        if (name.compare(m_query, Qt::CaseInsensitive) == 0) {
            return ExactMatch;
        }
        if (name.contains(m_query, Qt::CaseInsensitive)) {
            return NameMatch;
        }
        if (page.data(MenuModel::UserFilterRole).toString().contains(m_query, Qt::CaseInsensitive)) {
            return KeywordMatch;
        }
        return NoMatch;
    }

    int appendResults(QList<Entry> &rows, Entry entry) const
    {
        entry.rank = entry.title.contains(m_query, Qt::CaseInsensitive) ? CategoryMatch : NoMatch;
        int matches = 0;
        QList<Entry> children;
        for (const auto &page : std::as_const(entry.pages)) {
            auto rank = pageRank(page);
            const auto title = page.data().toString();
            if (rank == NoMatch && page.parent().data().toString().contains(m_query, Qt::CaseInsensitive)
                && page.parent().data().toString() != entry.title) {
                rank = CategoryMatch;
            }
            if (rank == NoMatch) {
                continue;
            }
            ++matches; // Count pages once, including a page with the same title as its parent.
            if (title == entry.title) {
                entry.rank = std::max(entry.rank, rank);
                entry.match = page;
                continue;
            }
            auto &child = children.emplaceBack(entry.section, page, nullptr);
            child.match = page;
            child.pages << page;
            child.rank = rank;
            child.parentTitle = entry.title;
        }
        if (!children.isEmpty() && entry.rank == NoMatch) {
            entry.rank = ParentMatch;
        }
        rows << std::move(entry);
        rows.append(std::move(children));
        return matches;
    }

    void fitSection(QList<Entry> &section) const
    {
        // A section with shortcuts can use the full row. Measure compact
        // labels once, leaving the ordinary spacing in unaffected sections.
        const QFontMetrics metrics(resultFont(QApplication::font()));
        const int unit = metrics.height();
        const int regular = m_cell.width();
        int parentCount = 0;
        int childrenWidth = 0;
        for (auto &entry : section) {
            if (entry.parentTitle.isEmpty()) {
                ++parentCount;
                continue;
            }
            const auto label = metrics.boundingRect(QRect(0, 0, 4 * unit, m_cell.height()), Qt::TextWordWrap, entry.title);
            entry.slot.setWidth(qMin(regular, qMax(4 * unit, label.width() + unit)));
            childrenWidth += entry.slot.width();
        }

        // Bring the surrounding icons closer before dropping faded ones.
        const int minimum = qMin(regular, qMax(90, 5 * QFontMetrics(QApplication::font()).height()));
        while (parentCount * minimum + childrenWidth > m_available) {
            auto faded = section.end();
            auto child = section.end();
            for (auto it = section.begin(); it != section.end(); ++it) {
                if (it->rank == NoMatch) {
                    faded = it;
                    if (child != section.end()) {
                        break;
                    }
                } else if (!it->parentTitle.isEmpty() && (child == section.end() || it->rank <= child->rank)) {
                    child = it;
                }
            }
            // If all slots match, keep every parent and the highest ranked
            // shortcuts. The second grid still contains every page.
            if (faded != section.end()) {
                section.erase(faded);
                --parentCount;
            } else if (child != section.end()) {
                childrenWidth -= child->slot.width();
                section.erase(child);
            } else {
                break;
            }
        }
        const int width = qBound(minimum, (m_available - childrenWidth) / qMax(1, parentCount), regular);
        int left = 0;
        for (auto &entry : section) {
            const int span = entry.parentTitle.isEmpty() ? width : entry.slot.width();
            entry.slot = QRect(left, 0, span, m_cell.height());
            left += span;
        }
    }

    QList<Entry> searchRows()
    {
        m_filtering = false;
        if (m_query.isEmpty()) {
            return m_landing;
        }

        int matches = 0;
        QList<Entry> sections[Administration + 1];
        for (const auto &entry : std::as_const(m_landing)) {
            matches += appendResults(sections[entry.section], entry);
            if (matches > MaxSearchResults) {
                return m_landing;
            }
        }
        m_filtering = true;
        QList<Entry> rows;
        for (auto &section : sections) {
            fitSection(section);
            rows.append(std::move(section));
        }
        return rows;
    }

    // Headings are real rows, like the section buttons in the first column.
    // Leave unlisted pages in menu order in the first subgroup.
    static void arrangeSubgroups(QList<Entry> &pages, const QList<Subgroup> &subgroups)
    {
        QList<QList<Entry>> groups(subgroups.size());
        for (int i = 0; i < subgroups.size(); ++i) {
            for (const auto &id : subgroups.at(i).modules) {
                const auto it = std::find_if(pages.begin(), pages.end(), [&id](const Entry &page) {
                    auto *item = page.source.data(MenuModel::MenuItemRole).value<MenuItem *>();
                    return item && item->metaData().pluginId() == id;
                });
                if (it != pages.end()) {
                    groups[i].append(std::move(*it));
                    pages.erase(it);
                }
            }
        }
        groups.first().append(std::move(pages));
        pages.clear();
        for (int i = 0; i < groups.size(); ++i) {
            auto &children = groups[i];
            if (children.isEmpty()) {
                continue;
            }
            auto &heading = pages.emplaceBack(children.first().section, QModelIndex(), nullptr);
            heading.heading = true;
            heading.title = subgroups.at(i).title;
            heading.rank = CategoryMatch;
            pages.append(std::move(children));
        }
    }

    void showChildren(QList<Entry> &rows)
    {
        m_groupTitle.clear();
        m_groupIcon.clear();
        if (!m_groupPage.isValid()) {
            return;
        }
        const auto &groups = m_sidebarGroup ? m_sidebar.entries() : std::as_const(rows);
        for (const auto &group : groups) {
            if (!group.pages.contains(m_groupPage)) {
                continue;
            }
            m_groupTitle = group.title;
            m_groupIcon = rowData(group, MenuModel::IconNameRole).toString();
            QList<Entry> children;
            for (const auto &page : group.pages) {
                auto &child = children.emplaceBack(group.section, page, nullptr);
                child.match = page;
                child.rank = CategoryMatch;
                child.pages << page;
            }
            if (group.group && !group.group->subgroups.isEmpty()) {
                arrangeSubgroups(children, group.group->subgroups);
            }
            rows = std::move(children);
            return;
        }
        m_groupPage = QModelIndex();
    }

    const Group *groupFor(MenuItem *item) const
    {
        const auto id = item->category().isEmpty() ? item->metaData().pluginId() : item->category();
        for (const auto &group : m_groups) {
            if (group.members.contains(id)) {
                return &group;
            }
        }
        return nullptr;
    }

    void refresh()
    {
        QList<Entry> sections[Administration + 1];
        for (int row = 0; row < m_menu->rowCount(); ++row) {
            const auto idx = m_menu->index(row, 0);
            auto *item = idx.data(MenuModel::MenuItemRole).value<MenuItem *>();
            if (!item) {
                continue;
            }
            const auto *group = groupFor(item);
            const auto section = group ? group->section : sectionFor(item);
            auto &entries = sections[section];
            const auto existing = std::find_if(entries.begin(), entries.end(), [group](const Entry &entry) {
                return group && entry.group == group;
            });
            auto &entry = existing == entries.end() ? entries.emplaceBack(section, idx, group) : *existing;
            if (!group && item->metaData().pluginId() == u"kcm_push_notifications") {
                entry.icon = u"go-top"_s;
            }
            appendPages(entry, idx);
        }

        QList<Entry> landing;
        for (auto &section : sections) {
            // Extra distribution-specific modules must stay accessible too.
            if (section.size() > MaxColumns) {
                auto &more = section[MaxColumns - 1];
                more.title = i18n("More Settings");
                more.icon = u"preferences-other"_s;
                for (int i = MaxColumns; i < section.size(); ++i) {
                    more.pages += section.at(i).pages;
                }
                section.erase(section.begin() + MaxColumns, section.end());
            }
            for (auto &entry : section) {
                entry.match = entry.pages.first();
                entry.rank = CategoryMatch;
            }
            landing.append(std::move(section));
        }
        m_landing = std::move(landing);
        m_sidebar.refresh();
        setRows(searchRows());
    }

    void setRows(QList<Entry> rows)
    {
        showChildren(rows);
        beginResetModel();
        m_rows = std::move(rows);
        endResetModel();
    }
};

namespace
{

// Based on KDE's icons/CategoryDrawer.cpp, before the 2018 gradient removal.
// SPDX-FileCopyrightText: 2009 Rafael Fernández López <ereslibre@kde.org>
class OxygenDrawer final
{
public:
    static constexpr int margin = 3;

    static int titleHeight(const QFontMetrics &metrics)
    {
        return metrics.height() + 14;
    }

    static void paintTitle(const QString &title, const QStyleOption &option, QPainter *p)
    {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        auto bounds = option.rect;
        bounds.setHeight(titleHeight(option.fontMetrics));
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
        auto label = bounds.adjusted(8, 0, -8, 0);
        label = QStyle::visualRect(option.direction, bounds, label);
        p->drawText(label, Qt::AlignLeading | Qt::AlignVCenter, p->fontMetrics().elidedText(title, Qt::ElideRight, label.width()));
        p->restore();
    }
};

KConfigGroup layoutConfig()
{
    return KSharedConfig::openConfig(QCoreApplication::applicationName() + u"rc"_s)->group(u"Main"_s);
}

}

// Only immutable pictures cross into the scene graph. The native child
// surface has its own render loop, so loading a KCM on the GUI thread
// cannot stall a slide halfway through it.
class SlidePicture final : public QQuickItem
{
    class Frame final : public QSGNode
    {
    public:
        Frame(QQuickWindow *window, const QImage &from, const QImage &to, int duration, QPoint direction, bool returning)
            : m_window(window)
            , m_duration(duration)
            , m_direction(direction)
            , m_returning(returning)
        {
            auto layer = [this](const QImage &image) {
                auto *node = new QSGSimpleTextureNode;
                node->setTexture(m_window->createTextureFromImage(image));
                node->setOwnsTexture(true);
                node->setRect(0, 0, m_window->width(), m_window->height());
                appendChildNode(node);
                return node;
            };
            m_background = layer(to);
            m_previous = layer(from);
            setFlag(UsePreprocess);
            m_time.start();
        }

        void preprocess() override
        {
            if (m_done) {
                return;
            }
            const auto progress = qMin(1.0, m_time.elapsed() / qreal(m_duration));
            const auto size = m_previous->rect().size();
            const QPointF distance(m_direction.x() * size.width(), m_direction.y() * size.height());
            const QPoint shift = (distance * m_curve.valueForProgress(progress)).toPoint();
            m_previous->setRect(QRectF(shift, size));
            if (m_returning) {
                m_background->setRect(QRectF(shift - distance, size));
            }
            if (progress < 1.0) {
                // A render-thread update only requests another frame. No
                // QML binding, QWidget or input processing is needed here.
                m_window->update();
            } else {
                m_done = true;
                QMetaObject::invokeMethod(m_window, &QWindow::hide, Qt::QueuedConnection);
            }
        }

    private:
        QQuickWindow *const m_window;
        const int m_duration;
        const QPoint m_direction;
        const bool m_returning;
        const QEasingCurve m_curve{QEasingCurve::InOutQuad};
        QElapsedTimer m_time;
        QSGSimpleTextureNode *m_background;
        QSGSimpleTextureNode *m_previous;
        bool m_done = false;
    };

public:
    SlidePicture(QQuickWindow *surface, QImage from, QImage to, int duration, QPoint direction, bool returning)
        : QQuickItem(surface->contentItem())
        , m_from(std::move(from))
        , m_to(std::move(to))
        , m_duration(duration)
        , m_direction(direction)
        , m_returning(returning)
    {
        setSize(surface->size());
        setFlag(ItemHasContents);
    }

private:
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *) override
    {
        return old ? old : new Frame(window(), m_from, m_to, m_duration, m_direction, m_returning);
    }

    const QImage m_from;
    const QImage m_to;
    const int m_duration;
    const QPoint m_direction;
    const bool m_returning;
};

class IconPageSlide final : public QVBoxLayout
{
public:
    IconPageSlide(QVBoxLayout *window, QHBoxLayout *content, QQuickWidget *header)
        : m_body(new QWidget(window->parentWidget()))
        , m_header(header)
    {
        window->removeItem(content);
        window->addLayout(this, 1);
        setContentsMargins(0, 0, 0, 0);
        m_body->setLayout(content);
        addWidget(m_body, 1);
    }

    void addGrid(QWidget *grid)
    {
        addWidget(grid);
    }

    void showBody(bool visible)
    {
        m_body->setVisible(visible);
    }

    bool running() const
    {
        return m_surface;
    }

    int duration() const
    {
        return m_header->rootObject()->property("slideDuration").toInt();
    }

    QPixmap captureForBack() const
    {
        return duration() > 1 && parentWidget()->isVisible() ? parentWidget()->grab() : QPixmap();
    }

    void open(QWidget *pane, QRect area, bool forward, std::function<void()> load)
    {
        finish();
        // Follow the list order inside a group. Only the horizontal
        // transition to and from All Settings follows the reading direction.
        const QPoint direction = pane ? QPoint(0, forward ? -1 : 1) : QPoint(parentWidget()->isRightToLeft() ? 1 : -1, 0);
        if (!pane) {
            pane = parentWidget();
            area = pane->rect();
        }
        if (duration() <= 1 || !pane->isVisible() || area.isEmpty()) {
            load();
            return;
        }
        const auto previous = direction.y() ? capturePageContents(pane, area) : pane->grab(area);
        // Keep the new pane empty. Take the window style from the same
        // position, without rendering any of the previous child widgets.
        auto *top = pane->window();
        const QRect source(pane->mapTo(top, area.topLeft()), area.size());
        QPixmap background(previous.size());
        background.setDevicePixelRatio(previous.devicePixelRatio());
        background.fill(Qt::transparent);
        top->render(&background, {}, QRegion(source), QWidget::DrawWindowBackground);
        play(source, previous, background, direction, std::move(load));
    }

    void back(const QPixmap &previous)
    {
        if (!previous.isNull()) {
            auto *host = parentWidget();
            host->layout()->activate();
            const auto grid = host->grab();
            // The grid is ready before the native slide surface presents
            // its first frame. Keep the outgoing picture in place until
            // then, including over the header and switches in Qt Quick.
            m_cover = new QLabel(host);
            m_cover->setPixmap(previous);
            m_cover->setGeometry(host->rect());
            m_cover->setAttribute(Qt::WA_TransparentForMouseEvents);
            for (auto *quick : host->findChildren<QQuickWidget *>()) {
                if (quick->isVisible() && quick->testAttribute(Qt::WA_AlwaysStackOnTop)) {
                    auto *scene = quick->quickWindow()->contentItem();
                    m_hiddenScenes.append({scene, scene->opacity()});
                    scene->setOpacity(0);
                }
            }
            m_cover->show();
            m_cover->raise();
            play(QRect(host->mapTo(host->window(), QPoint()), host->size()), previous, grid, QPoint(host->isRightToLeft() ? -1 : 1, 0), {});
        }
    }

    void finish()
    {
        m_load = {};
        if (m_surface) {
            m_surface->hide();
        }
    }

    std::function<void()> onFinished;

private:
    static QPixmap capturePageContents(QWidget *pane, const QRect &area)
    {
        // Keep the window gradient fixed during vertical slides. DrawChildren
        // omits the widget's window fill, but Kirigami also paints it inside
        // the scene. Hide just those window surfaces for the synchronous
        // capture so lists, fields and other controls retain their own fills.
        const auto windowColor = pane->palette().color(QPalette::Window);
        QList<QPair<QPointer<QQuickItem>, qreal>> hidden;
        for (auto *view : pane->findChildren<QQuickWidget *>()) {
            auto *root = view->rootObject();
            auto *stack = root ? root->property("pageStack").value<QQuickItem *>() : nullptr;
            if (!view->isVisible() || !stack) {
                continue;
            }
            auto *page = stack->property("currentItem").value<QQuickItem *>();
            const auto themeColor = root->property("color").value<QColor>();
            for (auto *item : {root, stack, page}) {
                auto *surface = item ? item->property("background").value<QQuickItem *>() : nullptr;
                if (!surface || !surface->opacity()) {
                    continue;
                }
                const auto color = surface->property("color").value<QColor>();
                if (color.isValid() && (color == windowColor || color == themeColor)) {
                    hidden.append({surface, surface->opacity()});
                    surface->setOpacity(0);
                }
            }
        }

        const qreal scale = pane->devicePixelRatioF();
        QPixmap contents(area.size() * scale);
        contents.setDevicePixelRatio(scale);
        contents.fill(Qt::transparent);
        pane->render(&contents, {}, QRegion(area), QWidget::DrawChildren);
        for (const auto &[item, opacity] : std::as_const(hidden)) {
            if (item) {
                item->setOpacity(opacity);
            }
        }
        return contents;
    }

    void removeCover()
    {
        if (!m_cover) {
            return;
        }
        m_cover->hide();
        m_cover->deleteLater();
        m_cover = nullptr;
        for (const auto &[scene, opacity] : std::as_const(m_hiddenScenes)) {
            if (scene) {
                scene->setOpacity(opacity);
            }
        }
        m_hiddenScenes.clear();
    }

    void play(const QRect &area, const QPixmap &from, const QPixmap &to, QPoint direction, std::function<void()> load)
    {
        auto *surface = new QQuickWindow(parentWidget()->window()->windowHandle());
        m_surface = surface;
        m_load = std::move(load);
        surface->setFlags(Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus | Qt::WindowTransparentForInput);
        surface->setGeometry(area);
        const bool returning = !m_load;
        new SlidePicture(surface, from.toImage(), to.toImage(), duration(), direction, returning);
        if (returning) {
            // The first presented frame covers the grid while it repaints.
            connect(surface, &QQuickWindow::frameSwapped, this, [this, surface] {
                if (m_surface == surface) {
                    removeCover();
                }
            }, Qt::ConnectionType(Qt::SingleShotConnection | Qt::QueuedConnection));
        } else {
            // A software/basic render loop shares the GUI thread. In that case
            // wait until the slide has finished before constructing the module.
            connect(surface, &QQuickWindow::frameSwapped, this, [this, surface] {
                if (!QThread::isMainThread()) {
                    QMetaObject::invokeMethod(this, [this, surface] {
                        if (m_surface == surface && m_load) {
                            std::exchange(m_load, {})();
                        }
                    }, Qt::QueuedConnection);
                }
            }, Qt::ConnectionType(Qt::SingleShotConnection | Qt::DirectConnection));
        }
        connect(surface, &QWindow::visibleChanged, this, [this, surface](bool visible) {
            if (visible || m_surface != surface) {
                return;
            }
            m_surface = nullptr;
            // Also release the grid on cancellation or a missed first frame.
            removeCover();
            surface->deleteLater();
            if (m_load) {
                std::exchange(m_load, {})();
            }
            if (onFinished) {
                onFinished();
            }
        });
        // A minimized or unexposed window may never get a scene graph.
        QTimer::singleShot(duration() + 150, surface, &QWindow::hide);
        surface->show();
    }

    QWidget *const m_body;
    QQuickWidget *const m_header;
    QPointer<QLabel> m_cover;
    QList<QPair<QPointer<QQuickItem>, qreal>> m_hiddenScenes;
    QPointer<QQuickWindow> m_surface;
    std::function<void()> m_load;
};

class GroupSidebar final : public QQuickWidget
{
public:
    GroupSidebar(QQmlEngine *engine, IconSections *pages, ClassicNavigation *navigation, ModuleView *parent)
        : QQuickWidget(engine, parent)
        , m_pages(pages)
    {
        setResizeMode(QQuickWidget::SizeRootObjectToView);
        setSource(QUrl(u"qrc:/qt/qml/org/kde/oxygen/systemsettings/GroupSidebar.qml"_s));
        if (!rootObject()) {
            qFatal("Could not load the Icon View group sidebar");
        }
        rootObject()->setProperty("navigation", QVariant::fromValue(navigation));
        hide();
    }

    void showGroup(bool active, const QString &name, const QString &iconName)
    {
        setAccessibleName(name);
        rootObject()->setProperty("pages", QVariant::fromValue(active ? m_pages : nullptr));
        rootObject()->setProperty("groupName", name);
        rootObject()->setProperty("groupIcon", iconName);
        setVisible(active);
    }

    void selectPage(int row)
    {
        QMetaObject::invokeMethod(rootObject(), "selectPage", Q_ARG(int, row));
    }

private:
    QAbstractItemModel *const m_pages;
};

// Shared by standalone and grouped settings. Keep the header, sidebar
// and buttons live while the incoming page paints behind the overlay.
class SettingsPageTransition final : public QWidget
{
public:
    SettingsPageTransition(ModuleView *view, IconPageSlide *slide)
        : QWidget(view->pageArea()->parentWidget())
        , m_slide(slide)
        , m_view(view)
        , m_page(view->pageArea())
    {
        hide();
        m_page->installEventFilter(this);
        m_view->installEventFilter(this);
        parentWidget()->installEventFilter(this);

        auto *column = new QVBoxLayout(this);
        column->addStretch();
        m_spinner = new QQuickWidget(view->qmlEngine().get(), this);
        m_spinner->setClearColor(Qt::transparent);
        m_spinner->setAttribute(Qt::WA_AlwaysStackOnTop);
        m_spinner->loadFromModule(u"QtQuick.Controls"_s, u"BusyIndicator"_s);
        if (!m_spinner->rootObject()) {
            qFatal("Could not load Qt Quick BusyIndicator");
        }
        m_spinner->setFixedSize(m_spinner->initialSize());
        column->addWidget(m_spinner, 0, Qt::AlignCenter);
        // Use the desktop's actual Kirigami.LoadingPlaceholder, including
        // its translated heading, theme and indeterminate progress bar.
        m_placeholder = new QQuickWidget(view->qmlEngine().get(), this);
        m_placeholder->setResizeMode(QQuickWidget::SizeRootObjectToView);
        m_placeholder->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        m_placeholder->setClearColor(Qt::transparent);
        m_placeholder->setAttribute(Qt::WA_AlwaysStackOnTop);
        m_placeholder->loadFromModule(u"org.kde.kirigami.controls"_s, u"LoadingPlaceholder"_s);
        if (!m_placeholder->rootObject()) {
            qFatal("Could not load Kirigami.LoadingPlaceholder");
        }
        auto *placeholder = m_placeholder->rootObject();
        // Some desktop styles (notably Oxygen) report just the insets,
        // leaving no height for the progress track itself.
        auto *bar = placeholder->property("progressBar").value<QQuickItem *>();
        if (bar) {
            const qreal insets = bar->property("topInset").toReal() + bar->property("bottomInset").toReal();
            if (bar->implicitHeight() <= insets) {
                bar->setVisible(false);
                m_useSpinner = true;
            }
        }
        auto adjustHeight = [this, placeholder] {
            m_placeholder->setFixedHeight(qCeil(placeholder->implicitHeight()));
        };
        connect(placeholder, &QQuickItem::implicitHeightChanged, this, adjustHeight);
        adjustHeight();
        column->addWidget(m_placeholder);
        column->addStretch();
        m_spinner->hide();
        m_placeholder->hide();

        m_wait.setSingleShot(true);
        m_wait.setTimerType(Qt::PreciseTimer);
        connect(&m_wait, &QTimer::timeout, this, &SettingsPageTransition::checkPage);
        m_slide->onFinished = [guard = QPointer(this)] {
            if (guard) {
                guard->checkPage();
            }
        };

        m_fade.setStartValue(1.0);
        m_fade.setEndValue(0.0);
        m_fade.setEasingCurve(QEasingCurve::InOutCubic);
        connect(&m_fade, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
            m_placeholder->rootObject()->setOpacity(value.toReal());
            m_spinner->rootObject()->setOpacity(value.toReal());
            setPageOpacity(1.0 - value.toReal());
        });
        connect(&m_fade, &QVariantAnimation::finished, this, &SettingsPageTransition::endLoading);
    }

    void navigate(bool fromHome, bool forward, std::function<void()> load)
    {
        m_slide->open(fromHome ? nullptr : parentWidget(), pageRect(), forward, std::move(load));
    }

    void capture(const QString &name)
    {
        finish();
        m_elapsed.start();
        m_phase = Constructing;
        m_fade.setDuration(m_slide->duration());
        m_placeholder->rootObject()->setProperty("text", i18n("Loading %1…", name));
    }

    void start()
    {
        if (m_phase != Constructing) {
            return;
        }
        m_view->layout()->activate();
        parentWidget()->layout()->activate();
        setGeometry(pageRect());
        if (isHidden()) {
            raise();
            show();
        }
        m_phase = Waiting;
        checkPage();
    }

    void finish()
    {
        endLoading();
    }

protected:
    bool eventFilter(QObject *target, QEvent *event) override
    {
        if (target == m_view && event->type() == QEvent::Hide) {
            finish();
        } else if (target == parentWidget() && event->type() == QEvent::Resize && !isHidden()) {
            setGeometry(pageRect());
        } else if (target == m_page && m_phase == Painting && event->type() == QEvent::Paint) {
            // Let the paint finish before exposing the new page.
            m_phase = Painted;
            m_wait.start(0);
        }
        return QWidget::eventFilter(target, event);
    }

private:
    void endLoading()
    {
        m_wait.stop();
        m_fade.stop();
        m_phase = Idle;
        hide();
        setPageOpacity(1.0);
        m_scenes.clear();
        if (m_widgetFade) {
            m_page->setGraphicsEffect(nullptr);
        }
        m_spinner->hide();
        m_placeholder->hide();
        m_placeholder->rootObject()->setOpacity(1.0);
        m_spinner->rootObject()->setOpacity(1.0);
        setAttribute(Qt::WA_TransparentForMouseEvents, false);
    }

    QRect pageRect() const
    {
        auto area = parentWidget()->rect();
        area.setTop(qRound(m_view->headerHeight()));
        return area;
    }

    void setPageOpacity(qreal opacity)
    {
        if (m_widgetFade) {
            m_widgetFade->setOpacity(opacity);
        }
        for (const auto &scene : std::as_const(m_scenes)) {
            if (scene) {
                scene->setOpacity(opacity);
            }
        }
    }

    void hidePageContents()
    {
        // Leave the window surface and Qt Quick stacking untouched. Hide
        // the scene above the KCM root, preserving its own QML bindings.
        for (auto *quick : m_page->findChildren<QQuickWidget *>()) {
            if (quick->isVisible()) {
                m_scenes.append(quick->quickWindow()->contentItem());
            }
        }
        if (m_scenes.isEmpty()) {
            // The page container belongs to ModuleView. Never replace an
            // effect on a module's own controls.
            m_widgetFade = new QGraphicsOpacityEffect;
            m_page->setGraphicsEffect(m_widgetFade);
        }
        setPageOpacity(0.0);
    }

    bool pageBusy() const
    {
        // A native KCM can mark its initial, whole-page busy indicator.
        // Ignore spinners belonging to individual actions or background jobs.
        if (m_page->findChild<KBusyIndicatorWidget *>(u"kcmLoadingIndicator"_s)) {
            return true;
        }
        for (auto *quick : m_page->findChildren<QQuickWidget *>()) {
            if (!quick->isVisible()) {
                continue;
            }
            if (quick->status() == QQuickWidget::Loading) {
                return true;
            }
            // Only watch the current page. Individual controls may stay busy
            // in the background without preventing use of the module.
            auto *root = quick->rootObject();
            auto *stack = root ? root->property("pageStack").value<QObject *>() : nullptr;
            auto *page = stack ? stack->property("currentItem").value<QObject *>() : root;
            if (page && (page->property("loading").toBool() || page->property("busy").toBool())) {
                return true;
            }
        }
        return false;
    }

    void checkPage()
    {
        if (m_phase == Idle || m_phase == Constructing) {
            return;
        }
        // The native surface owns the slide. A ready page must never
        // interrupt its movement or flash the loading message.
        const bool sliding = m_slide->running();
        if (pageBusy()) {
            m_phase = Waiting;
            if (m_scenes.isEmpty() && !m_widgetFade) {
                hidePageContents();
            }
            if (!sliding) {
                m_spinner->setVisible(m_useSpinner);
                m_placeholder->show();
                m_wait.start(32);
            }
            return;
        }
        // An opacity effect suppresses native paint events at zero. The
        // widget tree is ready for its first paint once pageBusy() clears.
        if (!m_widgetFade && m_phase != Painted) {
            m_phase = Painting;
            m_page->update();
            return;
        }
        if (sliding) {
            return;
        }

        // An already-rendered page replaces the empty pane immediately.
        // Only a loader that was actually shown can fade out.
        if (m_placeholder->isHidden() || m_fade.duration() <= 1 || m_elapsed.elapsed() < minimumLoadForFadeMs) {
            endLoading();
            return;
        }
        m_wait.stop();
        m_phase = Idle;
        setAttribute(Qt::WA_TransparentForMouseEvents);
        m_fade.start();
    }

    static constexpr int minimumLoadForFadeMs = 1000;
    IconPageSlide *const m_slide;
    ModuleView *const m_view;
    QWidget *const m_page;
    QQuickWidget *m_spinner;
    QQuickWidget *m_placeholder;
    bool m_useSpinner = false;
    QList<QPointer<QQuickItem>> m_scenes;
    QPointer<QGraphicsOpacityEffect> m_widgetFade;
    QTimer m_wait;
    QElapsedTimer m_elapsed;
    QVariantAnimation m_fade;
    enum Phase { Idle, Constructing, Waiting, Painting, Painted };
    Phase m_phase = Idle;
};

ClassicNavigation::ClassicNavigation(SidebarMode *controller,
                                     QVBoxLayout *window,
                                     QHBoxLayout *content,
                                     QQuickWidget *sidebar,
                                     MenuProxyModel *categories,
                                     const QModelIndex &home)
    : QObject(controller)
    , m_controller(controller)
    , m_sidebar(sidebar)
    , m_categories(categories)
    , m_home(home)
    , m_layouts(new QActionGroup(this))
    , m_navigationHeader(new QQuickWidget(sidebar->engine(), window->parentWidget()))
    , m_slide(new IconPageSlide(window, content, m_navigationHeader))
    , m_pageTransition(new SettingsPageTransition(controller->moduleView(), m_slide))
    , m_filter(new ClassicFilter(controller))
    , m_grid(new QQuickWidget(sidebar->engine(), window->parentWidget()))
    , m_tree(new QTreeView)
{
    m_slide->addGrid(m_grid);
    // Icon and tree views share the sidebar's engine, menu and theme.
    // KCModuleQml renders its page above regular widgets. Keep the
    // overlapping navigation in the same stacking layer on OpenGL.
    m_navigationHeader->setAttribute(Qt::WA_AlwaysStackOnTop);
    m_navigationHeader->setClearColor(Qt::transparent);
    m_navigationHeader->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_navigationHeader->setSource(QUrl(u"qrc:/qt/qml/org/kde/oxygen/systemsettings/IconHeader.qml"_s));
    auto header = m_navigationHeader->rootObject();
    if (!header) {
        qFatal("Could not load the navigation header");
    }
    header->setProperty("navigation", QVariant::fromValue(this));
    connect(controller, &SidebarMode::widthChanged, this, &ClassicNavigation::layoutHeader);
    connect(controller, &SidebarMode::headerHeightChanged, this, &ClassicNavigation::layoutHeader);
    auto back = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_Home), m_navigationHeader);
    connect(back, &QShortcut::activated, this, [this] {
        if (isIconView()) {
            overview();
        }
    });
    auto find = new QShortcut(QKeySequence::Find, m_navigationHeader);
    connect(find, &QShortcut::activated, this, [this] {
        if (m_layout == Tree || (inOverview() && !m_sections->groupPage().isValid()) || overview()) {
            m_navigationHeader->setFocus();
            QMetaObject::invokeMethod(m_navigationHeader->rootObject(), "focusSearch");
        }
    });

    const auto saved = qEnvironmentVariableIsSet("SYSTEMSETTINGS_PREVIEW_ICONS")
        ? u"systemsettings_icon_mode"_s
        : layoutConfig().readEntry("ActiveView", u"systemsettings_icon_mode"_s);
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
    sidebar->engine()->rootContext()->setContextProperty(u"oxygenWidgetStyle"_s, QApplication::style()->name());
    // Expose the layout choice only to the local form templates. It is
    // already checked when the first KCM is created, including direct opens.
    if (QFile::exists(u":/oxygen/forms/FormMetrics.qml"_s)) {
        sidebar->engine()->rootContext()->setContextProperty(u"oxygenIconView"_s, m_layouts->actions().at(Icons));
        sidebar->engine()->rootContext()->setContextProperty(u"oxygenNavigation"_s, this);
    }

    // Keep filters local. The QML sidebar has independent search and selection models.
    m_filter->setSourceModel(categories);
    m_filter->setFilterRole(MenuModel::UserFilterRole);
    m_filter->setFilterCaseSensitivity(Qt::CaseInsensitive);

    m_grid->setAccessibleName(i18n("All Settings"));
    m_sections = new IconSections(m_filter, this);
    m_grid->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_grid->setSource(QUrl(u"qrc:/qt/qml/org/kde/oxygen/systemsettings/IconGrid.qml"_s));
    if (!m_grid->rootObject()) {
        qFatal("Could not load the Icon View grid");
    }
    m_grid->rootObject()->setProperty("navigation", QVariant::fromValue(this));
    m_grid->rootObject()->setProperty("titles", m_sections->sectionTitles());
    sizeGrid();
    m_groupSidebar = new GroupSidebar(sidebar->engine(), m_sections, this, controller->moduleView());
    m_groupSidebar->installEventFilter(this);
    content->removeWidget(sidebar);
    controller->moduleView()->setNavigation(sidebar, m_groupSidebar, m_tree);
    sidebar->rootObject()->setProperty("groupNavigation", QVariant::fromValue(this));
    m_tree->setAccessibleName(i18n("Settings pages"));
    m_tree->setHeaderHidden(true);
    m_tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tree->setIconSize(QSize(22, 22));
    m_tree->setFrameShape(QFrame::NoFrame);
    m_tree->setModel(m_filter);
    connect(m_sections, &QAbstractItemModel::modelReset, this, [this] {
        if (isIconView() && m_sections->groupPage().isValid()) {
            updateWidgets();
        }
    });
    connect(sidebarModel(), &QAbstractItemModel::modelReset, this, [this] {
        if (m_layout == Sidebar) {
            Q_EMIT sidebarSelectionChanged();
        }
    }, Qt::QueuedConnection);
    connect(controller, &SidebarMode::defaultsIndicatorsVisibleChanged, this, [this] {
        m_tree->viewport()->update();
    });
    if (!m_tree->style()->styleHint(QStyle::SH_ItemView_ActivateItemOnSingleClick, nullptr, m_tree)) {
        connect(m_tree, &QAbstractItemView::clicked, this, &ClassicNavigation::activate);
    }
    connect(m_tree, &QAbstractItemView::activated, this, [this](const QModelIndex &index) {
        if (m_tree->isVisible()) {
            activate(index);
        }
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

bool ClassicNavigation::inGroup() const
{
    return m_layout != Tree && m_hasPage && m_sections->groupPage().isValid();
}

bool ClassicNavigation::eventFilter(QObject *watched, QEvent *event)
{
    // Handle Back when the icon panel has focus. Leave shortcuts inside
    // a settings page to the module itself.
    if (watched == m_groupSidebar && inGroup()
        && (event->type() == QEvent::ShortcutOverride || event->type() == QEvent::KeyPress)) {
        auto *key = static_cast<QKeyEvent *>(event);
        if (key->matches(QKeySequence::Back) || key->key() == Qt::Key_Escape) {
            key->accept();
            if (event->type() == QEvent::KeyPress) {
                overview();
            }
            return true;
        }
    }
    return QObject::eventFilter(watched, event);
}

bool ClassicNavigation::overview()
{
    auto modules = m_controller->moduleView();
    if (!modules->resolveChanges()) {
        return false;
    }
    const auto group = m_sections->groupPage();
    // Back can arrive before the first frame starts constructing the page.
    m_slide->finish();
    const auto previous = isIconView() && (m_hasPage || group.isValid()) ? m_slide->captureForBack() : QPixmap();
    m_pageTransition->finish();
    modules->closeModules();
    modules->hide();
    m_page = QModelIndex();
    m_hasPage = false;
    if (m_layout == Tree) {
        QMetaObject::invokeMethod(m_navigationHeader->rootObject(), "clearSearch");
    }
    m_layout = Icons;
    m_sections->setGroup({});
    updateWidgets();
    if (group.isValid()) {
        for (int row = 0; row < m_sections->rowCount(); ++row) {
            const auto idx = m_sections->index(row, 0);
            if (idx.data(IconSections::GroupRole).toModelIndex() == group) {
                QMetaObject::invokeMethod(m_grid->rootObject(), "selectRow", Q_ARG(int, row), Q_ARG(bool, true));
                break;
            }
        }
    }
    giveFocus();
    Q_EMIT m_controller->viewChanged(false);
    m_slide->back(previous);
    return true;
}

void ClassicNavigation::choose(Layout layout)
{
    if (layout == m_layout) {
        return;
    }
    // A sidebar overview can cover more pages than the original icon.
    // Resolve edits before replacing its common controls.
    if (layout == Sidebar && inGroup() && !m_page.isValid() && !m_controller->moduleView()->resolveChanges()) {
        updateWidgets();
        return;
    }
    if (layout == Tree && m_hasPage && !m_page.isValid() && !overview()) {
        updateWidgets();
        return;
    }
    m_pageTransition->finish();
    m_slide->finish();
    if (layout == Icons && !overview()) {
        updateWidgets();
        return;
    }
    QMetaObject::invokeMethod(m_navigationHeader->rootObject(), "clearSearch");
    m_layout = layout;
    if (layout == Sidebar && m_page.isValid()) {
        m_sections->selectParent(m_filter->mapFromSource(m_page), true);
    } else if (layout == Sidebar && inGroup()) {
        const auto page = m_sections->groupPage();
        const auto group = m_sections->parentGroup(page, true);
        if (group.isValid()) {
            showGroup(group);
        } else {
            loadPage(page);
        }
    } else if (layout != Sidebar) {
        m_sections->setGroup({});
    }
    if (!m_hasPage && !inOverview()) {
        m_controller->loadModule(m_home.isValid() ? QModelIndex(m_home) : m_categories->index(0, 0));
    }
    updateWidgets();
    giveFocus();
    auto config = layoutConfig();
    config.writeEntry("ActiveView", m_layouts->checkedAction()->data().toString());
    config.sync();
}

void ClassicNavigation::openGroup(const QModelIndex &group)
{
    auto *modules = m_controller->moduleView();
    if (!modules->resolveChanges()) {
        return;
    }
    if (m_layout == Sidebar) {
        showGroup(group);
        return;
    }
    m_pageTransition->navigate(inOverview(), inOverview(), [this, target = QPersistentModelIndex(group)] {
        if (target.isValid()) {
            showGroup(target);
        }
    });
}

void ClassicNavigation::showGroup(const QModelIndex &group, const QModelIndex &heading)
{
    auto *modules = m_controller->moduleView();
    pageLoading(group.data(Qt::DisplayRole).toString());
    QMetaObject::invokeMethod(m_navigationHeader->rootObject(), "clearSearch");
    m_sections->setGroup(group, m_layout == Sidebar);
    modules->closeModules();
    m_page = QModelIndex();
    m_subgroup = heading;
    const auto title = heading.isValid() ? heading.data().toString() : m_sections->groupTitle();
    QList<QPersistentModelIndex> pages;
    // The pinned parent spans every page. A subgroup ends at the next heading.
    for (int row = heading.row() + 1; row < m_sections->rowCount(); ++row) {
        const auto child = m_sections->index(row, 0);
        if (child.data(IconSections::SidebarHeadingRole).toBool()) {
            if (heading.isValid()) {
                break;
            }
            continue;
        }
        pages.append(child.data(IconSections::MenuIndexRole).toModelIndex());
    }
    auto openChild = [this](const QString &id) {
        for (int row = 0; inGroup() && row < m_sections->rowCount(); ++row) {
            const auto idx = m_sections->index(row, 0);
            const auto page = idx.data(IconSections::MenuIndexRole).toModelIndex();
            auto *item = page.data(MenuModel::MenuItemRole).value<MenuItem *>();
            if (item && item->metaData().pluginId() == id) {
                activate(idx);
                return;
            }
        }
    };
    m_hasPage = true;
    modules->showGroup(createGroupSettings(modules, title, pages, openChild, GroupScope::Group, m_sections->groupIconName()));
    updateWidgets();
    if (isIconView()) {
        m_pageTransition->start();
    }
}

QAbstractItemModel *ClassicNavigation::sidebarModel() const
{
    return m_sections->sidebarModel();
}

// A multi-page KCM can lend its own list to the sidebar. It retains the
// settings backend, including edits that have not yet been applied.
void ClassicNavigation::registerModulePages(QAbstractItemModel *pages)
{
    m_modulePages = pages;
    m_modulePageRow = -1;
}

QAbstractItemModel *ClassicNavigation::sidebarPages() const
{
    if (m_layout != Sidebar) {
        return nullptr;
    }
    return inGroup() ? static_cast<QAbstractItemModel *>(m_sections) : m_modulePages.data();
}

int ClassicNavigation::sidebarRow() const
{
    return m_sections->sidebarRow(inGroup() ? m_sections->groupPage() : m_filter->mapFromSource(m_page));
}

int ClassicNavigation::sidebarPageRow() const
{
    if (inGroup()) {
        return m_page.isValid() ? activeIcon().row() : m_subgroup.row();
    }
    return m_modulePages ? m_modulePageRow : -1;
}

QString ClassicNavigation::moduleIconName(QObject *module) const
{
    const auto *kcm = qobject_cast<KAbstractConfigModule *>(module);
    return kcm ? kcm->metaData().iconName() : QString();
}

QString ClassicNavigation::sidebarTitle() const
{
    return m_modulePages && !inGroup() ? m_page.data().toString() : m_sections->groupTitle();
}

QString ClassicNavigation::sidebarIconName() const
{
    return m_modulePages && !inGroup() ? m_page.data(MenuModel::IconNameRole).toString() : m_sections->groupIconName();
}

void ClassicNavigation::openSidebarSection(const QModelIndex &item)
{
    const int row = item.row();
    if (sidebarRow() == row) {
        Q_EMIT sidebarSelectionChanged();
        return;
    }
    auto *modules = m_controller->moduleView();
    if (!modules->resolveChanges()) {
        Q_EMIT sidebarSelectionChanged();
        return;
    }

    const auto title = item.data().toString();
    const auto sources = m_sections->selectSection(row);
    modules->closeModules();
    m_page = QModelIndex();
    m_hasPage = true;

    // Open the full KCM through the normal sidebar path so its actual
    // parent group and the selected child are restored together.
    auto openPage = [this, sources](const QString &id) {
        for (const auto &source : sources) {
            auto *page = source.data(MenuModel::MenuItemRole).value<MenuItem *>();
            if (page && page->metaData().pluginId() == id) {
                activate(source);
                return;
            }
        }
    };
    modules->showGroup(createGroupSettings(modules, title, sources, openPage, GroupScope::Section, m_sections->groupIconName()));
    updateWidgets();
}

void ClassicNavigation::openSidebarItem(int row)
{
    if (m_layout != Sidebar) {
        return;
    }
    if (m_modulePages && row == sidebarRow()) {
        m_modulePageRow = -1;
        Q_EMIT sidebarSelectionChanged();
        return;
    }
    const auto item = sidebarModel()->index(row, 0);
    if (!item.isValid()) {
        return;
    }
    if (item.data(IconSections::SidebarHeadingRole).toBool() && !item.data(IconSections::MenuIndexRole).toModelIndex().isValid()) {
        openSidebarSection(item);
        return;
    }
    const auto group = item.data(IconSections::GroupRole).toModelIndex();
    if (group.isValid()) {
        if (inGroup() && group == m_sections->groupPage() && !m_page.isValid() && !m_subgroup.isValid()) {
            Q_EMIT sidebarSelectionChanged();
        } else {
            openGroup(group);
        }
    } else {
        activate(item.data(IconSections::MenuIndexRole).toModelIndex());
    }
}

void ClassicNavigation::openGroupPage(int row)
{
    if (m_layout == Sidebar && m_modulePages && row >= 0 && row < m_modulePages->rowCount()) {
        m_modulePageRow = row;
        Q_EMIT sidebarSelectionChanged();
    } else if (inGroup()) {
        const auto item = m_sections->index(row, 0);
        if (m_layout == Sidebar && item.data(IconSections::SidebarHeadingRole).toBool()) {
            if (row == sidebarPageRow() || !m_controller->moduleView()->resolveChanges()) {
                Q_EMIT sidebarSelectionChanged();
                return;
            }
            showGroup(m_sections->groupPage(), item);
        } else {
            activate(item);
        }
    }
}

void ClassicNavigation::activate(QModelIndex index)
{
    const auto clicked = index;
    if (index.model() == m_sections) {
        if (!(index.flags() & Qt::ItemIsEnabled)) {
            return;
        }
        const auto group = index.data(IconSections::GroupRole).toModelIndex();
        if (group.isValid()) {
            openGroup(group);
            return;
        }
        index = index.data(IconSections::MenuIndexRole).toModelIndex();
    }
    if (!index.isValid()) {
        return;
    }
    if (!isIconView()) {
        loadPage(index);
        if (m_layout == Tree) {
            selectPage();
        }
        return;
    }
    const auto old = inGroup() ? activeIcon() : QModelIndex();
    if ((inGroup() && clicked.model() == m_sections && clicked == old) || !m_controller->moduleView()->resolveChanges()) {
        selectPage();
        return;
    }
    const bool home = inOverview();
    m_pageTransition->navigate(home, home || clicked.row() > old.row(), [this, home, target = QPersistentModelIndex(index)] {
        if (!target.isValid()) {
            return;
        }
        if (home) {
            const auto group = m_sections->parentGroup(target);
            QMetaObject::invokeMethod(m_navigationHeader->rootObject(), "clearSearch");
            m_sections->setGroup(group);
        }
        loadPage(target);
        selectPage();
    });
}

bool ClassicNavigation::openModule(const QString &pluginId)
{
    const QPersistentModelIndex target = m_controller->moduleIndex(pluginId);
    if (!target.isValid()) {
        return false;
    }
    // Let the shortcut finish handling the click before unloading its page.
    QTimer::singleShot(0, this, [this, target] {
        m_controller->loadModule(target);
    });
    return true;
}

void ClassicNavigation::loadPage(QModelIndex index)
{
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
}

// SidebarMode calls this only after the user has resolved pending edits.
void ClassicNavigation::pageLoading(const QString &name)
{
    if (isIconView()) {
        m_pageTransition->capture(name);
    }
}

void ClassicNavigation::pageOpened(QModelIndex index)
{
    if (index.isValid() && m_categories->rowCount(index) > 0) {
        index = m_categories->index(0, 0, index);
    }
    // Command-line opens and Quick Settings shortcuts skip activate(). Restore their
    // sibling icons so the direct preview behaves like a click in the grid.
    if (m_layout == Sidebar || (isIconView() && !m_sections->groupPage().isValid())) {
        m_sections->selectParent(m_filter->mapFromSource(index), m_layout == Sidebar);
    }
    m_page = index;
    m_subgroup = QModelIndex();
    m_hasPage = true;
    if (m_layout == Icons) {
        QMetaObject::invokeMethod(m_navigationHeader->rootObject(), "clearSearch");
    }
    updateWidgets();
    if (isIconView()) {
        m_pageTransition->start();
    }
}

QModelIndex ClassicNavigation::activeIcon() const
{
    const auto page = m_filter->mapFromSource(m_page);
    for (int row = 0; page.isValid() && row < m_sections->rowCount(); ++row) {
        const auto idx = m_sections->index(row, 0);
        if (idx.data(IconSections::MenuIndexRole).toModelIndex() == page) {
            return idx;
        }
    }
    return {};
}

void ClassicNavigation::selectPage()
{
    if (m_layout == Sidebar || m_modulePages) {
        Q_EMIT sidebarSelectionChanged();
    }
    if (m_layout == Sidebar) {
        return;
    }
    if (inGroup()) {
        m_groupSidebar->selectPage(activeIcon().row());
        return;
    }
    const auto page = m_filter->mapFromSource(m_page);
    if (m_layout == Tree && page.isValid()) {
        m_tree->expand(page.parent());
        m_tree->setCurrentIndex(page);
    }
}

void ClassicNavigation::filterPages(const QString &text)
{
    if (m_layout == Tree) {
        m_filter->setFilterFixedString(text.trimmed());
        if (!text.isEmpty()) {
            m_tree->expandAll();
        }
        selectPage();
        return;
    }
    auto *header = m_navigationHeader->rootObject();
    m_sections->search(text.trimmed(), header->property("fadeDuration").toInt());
    updateWidgets();
    const auto best = bestIcon();
    header->setProperty("noMatches", !text.trimmed().isEmpty() && !m_sections->searchDeferred() && !best.isValid());
    if (inOverview() && best.isValid()) {
        QMetaObject::invokeMethod(m_grid->rootObject(), "selectRow", Q_ARG(int, best.row()), Q_ARG(bool, false));
    }
}

QModelIndex ClassicNavigation::bestIcon() const
{
    if (m_sections->searchDeferred()) {
        return {};
    }
    const auto *model = m_sections;
    QModelIndex best;
    int bestRank = 0;
    for (int row = 0; row < model->rowCount(); ++row) {
        const auto candidate = model->index(row, 0);
        const int rank = candidate.data(IconSections::MatchRankRole).toInt();
        if (rank > bestRank) {
            best = candidate;
            bestRank = rank;
        }
    }
    return best;
}

void ClassicNavigation::openIcon(int row)
{
    if (inOverview()) {
        activate(m_sections->index(row, 0));
    }
}

void ClassicNavigation::openGroupOverview()
{
    if (inGroup() && m_page.isValid()) {
        openGroup(m_sections->groupPage());
    }
}

void ClassicNavigation::firstResult(bool open)
{
    if (m_layout == Tree) {
        const auto first = m_filter->index(0, 0);
        if (open) {
            activate(first);
        } else if (first.isValid()) {
            m_tree->setCurrentIndex(first);
            m_tree->setFocus(Qt::TabFocusReason);
        }
        return;
    }
    const auto index = bestIcon();
    if (!inOverview() || !index.isValid()) {
        return;
    }
    if (open) {
        // The parent and its first page sometimes have the same title.
        // Enter on an exact search still goes directly to that page.
        const bool exact = index.data(IconSections::MatchRankRole).toInt() == IconSections::ExactMatch;
        activate(exact ? index.data(IconSections::MenuIndexRole).toModelIndex() : index);
    } else {
        QMetaObject::invokeMethod(m_grid->rootObject(), "selectRow", Q_ARG(int, index.row()), Q_ARG(bool, true));
        m_grid->setFocus();
    }
}

void ClassicNavigation::sizeGrid()
{
    const int em = m_grid->fontMetrics().height();
    const int available = m_navigationHeader->parentWidget()->width() - 26
        - m_grid->style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, m_grid);
    const int minimum = qMax(96, qRound(em * 5.5));
    const int cell = qBound(minimum, available / IconSections::MaxColumns, qMax(minimum, 10 * em));
    m_grid->rootObject()->setProperty("cellWidth", cell);
    m_grid->rootObject()->setProperty("gridWidth", qMax(cell, available));
    const int iconSize = m_grid->rootObject()->property("iconSize").toInt();
    m_sections->setGridMetrics(QSize(cell, iconSize + 14 + em * 3), qMax(cell, available));
}

void ClassicNavigation::layoutHeader()
{
    auto header = m_navigationHeader->rootObject();
    auto host = m_navigationHeader->parentWidget();
    const int height = qRound(m_controller->headerHeight());
    header->setProperty("panelWindowWidth", (m_layout == Tree || inGroup()) ? host->width() : 0);
    const int column = header->property("columnWidth").toInt();
    m_groupSidebar->setFixedWidth(column);
    m_tree->setFixedWidth(column);
    sizeGrid();
    const int width = inOverview() ? host->width() : column;
    const int inset = isIconView() && m_hasPage && !inGroup() ? column : 0;
    m_slide->setContentsMargins(0, inOverview() ? height : 0, 0, 0);
    m_controller->moduleView()->setHeaderInset(inset);
    header->setProperty("overview", inOverview());
    header->setProperty("treeView", m_layout == Tree);
    header->setProperty("inset", inset);
    m_navigationHeader->resize(width, height);
    m_navigationHeader->move(host->isRightToLeft() ? host->width() - width : 0, 0);
}

void ClassicNavigation::updateWidgets()
{
    m_layouts->actions().at(m_layout)->setChecked(true);
    // A hidden QQuickWidget can still claim Ctrl+F through its SearchField.
    // Keep the shared divider color independent of the search field's state.
    m_sidebar->rootObject()->setProperty("navigationEnabled", m_layout == Sidebar);
    m_sidebar->setVisible(m_layout == Sidebar);
    m_navigationHeader->setVisible(m_layout != Sidebar);
    m_slide->showBody(!inOverview());
    m_groupSidebar->showGroup(isIconView() && inGroup(), m_sections->groupTitle(), m_sections->groupIconName());
    m_grid->rootObject()->setProperty("pages", QVariant::fromValue<QAbstractItemModel *>(inOverview() ? m_sections : nullptr));
    m_grid->setVisible(inOverview());
    m_tree->setVisible(m_layout == Tree);
    QObject *stack = nullptr;
    if (isIconView() && !inOverview()) {
        for (auto *view : m_controller->moduleView()->findChildren<QQuickWidget *>()) {
            if (auto *root = view->rootObject()) {
                stack = root->property("pageStack").value<QObject *>();
                if (stack) {
                    break;
                }
            }
        }
    }
    m_navigationHeader->rootObject()->setProperty("moduleStack", QVariant::fromValue(stack));
    layoutHeader();
    if (m_layout != Sidebar) {
        m_navigationHeader->raise();
    }
    selectPage();
}

void ClassicNavigation::giveFocus()
{
    if (m_layout == Sidebar) {
        m_sidebar->setFocus();
    } else if (inOverview()) {
        m_grid->setFocus();
    } else if (inGroup()) {
        m_groupSidebar->setFocus();
    } else if (!m_tree->isHidden()) {
        m_tree->setFocus();
    } else {
        m_controller->moduleView()->setFocus();
    }
}

OxygenCategoryTitle::OxygenCategoryTitle(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setImplicitHeight(OxygenDrawer::margin + OxygenDrawer::titleHeight(QFontMetrics(QGuiApplication::font())));
    connect(this, &OxygenCategoryTitle::appearanceChanged, this, [this] { update(); });
    connect(this, &QQuickItem::paletteChanged, this, [this] { update(); });
}

void OxygenCategoryTitle::paint(QPainter *painter)
{
    QStyleOption option;
    option.rect = boundingRect().toRect();
    option.palette = QGuiApplication::palette();
    option.direction = QGuiApplication::layoutDirection();
    painter->setFont(QGuiApplication::font());
    option.fontMetrics = painter->fontMetrics();
    option.rect.adjust(OxygenDrawer::margin, OxygenDrawer::margin, -OxygenDrawer::margin, 0);
    OxygenDrawer::paintTitle(m_text, option, painter);
}
