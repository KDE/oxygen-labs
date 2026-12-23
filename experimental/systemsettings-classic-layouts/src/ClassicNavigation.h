// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QAbstractItemModel>
#include <QPersistentModelIndex>
#include <QPointer>
#include <QQuickPaintedItem>
#include <qqmlregistration.h>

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

// Use the Icon View category painter for the sidebar's section and group titles.
class OxygenCategoryTitle : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString text MEMBER m_text NOTIFY appearanceChanged)
    Q_PROPERTY(QString iconName MEMBER m_iconName NOTIFY appearanceChanged)
    Q_PROPERTY(bool selected MEMBER m_selected NOTIFY appearanceChanged)
    Q_PROPERTY(bool hovered MEMBER m_hovered NOTIFY appearanceChanged)
    Q_PROPERTY(bool pressed MEMBER m_pressed NOTIFY appearanceChanged)
public:
    explicit OxygenCategoryTitle(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;

Q_SIGNALS:
    void appearanceChanged();

private:
    QString m_text;
    QString m_iconName;
    bool m_selected = false;
    bool m_hovered = false;
    bool m_pressed = false;
};

// The three layouts share the same ModuleView, menu and unsaved changes handling.
class ClassicNavigation : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel *sidebarModel READ sidebarModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *sidebarPages READ sidebarPages NOTIFY sidebarSelectionChanged)
    Q_PROPERTY(int sidebarRow READ sidebarRow NOTIFY sidebarSelectionChanged)
    Q_PROPERTY(int sidebarPageRow READ sidebarPageRow NOTIFY sidebarSelectionChanged)
    Q_PROPERTY(QString sidebarTitle READ sidebarTitle NOTIFY sidebarSelectionChanged)
    Q_PROPERTY(QString sidebarIconName READ sidebarIconName NOTIFY sidebarSelectionChanged)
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
    Q_INVOKABLE QString moduleIconName(QObject *module) const;
    QAbstractItemModel *sidebarModel() const;
    QAbstractItemModel *sidebarPages() const;
    int sidebarRow() const;
    int sidebarPageRow() const;
    QString sidebarTitle() const;
    QString sidebarIconName() const;
    Q_INVOKABLE void registerModulePages(QAbstractItemModel *pages);
    Q_INVOKABLE void openSidebarItem(int row);
    Q_INVOKABLE void openGroupPage(int row);
    Q_INVOKABLE void filterIcons(const QString &text);
    Q_INVOKABLE void firstIcon(bool open);

Q_SIGNALS:
    void sidebarSelectionChanged();

private:
    enum Layout {
        Icons,
        Tree,
        Sidebar
    };
    bool eventFilter(QObject *watched, QEvent *event) override;
    void openGroup(const QModelIndex &group);
    void openSidebarSection(const QModelIndex &item);
    void showGroup(const QModelIndex &group, const QModelIndex &heading = {});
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
    QPersistentModelIndex m_subgroup;
    QPointer<QAbstractItemModel> m_modulePages;
    int m_modulePageRow = -1;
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
