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
class QTreeView;
class QVBoxLayout;
class SidebarMode;

// The three layouts share the same ModuleView, menu and unsaved changes handling.
class ClassicNavigation : public QObject
{
public:
    ClassicNavigation(SidebarMode *controller,
                      QVBoxLayout *window,
                      QHBoxLayout *content,
                      QWidget *sidebar,
                      MenuProxyModel *categories,
                      const QModelIndex &home);
    void addViewActions(QMenu *menu) const;
    void pageOpened(QModelIndex index);
    void giveFocus();
    bool inOverview() const;

private:
    enum Layout {
        Icons,
        Tree,
        Sidebar
    };
    void choose(Layout layout);
    bool overview();
    void updateWidgets();
    void activate(QModelIndex index);
    void selectPage();

    SidebarMode *const m_controller;
    QWidget *const m_sidebar;
    MenuProxyModel *const m_categories;
    QPersistentModelIndex m_home;
    QPersistentModelIndex m_page;
    Layout m_layout = Icons;
    bool m_hasPage = false;
    QToolBar *m_toolbar;
    QActionGroup *m_layouts;
    QAction *m_back;
    QAction *m_searchAction;
    QLineEdit *m_search;
    QSortFilterProxyModel *m_filter;
    KCategorizedView *m_grid;
    QTreeView *m_tree;
    QLabel *m_empty;
};
