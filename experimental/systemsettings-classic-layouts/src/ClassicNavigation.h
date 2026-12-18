// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QObject>
#include <QPersistentModelIndex>

class QAction;
class QActionGroup;
class QSortFilterProxyModel;
class KCategorizedView;
class MenuProxyModel;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QMenu;
class QToolBar;
class QQuickWidget;
class QTreeView;
class QVBoxLayout;
class SidebarMode;
class IconPageSlide;
class SettingsPageTransition;
class IconSections;
class GroupSidebar;

// The three layouts share the same ModuleView, menu and unsaved changes handling.
class ClassicNavigation : public QObject
{
    Q_OBJECT
public:
    ClassicNavigation(SidebarMode *controller,
                      QVBoxLayout *window,
                      QHBoxLayout *content,
                      QQuickWidget *sidebar,
                      MenuProxyModel *categories,
                      const QModelIndex &home);
    void addViewActions(QMenu *menu) const;
    void pageLoading(const QString &name);
    void pageOpened(QModelIndex index);
    void giveFocus();
    bool inOverview() const;
    bool isIconView() const { return m_layout == Icons; }
    Q_INVOKABLE bool overview();
    Q_INVOKABLE void openGroupPage(int row);
    Q_INVOKABLE void filterIcons(const QString &text);
    Q_INVOKABLE void firstIcon(bool open);

private:
    enum Layout {
        Icons,
        Tree,
        Sidebar
    };
    bool eventFilter(QObject *watched, QEvent *event) override;
    void openGroup(const QModelIndex &group);
    void showGroup(const QModelIndex &group);
    bool inGroup() const;
    void sizeGrid();
    void choose(Layout layout);
    void layoutHeader();
    void updateWidgets();
    void activate(QModelIndex index);
    void loadPage(QModelIndex index);
    QModelIndex activeIcon() const;
    void selectPage();
    QModelIndex bestIcon() const;

    SidebarMode *const m_controller;
    QQuickWidget *const m_sidebar;
    MenuProxyModel *const m_categories;
    QPersistentModelIndex m_home;
    QPersistentModelIndex m_page;
    Layout m_layout = Icons;
    bool m_hasPage = false;
    QToolBar *m_toolbar;
    QActionGroup *m_layouts;
    QQuickWidget *m_iconHeader;
    IconPageSlide *const m_slide;
    SettingsPageTransition *const m_pageTransition;
    QLineEdit *m_search;
    QSortFilterProxyModel *m_filter;
    IconSections *m_sections;
    KCategorizedView *m_grid;
    GroupSidebar *m_groupSidebar;
    QTreeView *m_tree;
    QLabel *m_empty;
};
