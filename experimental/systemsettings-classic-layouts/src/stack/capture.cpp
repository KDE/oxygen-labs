// SPDX-License-Identifier: GPL-2.0-or-later
#include "capture.h"
#include "privacy.h"
#include "widgetform.h"
#include <KAuthorized>
#include <KCModuleLoader>
#include <KColorSchemeManager>
#include <KConfigGroup>
#include <KDesktopFile>
#include <KLocalizedQmlContext>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QModelIndex>
#include <QQmlEngine>
#include <QQmlListReference>
#include <QQuickItem>
#include <QQuickWidget>
#include <QStandardPaths>
#include <QStyle>
#include <QStyleFactory>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <cstdlib>

using namespace Qt::StringLiterals;

void applyTheme(const Appearance &appearance)
{
    static const QString desktopStyle = qApp->style()->name();
    const QString style = appearance.style.isEmpty() ? desktopStyle : appearance.style;
    if (qApp->style()->name().compare(style, Qt::CaseInsensitive) != 0) {
        if (auto *replacement = QStyleFactory::create(style))
            QApplication::setStyle(replacement);
    }
    auto *manager = KColorSchemeManager::instance();
    manager->setAutosaveChanges(false);
    manager->activateScheme(manager->indexForSchemeId(appearance.scheme));
}

QList<Panel> inventory()
{
    // Discover even the variants hidden by the current desktop's platform filter.
    struct Category {
        QString name, parent;
    };
    QHash<QString, Category> groups;
    const auto dirs = QStandardPaths::locateAll(
        QStandardPaths::GenericDataLocation, u"systemsettings/categories"_s, QStandardPaths::LocateDirectory);
    for (const auto &path : dirs) {
        QDir dir(path);
        for (const auto &entry : dir.entryList({ u"*.desktop"_s }, QDir::Files)) {
            KDesktopFile file(dir.filePath(entry));
            const auto group = file.desktopGroup();
            const auto key = group.readEntry("X-KDE-System-Settings-Category", QString());
            if (!key.isEmpty() && !groups.contains(key))
                groups.insert(key, { file.readName(), group.readEntry("X-KDE-System-Settings-Parent-Category", QString()) });
        }
    }
    QMap<QString, Panel> modules;
    const QStringList sources { u"plasma/kcms"_s, u"plasma/kcms/systemsettings"_s, u"plasma/kcms/systemsettings_qwidgets"_s,
        u"plasma/kcms/kinfocenter"_s, u"plasma/kcms/desktop"_s };
    for (const auto &source : sources) {
        for (const auto &meta : KPluginMetaData::findPlugins(source)) {
            const auto id = meta.pluginId();
            if (modules.contains(id) || !KAuthorized::authorizeControlModule(id))
                continue;
            auto key = meta.value(u"X-KDE-System-Settings-Parent-Category"_s);
            if (id == u"kcm_krunnersettings")
                key = u"search"_s;
            if (id == u"kcm_kded")
                key = u"system-administration"_s;
            if (id == u"kcm_webshortcuts")
                key = u"search"_s;
            if (id == u"kcm_qtquicksettings")
                key = u"appearance"_s;
            QSet<QString> visited;
            while (groups.contains(key) && !groups[key].parent.isEmpty() && !visited.contains(key)) {
                visited.insert(key);
                key = groups[key].parent;
            }
            Panel p;
            p.meta = meta;
            p.id = id;
            p.icon = meta.iconName();
            p.title = meta.name().isEmpty() ? id : meta.name();
            if (id.endsWith(u"_x11"))
                p.title += u" (X11)"_s;
            p.category = groups.value(key).name;
            if (id == u"kcm_landingpage")
                p.category = u"Overview"_s;
            else if (source.endsWith(u"kinfocenter"))
                p.category = u"Info Center"_s;
            else if (p.category.isEmpty())
                p.category = u"Other"_s;
            modules.insert(id, std::move(p));
        }
    }
    return byLayout(std::move(modules));
}

// A page's implicit height can be a fixed design size. Prefer the actual
// scroll content at the current width, including any fixed header and footer.
static int pageHeight(QQuickItem *page, int hostHeight, bool form, bool collection)
{
    const qreal title = qMax(0., hostHeight - page->height());
    qreal preferred = page->implicitHeight();
    auto *view = page->property("flickable").value<QQuickItem *>();
    if (!view)
        view = page->property("view").value<QQuickItem *>();
    if (view && (form || collection)) {
        const auto controlHeight = [page](const char *name) {
            auto *part = page->property(name).value<QQuickItem *>();
            return part && part->isVisible() ? part->height() : 0.;
        };
        // At very small heights the list can collapse to zero between two
        // controls. Account for both even when their sum exceeds the page.
        const qreal fixed = qMax(page->height() - view->height(), controlHeight("header") + controlHeight("footer"));
        const qreal content = view->property("contentHeight").toDouble();
        if (content > 0) {
            const qreal margins = view->property("topMargin").toDouble() + view->property("bottomMargin").toDouble();
            const qreal needed = fixed + content + margins + 8;
            // Model-backed rows can extend far beyond the suggested size.
            // A form which stretches with its viewport has no such overflow.
            if (collection || !qFuzzyCompare(content + margins, view->height()))
                preferred = needed;
        }
    }
    return qMax(0, qCeil(title + preferred));
}

static QString pageType(QQuickItem *item, int depth, int hostHeight, int &naturalHeight)
{
    if (!item || depth > 16 || !item->isVisible() || item->width() < 1 || item->height() < 1)
        return { };
    for (auto *m = item->metaObject(); m; m = m->superClass()) {
        const auto cls = QByteArray(m->className()).split('_').first();
        const bool form = cls == "SimpleKCM";
        const bool grid = cls == "GridViewKCM";
        const bool list = cls == "ScrollViewKCM";
        if (form || grid || list || cls == "AbstractKCM") {
            naturalHeight = pageHeight(item, hostHeight, form, grid || list);
            return form ? u"Form"_s : grid ? u"Grid"_s : list ? u"List"_s : u"Custom"_s;
        }
    }
    for (auto *child : item->childItems()) {
        auto type = pageType(child, depth + 1, hostHeight, naturalHeight);
        if (!type.isEmpty())
            return type;
    }
    return { };
}

namespace
{
QQuickItem *pageTitle(QQuickItem *item)
{
    if (!item)
        return nullptr;
    if (QByteArrayView(item->metaObject()->className()).startsWith("DefaultPageTitleDelegate_"))
        return item;
    for (auto *child : item->childItems()) {
        if (auto *title = pageTitle(child))
            return title;
    }
    return nullptr;
}

void hideDefaultTitle(QQuickItem *root)
{
    auto *row = root ? root->property("pageStack").value<QObject *>() : nullptr;
    auto *page = row ? row->property("currentItem").value<QObject *>() : nullptr;
    auto *toolbar = row ? row->property("globalToolBar").value<QObject *>() : nullptr;
    if (!page || !toolbar)
        return;

    // The stack draws the optional page name outside the module. Preserve
    // custom title controls and keep the toolbar space when it has actions.
    auto *title = pageTitle(page->property("globalToolBarItem").value<QQuickItem *>());
    if (!title)
        return;

    title->setOpacity(0);
    toolbar->setProperty("separatorVisible", false);
    QQmlListReference actions(page, "actions");
    if (actions.isValid() && actions.count() == 0)
        toolbar->setProperty("preferredHeight", 0);
}
}

void PanelHost::collectBackgrounds(QQuickItem *root)
{
    auto *row = root ? root->property("pageStack").value<QQuickItem *>() : nullptr;
    auto *current = row ? row->property("currentItem").value<QQuickItem *>() : nullptr;
    if (!current)
        return;

    // The top-level QWidget already paints the window. An embedded
    // WindowBackground caches its offset when the view is created, so the
    // gradient would travel with each page and stop at its former bounds.
    // Always use the real window for these surfaces. Preserve distinct view
    // and header colors when the user asks for native Kirigami backgrounds.
    const auto windowColor = palette().color(QPalette::Window);
    const auto themeColor = root->property("color").value<QColor>();
    const auto remember = [this](QQuickItem *item) {
        if (item)
            surfaces.append({ item, item->opacity() });
    };
    const auto background = [](QQuickItem *item) {
        return item ? item->property("background").value<QQuickItem *>() : nullptr;
    };
    const auto pageSurface = [&](QQuickItem *item) {
        auto *surface = background(item);
        if (!surface)
            return;
        const auto color = surface->property("color").value<QColor>();
        if (color.isValid() && (color == windowColor || color == themeColor))
            surface->setOpacity(0);
        else
            remember(surface);
    };
    pageSurface(root);
    pageSurface(row);
    pageSurface(current);
    const auto headers = [&](auto &&visit, QQuickItem *item) -> void {
        const QByteArrayView name(item->metaObject()->className());
        if (name.startsWith("ToolBarPageHeader_") || name.startsWith("PageRowGlobalToolBarUI_")) {
            // Kirigami puts a window-edge separator directly in each
            // application header, independently of its toolbar separator.
            for (auto *child : item->childItems()) {
                if (QByteArrayView(child->metaObject()->className()).startsWith("Separator_"))
                    child->setVisible(false);
            }
            pageSurface(item);
        } else if (name.startsWith("InlineViewHeader_") || name.startsWith("NavigationTabBar_") || name.startsWith("ToolBar_")) {
            pageSurface(item);
        }
        for (auto *child : item->childItems())
            visit(visit, child);
    };
    headers(headers, row);

    // AbstractKCM puts a separate view-colored rectangle underneath an
    // unframed list. Its siblings include the actual list and its delegates.
    const auto framed = current->property("framedView");
    auto *body = current->property("contentItem").value<QQuickItem *>();
    if (body && framed.isValid() && !framed.toBool()) {
        for (auto *item : body->childItems()) {
            if (QByteArrayView(item->metaObject()->className()) == "QQuickRectangle" && item->childItems().isEmpty()
                && item->size() == body->size()) {
                remember(item);
                break;
            }
        }
    }
}

void PanelHost::setInteractive(bool enabled)
{
    if (enabled == !testAttribute(Qt::WA_TransparentForMouseEvents))
        return;
    setAttribute(Qt::WA_TransparentForMouseEvents, !enabled);
    if (enabled) {
        for (const auto &[widget, policy] : std::as_const(focusPolicies)) {
            if (widget)
                widget->setFocusPolicy(policy);
        }
        focusPolicies.clear();
    } else {
        for (auto *widget : findChildren<QWidget *>()) {
            if (widget->focusPolicy() == Qt::NoFocus)
                continue;
            focusPolicies.append({widget, widget->focusPolicy()});
            widget->setFocusPolicy(Qt::NoFocus);
        }
    }
}

void PanelHost::setBackgrounds(bool enabled)
{
    backgrounds = enabled;
    for (const auto &[item, original] : surfaces) {
        if (item)
            item->setOpacity(enabled ? original : 0);
    }
}

PanelHost::PanelHost(const KPluginMetaData &meta, bool paintBackgrounds, QSize initialSize, QWidget *parent)
    : QWidget(parent)
    , backgrounds(paintBackgrounds)
{
    resize(initialSize);
    // QWidget and Quick modules share the top-level window surface.
    setBackgroundRole(QPalette::Window);
    setAutoFillBackground(false);
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->setSizeConstraint(QLayout::SetNoConstraint);
    engine = std::make_shared<QQmlEngine>();
    KLocalization::setupLocalizedContext(engine.get());
    auto *module = KCModuleLoader::loadModule(meta, this, { }, engine);
    if (!module || !module->widget())
        return;
    page = module->widget();
    quick = module->inherits("KCModuleQml");
    layout->addWidget(page, 1);
    page->setAutoFillBackground(false);
    // load() can run a nested event loop. Oxygen may grab the window for
    // a transition while this host is still hidden. Let Quick lay out at
    // the real width first. Power Management can loop at Qt's 100x30 default.
    if (quick) {
        layout->setGeometry(rect());
        if (auto *inner = page->layout())
            inner->setGeometry(page->rect());
    }
    module->load();
    if (!quick)
        attachWidgetForm(page, engine.get(), meta.pluginId());
    if (quick) {
        for (auto *view : page->findChildren<QQuickWidget *>()) {
            // Composite the scene over the styled window. Without this Qt
            // clears a hole in the widget backing store under each view.
            view->setAttribute(Qt::WA_AlwaysStackOnTop);
            view->setClearColor(Qt::transparent);
        }
        QTimer::singleShot(0, this, [this] {
            for (auto *view : page->findChildren<QQuickWidget *>()) {
                hideDefaultTitle(view->rootObject());
                collectBackgrounds(view->rootObject());
            }
            setBackgrounds(backgrounds);
        });
    }
}

PanelHost::~PanelHost()
{
    // Destroy the module's Qt Quick view while its engine is alive.
    delete page;
}

QString PanelHost::measure(int &naturalHeight) const
{
    naturalHeight = 0;
    if (!page)
        return u"Unavailable"_s;
    if (!quick) {
        // QTabWidget normally reserves the size of the largest hidden tab.
        // Measure the visible form at its actual width instead.
        auto *book = page->findChild<QTabWidget *>();
        auto *tab = book ? book->currentWidget() : nullptr;
        if (tab && tab->property("oxygenFormTab").toBool()) {
            const int body = tab->hasHeightForWidth() ? tab->heightForWidth(tab->width()) : tab->sizeHint().height();
            naturalHeight = tab->mapTo(this, QPoint()).y() + qMax(body, tab->minimumSizeHint().height());
            return u"Qt Widgets"_s;
        }
        // The host can cache the height from before a form switched
        // between stacked and inline labels. Query the panel directly.
        const QWidget *content = page->property("oxygenFormPanel").toBool() ? page : this;
        const int hint = content->hasHeightForWidth() ? content->heightForWidth(width()) : content->sizeHint().height();
        naturalHeight = qMax(content->minimumSizeHint().height(), hint);
        return u"Qt Widgets"_s;
    }
    for (auto *qw : page->findChildren<QQuickWidget *>()) {
        // Kirigami can keep the previous page visible just outside the
        // viewport when navigating to a subpage. Measure the active one.
        auto *root = qw->rootObject();
        auto *stack = root ? root->property("pageStack").value<QObject *>() : nullptr;
        auto *current = stack ? stack->property("currentItem").value<QQuickItem *>() : nullptr;
        auto type = pageType(current, 0, height(), naturalHeight);
        if (type.isEmpty())
            type = pageType(root, 0, height(), naturalHeight);
        if (!type.isEmpty())
            return type;
    }
    naturalHeight = qMax(0, sizeHint().height());
    return u"Qt Quick"_s;
}

int renderPanel(const KPluginMetaData &meta, const QString &path, int width, HeightLimits limits, bool backgrounds)
{
    PanelHost host(meta, backgrounds, {width, limits.minimum});
    if (!host.valid())
        return 3;
    host.setAttribute(Qt::WA_DontShowOnScreen);
    host.show();
    int settle = 550;
    const auto id = meta.pluginId();
    if (meta.fileName().contains(u"/kinfocenter/") || id == u"kcm_kscreen" || id == u"kcm_landingpage")
        settle = 1400;
    if (id == u"kcm_firmware_security")
        settle = 3500;
    QTimer::singleShot(settle, &host, [&] {
        int naturalHeight = 0;
        const QString kind = host.measure(naturalHeight);
        host.resize(width, limits.apply(naturalHeight));
        QTimer::singleShot(150, &host, [&, kind] {
            const bool redact = maskPage(id);
            // Export each page as a transparent layer. The parent paints
            // one styled window across the final stack, including masks.
            QImage image;
            if (redact) {
                image = maskedPanel(host.size(), &host);
            } else {
                host.setAttribute(Qt::WA_StyledBackground, false);
                image = QImage(host.size() * host.devicePixelRatioF(), QImage::Format_ARGB32_Premultiplied);
                image.setDevicePixelRatio(host.devicePixelRatioF());
                image.fill(Qt::transparent);
                host.render(&image, {}, {}, QWidget::DrawChildren);
            }
            if (image.isNull())
                std::_Exit(4);
            if (redact)
                image.setText(u"Masked"_s, u"1"_s);
            image.setDevicePixelRatio(1);
            if (image.width() != width)
                image = image.scaledToWidth(width, Qt::SmoothTransformation);
            image.setText(u"Layout"_s, kind);
            bool ok = image.save(path, "PNG");
            // Exit after saving, without running arbitrary plugin shutdown code.
            std::_Exit(ok ? 0 : 4);
        });
    });
    return qApp->exec();
}
