// SPDX-License-Identifier: GPL-2.0-or-later

#include "ClassicNavigation.h"
#include "GroupSettings.h"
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
#include <cmath>

#include <QActionGroup>
#include <QApplication>
#include <QBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QQuickItem>
#include <QQuickWidget>
#include <QShortcut>
#include <QStyledItemDelegate>
#include <QTextLayout>
#include <QToolBar>
#include <QToolButton>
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

// Both levels use the same flat KCategorizedView. Group first, then insert
// matching pages after their parent without changing the source menu.
class IconSections final : public QAbstractListModel
{
public:
    static constexpr int MaxColumns = 7;
    static constexpr int MaxSearchResults = 12;
    enum { MenuIndexRole = Qt::UserRole + 50, MatchRankRole, ChildRole, FadeRole, GroupRole, SlotRole, TravelRole, SwitchRole };
    enum MatchRank { NoMatch, ParentMatch, KeywordMatch, CategoryMatch, NameMatch, ExactMatch };

    IconSections(QAbstractItemModel *menu, KCategorizedView *grid, QObject *parent)
        : QAbstractListModel(parent)
        , m_menu(menu)
        , m_grid(grid)
    {
        m_fade.setStartValue(0.0);
        m_fade.setEndValue(1.0);
        m_fade.setEasingCurve(QEasingCurve::OutQuad);
        connect(&m_fade, &QVariantAnimation::valueChanged, grid->viewport(), qOverload<>(&QWidget::update));
        connect(menu, &QAbstractItemModel::modelReset, this, &IconSections::refresh);
        connect(menu, &QAbstractItemModel::layoutChanged, this, &IconSections::refresh);
        connect(menu, &QAbstractItemModel::rowsInserted, this, &IconSections::refresh);
        connect(menu, &QAbstractItemModel::rowsRemoved, this, &IconSections::refresh);
        connect(menu, &QAbstractItemModel::dataChanged, this, [this] {
            if (!m_rows.isEmpty()) {
                Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, 0));
            }
        });
        refresh();
    }

    QVariantAnimation *motion()
    {
        return &m_fade;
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
        } else {
            m_grid->setGridSize(size);
        }
    }

    QString groupTitle() const
    {
        return m_groupTitle;
    }

    QModelIndex groupPage() const
    {
        return m_groupPage;
    }

    QModelIndex parentGroup(const QModelIndex &page) const
    {
        for (const auto &entry : m_landing) {
            if (entry.pages.size() > 1 && entry.pages.contains(page)) {
                return entry.pages.first();
            }
        }
        return {};
    }

    void setGroup(const QModelIndex &page)
    {
        if (m_groupPage == page) {
            return;
        }
        m_fade.stop();
        m_groupPage = page;
        refresh();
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

    QVariant data(const QModelIndex &index, int role) const override
    {
        if (!index.isValid() || index.row() >= m_rows.size()) {
            return {};
        }
        const auto &entry = m_rows.at(index.row());
        switch (role) {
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
                               i18n("Network and Accounts"),
                               i18n("Hardware"),
                               i18n("System Administration")};
    struct Group {
        Section section;
        QString title;
        QString icon;
        QStringList members;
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
        MatchRank rank = NoMatch;
        QString parentTitle;
        QRect slot;
        int travel = 0;
        qreal initialFade = 0;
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
    KCategorizedView *const m_grid;
    QSize m_cell;
    int m_available = 0;
    QList<Entry> m_landing;
    QList<Entry> m_rows;
    bool m_filtering = false;
    QString m_query;
    QPersistentModelIndex m_groupPage;
    QString m_groupTitle;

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
        const QFontMetrics metrics(resultFont(m_grid->font()));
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
        const int minimum = qMin(regular, qMax(90, 5 * m_grid->fontMetrics().height()));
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
        const int width = qMin(regular, (m_available - childrenWidth) / qMax(1, parentCount));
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

    void showChildren(QList<Entry> &rows)
    {
        m_groupTitle.clear();
        if (!m_groupPage.isValid()) {
            return;
        }
        for (const auto &group : std::as_const(rows)) {
            if (!group.pages.contains(m_groupPage)) {
                continue;
            }
            m_groupTitle = group.title;
            QList<Entry> children;
            for (const auto &page : group.pages) {
                auto &child = children.emplaceBack(group.section, page, nullptr);
                child.match = page;
                child.rank = CategoryMatch;
                child.pages << page;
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
            appendPages(entry, idx);
        }

        m_landing.clear();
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
            m_landing.append(std::move(section));
        }
        setRows(searchRows());
    }

    void setRows(QList<Entry> rows)
    {
        showChildren(rows);
        // KCategorizedView rebuilds its geometry on insertion, not on reset.
        beginResetModel();
        m_rows.clear();
        endResetModel();
        // KCategorizedView uses a fixed pitch to decide where to wrap.
        // Leave that decision to the packed slots while showing results.
        if (m_cell.isValid()) {
            QSize pitch = m_cell;
            for (const auto &row : std::as_const(rows)) {
                if (!row.slot.isEmpty()) {
                    pitch.setWidth(qMin(pitch.width(), row.slot.width()));
                }
            }
            m_grid->setGridSize(pitch);
        }
        if (!rows.isEmpty()) {
            beginInsertRows({}, 0, rows.size() - 1);
            m_rows = std::move(rows);
            endInsertRows();
        }
    }
};

namespace
{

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

// Whole physical pixels at quarter-step desktop scales.
constexpr QSize SwitchSize(36, 20);

// Use the delegate's wrapping rule for long names, including single words.
int captionHeight(const QFont &font, int cellWidth, const QString &text)
{
    QTextLayout layout(text, font);
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    layout.setTextOption(option);
    layout.beginLayout();
    int height = 0;
    for (auto line = layout.createLine(); line.isValid(); line = layout.createLine()) {
        line.setLineWidth(qMax(1, cellWidth - 6));
        height += qCeil(line.height());
    }
    layout.endLayout();
    return height;
}

// The view and its delegate share the same packed rectangles. The base view
// still handles category heights, scrolling, hit testing and keyboard navigation.
class IconGrid final : public KCategorizedView
{
public:
    explicit IconGrid(QQmlEngine *engine)
        : m_engine(engine)
    {
    }

    QRect visualRect(const QModelIndex &index) const override
    {
        const auto cell = KCategorizedView::visualRect(index);
        if (cell.isEmpty()) {
            return cell;
        }
        auto slot = index.data(IconSections::SlotRole).toRect();
        if (slot.isEmpty()) {
            return cell;
        }
        slot.translate(categorySpacing() + categoryDrawer()->leftMargin(), cell.top());
        return QStyle::visualRect(layoutDirection(), viewport()->rect(), slot);
    }

    void doItemsLayout() override
    {
        KCategorizedView::doItemsLayout();
        // A group can change the cell size after the viewport has resized.
        positionSwitches();
    }

    void trackSwitches(IconSections *sections, SidebarMode *controller)
    {
        connect(this, &QAbstractItemView::entered, this, &IconGrid::hoverIcon);
        connect(this, &QAbstractItemView::viewportEntered, this, [this] { hoverIcon({}); });
        // The layout can update its column width after the viewport resizes.
        connect(controller, &SidebarMode::widthChanged, this, &IconGrid::positionSwitches);
        connect(model(), &QAbstractItemModel::rowsInserted, this, &IconGrid::syncSwitches);
        connect(model(), &QAbstractItemModel::modelReset, this, &IconGrid::syncSwitches);
        connect(sections->motion(), &QVariantAnimation::valueChanged, this, &IconGrid::positionSwitches);
    }

protected:
    void leaveEvent(QEvent *event) override
    {
        hoverIcon({});
        KCategorizedView::leaveEvent(event);
    }

    void showEvent(QShowEvent *event) override
    {
        KCategorizedView::showEvent(event);
        syncSwitches();
    }

    void scrollContentsBy(int dx, int dy) override
    {
        KCategorizedView::scrollContentsBy(dx, dy);
        positionSwitches();
    }

    void resizeEvent(QResizeEvent *event) override
    {
        KCategorizedView::resizeEvent(event);
        positionSwitches();
    }

private:
    struct Switch {
        QQuickWidget *widget = nullptr;
        QPersistentModelIndex index;
    };
    QQmlEngine *const m_engine;
    QHash<QString, Switch> m_switches;

    void hoverIcon(const QModelIndex &index)
    {
        for (const auto &toggle : std::as_const(m_switches)) {
            if (auto *root = toggle.widget->rootObject()) {
                root->setProperty("tileHovered", index.isValid() && index == toggle.index);
            }
        }
    }

    void syncSwitches()
    {
        if (!isVisible() || !model()) {
            return;
        }
        hoverIcon({});
        // Each service keeps one live control across search and navigation.
        for (auto &toggle : m_switches) {
            toggle.index = QModelIndex();
        }
        for (int i = 0; i < model()->rowCount(); ++i) {
            const auto idx = model()->index(i, 0);
            const auto component = idx.data(IconSections::SwitchRole).toString();
            if (component.isEmpty()) {
                continue;
            }
            auto &toggle = m_switches[component];
            toggle.index = idx;
            if (!toggle.widget) {
                auto *widget = new QQuickWidget(m_engine, viewport());
                toggle.widget = widget;
                widget->setAttribute(Qt::WA_AlwaysStackOnTop);
                widget->setAttribute(Qt::WA_NoMousePropagation);
                widget->setResizeMode(QQuickWidget::SizeRootObjectToView);
                widget->setClearColor(Qt::transparent);
                widget->setSource(QUrl(u"qrc:/qt/qml/org/kde/systemsettings/%1.qml"_s.arg(component)));
                if (auto *root = widget->rootObject()) {
                    widget->setToolTip(root->property("label").toString());
                }
            }
        }
        positionSwitches();
    }

    void positionSwitches()
    {
        if (!isVisible()) {
            return;
        }
        for (const auto &toggle : std::as_const(m_switches)) {
            auto *widget = toggle.widget;
            auto *root = widget->rootObject();
            const QModelIndex index = toggle.index;
            if (!root || !index.isValid()) {
                widget->hide();
                continue;
            }

            auto cell = visualRect(index);
            const int travel = index.data(IconSections::TravelRole).toInt();
            cell.translate(isRightToLeft() ? -travel : travel, 0);
            const int label = captionHeight(font(), cell.width(), index.data().toString());
            const int top = cell.top() + iconSize().height() + 11 + label;
            const QRect rect(QPoint(cell.center().x() - SwitchSize.width() / 2, top), SwitchSize);
            if (!cell.contains(rect) || !viewport()->rect().intersects(rect)) {
                widget->hide();
                continue;
            }
            widget->setGeometry(rect);
            root->setOpacity(1.0 - 0.72 * index.data(IconSections::FadeRole).toReal());
            root->setEnabled(!travel && index.flags().testFlag(Qt::ItemIsEnabled));
            widget->show();
        }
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
        const int travel = index.data(IconSections::TravelRole).toInt();
        const bool rtl = opt.direction == Qt::RightToLeft;
        p->translate(rtl ? -travel : travel, 0);
        p->setClipRect(opt.rect, Qt::IntersectClip);
        const auto style = opt.widget->style();
        const qreal fade = index.data(IconSections::FadeRole).toReal();
        if (!(index.flags() & Qt::ItemIsEnabled)) {
            opt.state &= ~(QStyle::State_Enabled | QStyle::State_Selected | QStyle::State_MouseOver | QStyle::State_HasFocus);
        }
        style->drawPrimitive(QStyle::PE_PanelItemViewItem, &opt, p, opt.widget);
        const auto rect = opt.rect.adjusted(3, 5, -3, -3);
        const bool child = index.data(IconSections::ChildRole).toBool();
        const bool hasNextChild = index.siblingAtRow(index.row() + 1).data(IconSections::ChildRole).toBool();
        QRect iconRect(QPoint(), child ? QSize(22, 22) : option.decorationSize);
        iconRect.moveCenter(QPoint(rect.center().x(), rect.top() + option.decorationSize.height() - iconRect.height() / 2));
        if (child) {
            opt.font = resultFont(opt.font);
        } else if (hasNextChild) {
            opt.font.setWeight(qMax(opt.font.weight(), QFont::DemiBold));
        }
        if (!travel && (child || hasNextChild)) {
            // Each cell draws its piece of a single branch starting at the parent.
            const int start = rtl ? opt.rect.right() : opt.rect.left();
            const int end = rtl ? opt.rect.left() : opt.rect.right();
            const int root = rtl ? iconRect.left() - 5 : iconRect.right() + 5;
            const int x = iconRect.center().x();
            const int y = rect.top() + 4;
            auto ink = opt.palette.text().color();
            ink.setAlphaF(0.13);
            p->setPen(ink);
            p->drawLine(child ? start : root, y, hasNextChild ? end : x, y);
            if (child) {
                p->drawLine(x, y, x, iconRect.top() - 3);
            }
        }
        if (fade < 1.0) {
            p->setOpacity(1.0 - fade);
            opt.icon.paint(p, iconRect, Qt::AlignCenter, opt.state & QStyle::State_MouseOver ? QIcon::Active : QIcon::Normal);
        }
        if (!child && fade > 0) {
            p->setOpacity(0.48 * fade);
            opt.icon.paint(p, iconRect, Qt::AlignCenter, QIcon::Disabled);
        }
        // Let the icons separate before bringing in the child labels.
        p->setOpacity(child ? qMax(0.0, 1.0 - 3.5 * fade) : 1.0 - 0.64 * fade);
        const auto textRect = rect.adjusted(0, option.decorationSize.height() + 4, 0, 0);
        p->setFont(opt.font);
        // Breeze uses a pale selection when focus moves to the module.
        // Oxygen also keeps the normal label color on its gradient.
        const auto styleName = style->objectName();
        const bool strongSelection = (opt.state & QStyle::State_Selected)
            && !styleName.contains(u"oxygen"_s, Qt::CaseInsensitive)
            && (opt.widget->hasFocus() || !styleName.contains(u"breeze"_s, Qt::CaseInsensitive));
        p->setPen(opt.palette.color(strongSelection ? QPalette::HighlightedText : QPalette::Text));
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

// Keep the incoming page live. The outgoing frame lives only until the slide
// ends, so going back can still close the KCM immediately after resolveChanges().
class IconPageSlide final : public QVBoxLayout
{
public:
    IconPageSlide(QVBoxLayout *window, QHBoxLayout *content, QQuickWidget *header)
        : m_page(new QWidget(window->parentWidget()))
        , m_header(header)
        , m_previous(new QLabel(window->parentWidget()))
    {
        window->removeItem(content);
        window->addLayout(this, 1);
        setContentsMargins(0, 0, 0, 0);
        // Translating the layout itself would shrink offscreen widgets at
        // the left edge, causing the icons and forms to reflow on every frame.
        auto *column = new QVBoxLayout(m_page);
        column->setContentsMargins(0, 0, 0, 0);
        column->setSpacing(0);
        m_body = new QWidget(m_page);
        m_body->setLayout(content);
        column->addWidget(m_body, 1);
        addWidget(m_page);
        m_previous->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_previous->hide();
        m_motion.setEasingCurve(QEasingCurve::InOutCubic);
        m_motion.setEndValue(0);
        connect(&m_motion, &QVariantAnimation::valueChanged, this, [this] {
            positionPages();
        });
        connect(&m_motion, &QVariantAnimation::finished, this, &IconPageSlide::finish);
    }

    void addGrid(QWidget *grid)
    {
        m_page->layout()->addWidget(grid);
    }

    void showBody(bool visible)
    {
        m_body->setVisible(visible);
    }

    QPixmap capture()
    {
        // InOutCubic is symmetric. Reversing mid-slide should resume at the
        // same position instead of jumping all the way to the other page.
        m_resumeTime = m_distance ? m_motion.duration() - m_motion.currentTime() : 0;
        finish();
        const int duration = m_header->rootObject()->property("slideDuration").toInt();
        if (duration <= 1 || m_resumeTime >= duration || !parentWidget()->isVisible()) {
            return {};
        }
        m_motion.setDuration(duration);
        return parentWidget()->grab();
    }

    void start(const QPixmap &previous, bool forward)
    {
        if (previous.isNull()) {
            return;
        }
        auto *host = parentWidget();
        m_distance = (forward != host->isRightToLeft() ? 1 : -1) * host->width();
        m_previous->setPixmap(previous);
        m_previous->setGeometry(host->rect());
        m_previous->show();
        m_motion.setStartValue(m_distance);
        m_motion.start();
        m_motion.setCurrentTime(m_resumeTime);
        positionPages();
    }

    void finish()
    {
        if (!m_distance) {
            return;
        }
        m_motion.stop();
        m_distance = 0;
        m_previous->hide();
        m_previous->clear();
        positionPages();
    }

    void setGeometry(const QRect &rect) override
    {
        QLayout::setGeometry(rect);
        if (m_distance && rect.size() != m_previous->size()) {
            finish();
        } else {
            positionPages();
        }
    }

    void positionPages()
    {
        if (!geometry().isValid()) {
            return;
        }
        const int offset = m_distance ? m_motion.currentValue().toInt() : 0;
        m_page->setGeometry(contentsRect().translated(offset, 0));
        m_header->move(offset + (parentWidget()->isRightToLeft() ? parentWidget()->width() - m_header->width() : 0), 0);
        if (m_distance) {
            m_previous->move(offset - m_distance, 0);
        }
    }

private:
    QWidget *const m_page;
    QWidget *m_body;
    QQuickWidget *const m_header;
    QLabel *const m_previous;
    QVariantAnimation m_motion;
    int m_distance = 0;
    int m_resumeTime = 0;
};

// Keep the interactive grid and button row stationary. The incoming page
// stays live, including QQuickWidgets that composite over ordinary widgets.
class GroupPageSlide final : public QLabel
{
public:
    explicit GroupPageSlide(ModuleView *view)
        : QLabel(view)
        , m_view(view)
        , m_page(view->pageArea())
    {
        hide();
        setAutoFillBackground(true);
        setAlignment(Qt::AlignLeft | Qt::AlignTop);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        m_page->installEventFilter(this);
        m_view->installEventFilter(this);
        m_motion.setEndValue(0);
        m_motion.setEasingCurve(QEasingCurve::InOutCubic);
        connect(&m_motion, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
            if (m_distance) {
                position(value.toInt());
            }
        });
        connect(&m_motion, &QVariantAnimation::finished, this, &GroupPageSlide::finish);
    }

    void capture(int duration)
    {
        finish();
        if (duration <= 1 || !m_view->isVisible()) {
            return;
        }
        m_motion.setDuration(duration);
        // The QML title is part of the page, the QWidget title is separate.
        // Leave both out of the outgoing snapshot.
        auto area = m_page->geometry();
        area.setTop(qMax(area.top(), qRound(m_view->headerHeight())));
        setPixmap(m_view->grab(area));
        setGeometry(area);
        raise();
        show();
    }

    void start(bool fromRight)
    {
        if (isHidden()) {
            return;
        }
        m_view->layout()->activate();
        m_distance = fromRight ? width() : -width();
        position(m_distance);
        m_motion.setStartValue(m_distance);
        m_motion.start();
    }

    void finish()
    {
        m_motion.stop();
        if (m_distance) {
            m_distance = 0;
            position(0);
        }
        hide();
        clear();
    }

protected:
    bool eventFilter(QObject *target, QEvent *event) override
    {
        if (target == m_view && (event->type() == QEvent::Resize || event->type() == QEvent::Hide)) {
            finish();
        } else if (target == m_page && m_distance && event->type() == QEvent::Move && m_page->x() != m_offset) {
            // A newly loaded KCM can trigger a second layout pass as its
            // size hints settle. Keep it at the current animation position.
            m_page->move(m_offset, m_page->y());
        }
        return QLabel::eventFilter(target, event);
    }

private:
    void position(int offset)
    {
        m_offset = offset;
        m_page->move(offset, m_page->y());
        move(offset - m_distance, y());
    }

    ModuleView *const m_view;
    QWidget *const m_page;
    QVariantAnimation m_motion;
    int m_distance = 0;
    int m_offset = 0;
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
    , m_toolbar(new QToolBar)
    , m_layouts(new QActionGroup(this))
    , m_iconHeader(new QQuickWidget(sidebar->engine(), window->parentWidget()))
    , m_slide(new IconPageSlide(window, content, m_iconHeader))
    , m_groupSlide(new GroupPageSlide(controller->moduleView()))
    , m_search(new QLineEdit(m_toolbar))
    , m_filter(new ClassicFilter(controller))
    , m_grid(new IconGrid(sidebar->engine()))
    , m_tree(new QTreeView)
    , m_empty(new QLabel(i18n("No settings match your search.")))
{
    window->insertWidget(0, m_toolbar);
    content->insertWidget(0, m_tree);
    m_slide->addGrid(m_grid);
    content->insertWidget(0, m_empty, 1);
    m_empty->setAlignment(Qt::AlignCenter);
    m_toolbar->setIconSize(QSize(22, 22));
    m_toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    // The icon header shares the sidebar's engine, menu and theme.
    // KCModuleQml renders its page above regular widgets. Keep the
    // overlapping navigation in the same stacking layer on OpenGL.
    m_iconHeader->setAttribute(Qt::WA_AlwaysStackOnTop);
    m_iconHeader->setClearColor(Qt::transparent);
    m_iconHeader->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_iconHeader->setSource(QUrl(u"qrc:/qt/qml/org/kde/systemsettings/IconHeader.qml"_s));
    auto header = m_iconHeader->rootObject();
    if (!header) {
        qFatal("Could not load the Icon View header");
    }
    header->setProperty("navigation", QVariant::fromValue(this));
    connect(controller, &SidebarMode::widthChanged, this, &ClassicNavigation::layoutHeader);
    connect(controller, &SidebarMode::headerHeightChanged, this, &ClassicNavigation::layoutHeader);
    auto back = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_Home), m_iconHeader);
    connect(back, &QShortcut::activated, this, &ClassicNavigation::overview);
    auto searchIcons = new QShortcut(QKeySequence::Find, m_iconHeader);
    connect(searchIcons, &QShortcut::activated, this, [this] {
        if ((inOverview() && !m_sections->groupPage().isValid()) || overview()) {
            m_iconHeader->setFocus();
            QMetaObject::invokeMethod(m_iconHeader->rootObject(), "focusSearch");
        }
    });
    auto configure = menuButton(m_toolbar, u"configure"_s, i18n("Configure"));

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
    m_toolbar->addWidget(m_search);
    auto find = new QShortcut(QKeySequence::Find, m_toolbar);
    connect(find, &QShortcut::activated, this, [this] {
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
    m_grid->setCategorySpacing(6);
    auto icons = new KCategorizedSortFilterProxyModel(this);
    icons->setCategorizedModel(true);
    m_sections = new IconSections(m_filter, m_grid, icons);
    sizeGrid();
    // KCategorizedView keeps a non-persistent hover index. Clear it while
    // the proxy index still belongs to the old grid, before the proxy resets.
    connect(m_sections, &QAbstractItemModel::modelAboutToBeReset, m_grid, [this] {
        QEvent leave(QEvent::Leave);
        QCoreApplication::sendEvent(m_grid, &leave);
    });
    icons->setSourceModel(m_sections);
    m_grid->setModel(icons);
    static_cast<IconGrid *>(m_grid)->trackSwitches(m_sections, controller);
    m_grid->installEventFilter(this);

    m_tree->setAccessibleName(i18n("Settings pages"));
    m_tree->setHeaderHidden(true);
    m_tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tree->setIconSize(QSize(22, 22));
    m_tree->setFixedWidth(15 * em);
    m_tree->setModel(m_filter);
    connect(m_sections, &QAbstractItemModel::rowsInserted, this, [this] {
        if (isIconView() && m_sections->groupPage().isValid()) {
            updateWidgets();
        }
    });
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
        activate(m_filter->index(0, 0));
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
    return isIconView() && m_hasPage && m_sections->groupPage().isValid();
}

bool ClassicNavigation::eventFilter(QObject *watched, QEvent *event)
{
    // Handle Back when the icon panel has focus. Leave shortcuts inside
    // a settings page to the module itself.
    if (watched == m_grid && isIconView() && m_sections->groupPage().isValid()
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
    m_groupSlide->finish();
    const auto group = m_sections->groupPage();
    const auto previous = isIconView() && (m_hasPage || group.isValid()) ? m_slide->capture() : QPixmap();
    modules->closeModules();
    modules->hide();
    m_page = QModelIndex();
    m_hasPage = false;
    m_layout = Icons;
    if (group.isValid()) {
        m_sections->setGroup({});
        for (int row = 0; row < m_grid->model()->rowCount(); ++row) {
            const auto idx = m_grid->model()->index(row, 0);
            if (idx.data(IconSections::GroupRole).toModelIndex() == group) {
                m_grid->setCurrentIndex(idx);
                break;
            }
        }
    }
    updateWidgets();
    giveFocus();
    Q_EMIT m_controller->viewChanged(false);
    m_slide->start(previous, false);
    return true;
}

void ClassicNavigation::choose(Layout layout)
{
    if (layout == m_layout) {
        return;
    }
    if (inGroup() && !m_page.isValid() && !overview()) {
        updateWidgets();
        return;
    }
    m_groupSlide->finish();
    m_slide->finish();
    if (layout == Icons && !overview()) {
        updateWidgets();
        return;
    }
    m_layout = layout;
    m_sections->setGroup({});
    m_search->clear();
    QMetaObject::invokeMethod(m_iconHeader->rootObject(), "clearSearch");
    if (!m_hasPage && !inOverview()) {
        m_controller->loadModule(m_home.isValid() ? QModelIndex(m_home) : m_categories->index(0, 0));
    }
    updateWidgets();
    giveFocus();
    auto config = layoutConfig();
    config.writeEntry("ActiveView", m_layouts->checkedAction()->data().toString());
    config.sync();
}

void ClassicNavigation::back()
{
    if (inGroup() && m_page.isValid()) {
        openGroup(m_sections->groupPage());
    } else {
        overview();
    }
}

void ClassicNavigation::openGroup(const QModelIndex &group)
{
    auto *modules = m_controller->moduleView();
    if (!modules->resolveChanges()) {
        return;
    }
    m_groupSlide->finish();
    const bool forward = inOverview();
    const auto previous = forward ? m_slide->capture() : QPixmap();
    if (!forward) {
        m_groupSlide->capture(m_iconHeader->rootObject()->property("slideDuration").toInt());
    }
    QMetaObject::invokeMethod(m_iconHeader->rootObject(), "clearSearch");
    m_sections->setGroup(group);
    modules->closeModules();
    m_page = QModelIndex();
    QList<KPluginMetaData> pages;
    for (int row = 0; row < m_sections->rowCount(); ++row) {
        const auto page = m_sections->index(row, 0).data(IconSections::MenuIndexRole).toModelIndex();
        if (auto *item = page.data(MenuModel::MenuItemRole).value<MenuItem *>()) {
            pages.append(item->metaData());
        }
    }
    auto openChild = [this](const QString &id) {
        for (int row = 0; inGroup() && row < m_grid->model()->rowCount(); ++row) {
            const auto idx = m_grid->model()->index(row, 0);
            const auto page = idx.data(IconSections::MenuIndexRole).toModelIndex();
            auto *item = page.data(MenuModel::MenuItemRole).value<MenuItem *>();
            if (item && item->metaData().pluginId() == id) {
                activate(idx);
                return;
            }
        }
    };
    m_hasPage = true;
    modules->showGroup(createGroupSettings(modules, m_sections->groupTitle(), pages, openChild));
    updateWidgets();
    if (forward) {
        m_grid->scrollToTop();
        m_slide->start(previous, true);
    } else {
        m_groupSlide->start(m_grid->isRightToLeft());
    }
}

void ClassicNavigation::activate(QModelIndex index)
{
    const auto clicked = index;
    if (index.model() == m_grid->model()) {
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
    const bool fromHome = inOverview();
    const auto previous = fromHome ? m_slide->capture() : QPixmap();
    if (fromHome) {
        const auto group = m_sections->parentGroup(index);
        QMetaObject::invokeMethod(m_iconHeader->rootObject(), "clearSearch");
        m_sections->setGroup(group);
    }
    if (inGroup() && clicked.model() == m_grid->model()) {
        // The grid already selected the clicked icon. Use the loaded page
        // as the origin, including when a previous change was cancelled.
        const auto old = activeIcon();
        if (clicked != old) {
            m_slide->finish();
            const auto before = m_page;
            m_groupSlide->capture(m_iconHeader->rootObject()->property("slideDuration").toInt());
            const bool fromRight = (clicked.row() > old.row()) != m_grid->isRightToLeft();
            loadPage(index);
            if (m_page != before) {
                m_groupSlide->start(fromRight);
            } else {
                m_groupSlide->finish();
            }
        }
    } else {
        loadPage(index);
    }
    if (fromHome && !inOverview()) {
        m_slide->start(previous, true);
    }
    selectPage(); // Restore the selection if the user cancelled a page change.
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

void ClassicNavigation::pageOpened(QModelIndex index)
{
    if (index.isValid() && m_categories->rowCount(index) > 0) {
        index = m_categories->index(0, 0, index);
    }
    m_page = index;
    m_hasPage = true;
    if (m_layout == Icons) {
        QMetaObject::invokeMethod(m_iconHeader->rootObject(), "clearSearch");
    }
    updateWidgets();
}

QModelIndex ClassicNavigation::activeIcon() const
{
    const auto page = m_filter->mapFromSource(m_page);
    for (int row = 0; page.isValid() && row < m_grid->model()->rowCount(); ++row) {
        const auto idx = m_grid->model()->index(row, 0);
        if (idx.data(IconSections::MenuIndexRole).toModelIndex() == page) {
            return idx;
        }
    }
    return {};
}

void ClassicNavigation::selectPage()
{
    if (!m_page.isValid()) {
        if (inGroup()) {
            m_grid->clearSelection();
        }
        return;
    }
    const auto page = m_filter->mapFromSource(m_page);
    if (inGroup()) {
        if (const auto idx = activeIcon(); idx.isValid()) {
            m_grid->setCurrentIndex(idx);
            m_grid->scrollTo(idx, QAbstractItemView::EnsureVisible);
        }
    } else if (m_layout == Tree && page.isValid()) {
        m_tree->expand(page.parent());
        m_tree->setCurrentIndex(page);
    }
}

void ClassicNavigation::filterIcons(const QString &text)
{
    auto *header = m_iconHeader->rootObject();
    m_sections->search(text.trimmed(), header->property("fadeDuration").toInt());
    updateWidgets();
    const auto best = bestIcon();
    header->setProperty("noMatches", !text.trimmed().isEmpty() && !m_sections->searchDeferred() && !best.isValid());
    if (inOverview() && best.isValid()) {
        m_grid->scrollTo(best, QAbstractItemView::EnsureVisible);
    }
}

QModelIndex ClassicNavigation::bestIcon() const
{
    if (m_sections->searchDeferred()) {
        return {};
    }
    const auto *model = m_grid->model();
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

void ClassicNavigation::firstIcon(bool open)
{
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
        m_grid->setCurrentIndex(index);
        m_grid->setFocus();
    }
}

void ClassicNavigation::sizeGrid()
{
    const int em = m_grid->fontMetrics().height();
    auto *host = m_iconHeader->parentWidget();
    const int spacing = m_grid->categorySpacing();
    const auto *drawer = m_grid->categoryDrawer();
    const int available = host->width() - 2 * spacing - drawer->leftMargin() - drawer->rightMargin()
        - m_grid->style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, m_grid);
    const int minimum = qMax(96, qRound(em * 5.5));
    const int cell = qBound(minimum, available / IconSections::MaxColumns, qMax(minimum, 8 * em));
    const int height = 46 + em * 3;
    m_sections->setGridMetrics(QSize(cell, height), qMax(cell, available));

    if (inGroup()) {
        const int columns = qMax(1, available / cell);
        const int rows = (m_sections->rowCount() + columns - 1) / columns;
        QStyleOption option;
        option.initFrom(m_grid);
        const int heading = drawer->categoryHeight(m_grid->model()->index(0, 0), option) + 2 * spacing;
        const int maxRows = qMax(1, (host->height() / 3 - heading) / height);
        m_grid->setFixedHeight(heading + height * qMin(rows, maxRows));
    } else {
        m_grid->setMinimumHeight(0);
        m_grid->setMaximumHeight(QWIDGETSIZE_MAX);
    }
}

void ClassicNavigation::layoutHeader()
{
    auto header = m_iconHeader->rootObject();
    auto host = m_iconHeader->parentWidget();
    const int height = qRound(m_controller->headerHeight());
    header->setProperty("groupTitle", inGroup() && m_page.isValid() ? m_sections->groupTitle() : QString());
    const int column = header->property("columnWidth").toInt();
    sizeGrid();
    const int width = inOverview() ? host->width() : column;
    const int inset = isIconView() && m_hasPage ? column : 0;
    m_slide->setContentsMargins(0, inOverview() ? height : 0, 0, 0);
    m_controller->moduleView()->setHeaderInset(inset);
    header->setProperty("overview", inOverview());
    header->setProperty("inset", inset);
    m_iconHeader->resize(width, height);
    m_slide->positionPages();
}

void ClassicNavigation::updateWidgets()
{
    m_layouts->actions().at(m_layout)->setChecked(true);
    m_toolbar->setVisible(m_layout == Tree);
    // A hidden QQuickWidget can still claim Ctrl+F through its SearchField.
    m_sidebar->rootObject()->setEnabled(m_layout == Sidebar);
    m_sidebar->setVisible(m_layout == Sidebar);
    m_iconHeader->setVisible(isIconView());
    m_slide->showBody(!inOverview() || m_sections->rowCount() == 0);
    // Keep the grid mounted while changing pages. ModuleView owns the
    // action buttons and updates them for the current page.
    auto *modules = m_controller->moduleView();
    if (inGroup() && m_grid->parentWidget() != modules) {
        modules->insertPageGrid(m_grid);
    } else if (!inGroup() && m_grid->parentWidget() == modules) {
        m_slide->addGrid(m_grid);
    }
    m_grid->setVisible((inOverview() || inGroup()) && m_sections->rowCount() > 0);
    m_empty->setVisible(inOverview() && m_sections->rowCount() == 0);
    m_tree->setVisible(m_layout == Tree);
    m_grid->setAccessibleName(m_sections->groupTitle().isEmpty() ? i18n("All Settings") : m_sections->groupTitle());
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
    m_iconHeader->rootObject()->setProperty("moduleStack", QVariant::fromValue(stack));
    layoutHeader();
    if (isIconView()) {
        m_iconHeader->raise();
    }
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
