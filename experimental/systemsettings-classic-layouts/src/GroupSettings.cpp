// SPDX-License-Identifier: GPL-2.0-or-later
#include "GroupSettings.h"

#include "MenuItem.h"
#include "MenuModel.h"
#include "ModuleView.h"

#include <KQuickManagedConfigModule>
#include <KQuickConfigModuleLoader>
#ifdef HAVE_SONNET
#include <Sonnet/Settings>
#endif
#ifdef HAVE_NETWORKMANAGER
#include <NetworkManagerQt/Manager>
#endif

#include <KAuthorized>
#include <KCoreConfigSkeleton>
#include <KLocalizedString>
#include <KPluginFactory>

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDir>
#include <QScreen>
#include <QSpinBox>
#include <QStorageInfo>
#include <QTimeZone>
#include <QTreeView>
#include <QJsonObject>
#include <QMetaProperty>
#include <QPointer>
#include <QQmlEngine>
#include <QQuickWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>

using namespace Qt::StringLiterals;

namespace
{
// A pending value belongs to the overview, not to the underlying KCM.
// Only user edits in QML write the value. Loading and resetting never
// trigger a service action.
class PendingSetting final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariant value MEMBER value WRITE setValue NOTIFY valueChanged)
    Q_PROPERTY(bool available MEMBER available NOTIFY availableChanged)
public:
    explicit PendingSetting(QObject *parent)
        : QObject(parent)
    {
    }

    QPointer<KAbstractConfigModule> backend;
    QPointer<QObject> target;
    std::function<QVariant()> read;
    std::function<bool(const QVariant &)> write;
    QVariant initial;
    QVariant value;
    bool available = true;

    bool dirty() const { return target && available && value != initial; }

    void setValue(QVariant next)
    {
        // QML represents a time as a JavaScript Date.
        if (initial.typeId() == QMetaType::QTime && next.typeId() == QMetaType::QDateTime) {
            next = next.toDateTime().time();
        }
        if (next != value) {
            value = next;
            Q_EMIT valueChanged();
        }
    }

    void reset(const QVariant &current)
    {
        initial = value = current;
        Q_EMIT valueChanged();
    }

    void sync(bool current)
    {
        if (dirty()) {
            initial = current;
            Q_EMIT valueChanged();
        } else {
            reset(current);
        }
    }

    void setAvailable(bool enabled)
    {
        if (available != enabled) {
            available = enabled;
            Q_EMIT availableChanged();
        }
    }

Q_SIGNALS:
    void valueChanged();
    void availableChanged();
};

// Keep edits local until Apply. The original plugins own validation,
// persistence and service notifications, just as on their full pages.
class GroupSettings final : public KCModule
{
    Q_OBJECT
public:
    GroupSettings(QWidget *parent, const QString &name, ModuleView *view, OpenGroupPage openPage, const QString &iconName)
        : KCModule(parent, KPluginMetaData(QJsonObject{{"KPlugin"_L1, QJsonObject{{"Name"_L1, name}, {"Id"_L1, "classic_group"_L1}, {"Icon"_L1, iconName}}}}, u"classic_group"_s))
        , m_view(view)
        , m_openPage(std::move(openPage))
    {
    }

    void complete()
    {
        if (m_rows.isEmpty()) {
            for (const auto &page : std::as_const(m_pages)) {
                action(page, QString(), page.name());
            }
        }
        setButtons(m_fields.isEmpty() ? NoAdditionalButton : Apply);
        load();

        auto *layout = new QVBoxLayout(widget());
        layout->setContentsMargins(0, 0, 0, 0);
        widget()->setAutoFillBackground(false);
        auto *form = new QQuickWidget(m_view->qmlEngine().get(), widget());
        form->setResizeMode(QQuickWidget::SizeRootObjectToView);
        form->setAttribute(Qt::WA_AlwaysStackOnTop);
        form->setClearColor(Qt::transparent);
        form->setInitialProperties({{u"rows"_s, m_rows}, {u"groupIcon"_s, metaData().iconName()}});
        form->setSource(QUrl(u"qrc:/oxygen/group/GroupOverview.qml"_s));
        if (!form->rootObject()) {
            qWarning() << form->errors();
        }
        layout->addWidget(form);
        widget()->setFocusProxy(form);
    }

    void load() override
    {
        for (auto *field : std::as_const(m_fields)) {
            if (field->target) {
                field->reset(field->read());
            }
        }
        setNeedsSave(false);
    }

    void save() override
    {
        QSet<KAbstractConfigModule *> changed;
#ifdef HAVE_SONNET
        bool spellingChanged = false;
#endif
        for (auto *field : std::as_const(m_fields)) {
            if (field->dirty() && field->write(field->value)) {
                if (field->backend) {
                    changed.insert(field->backend);
                }
#ifdef HAVE_SONNET
                if (field->target == m_spelling) {
                    spellingChanged = true;
                }
#endif
            }
        }
#ifdef HAVE_SONNET
        if (spellingChanged) {
            m_spelling->save();
        }
#endif
        for (auto *module : changed) {
            module->save();
        }
        load();
    }

    void add(const QModelIndex &page, GroupScope scope)
    {
        auto *item = page.data(MenuModel::MenuItemRole).value<MenuItem *>();
        if (!item) {
            return;
        }
        const auto data = item->metaData();
        const auto id = data.pluginId();
        if (data.isHidden() || !KAuthorized::authorizeControlModule(id)) {
            return;
        }
        m_pages.append(data);
        const bool summary = scope == GroupScope::Section;
        if (summary) {
            // Reuse a few common fields from each group. Other modules are
            // only opened when the user follows a shortcut to the full page.
            static const QStringList sharedRows{
                u"kcm_networkmanagement"_s, u"kcm_mouse"_s, u"kcm_keyboard"_s, u"kcm_kscreen"_s, u"kcm_nightlight"_s,
                u"kcm_pulseaudio"_s, u"kcm_kdf"_s, u"kcm_screenlocker"_s, u"kcm_smserver"_s, u"kcm_powerdevilprofilesconfig"_s,
            };
            if (!sharedRows.contains(id)) {
                sectionRow(data, page);
                return;
            }
        }
        if (id == u"kcm_mouse" || id == u"kcm_touchpad") {
            const bool mouse = id == u"kcm_mouse";
            auto *backend = settings(data, mouse ? "inputBackend" : "backend");
            const auto devices = backend ? backend->property("inputDevices").toList() : QVariantList();
            auto *device = devices.value(0).value<QObject *>();
            if (!device || !device->property("enabled").toBool()) {
                return;
            }
            if (device->property("supportsPointerAcceleration").toBool()) {
                speed(device, mouse ? i18n("Mouse speed:") : i18n("Touchpad speed:"));
            }
            if (summary) {
                return;
            }
            if (!mouse && device->property("tapFingerCount").toInt() > 0) {
                check(device, "tapToClick", i18n("Tapping:"), i18n("Tap to click"));
            }
            if (device->property("supportsNaturalScroll").toBool()) {
                check(device, "naturalScroll", mouse ? i18n("Mouse wheel:") : i18n("Touchpad scrolling:"), i18n("Invert scroll direction"));
            }
        } else if (id == u"kcm_kwinoptions_x11") {
            if (auto *page = widgetPage(data)) {
                auto copyChoices = [this, page](const QString &name, const QString &label) {
                    if (auto *source = page->findChild<QComboBox *>(name)) {
                        QStringList items;
                        for (int i = 0; i < source->count(); ++i) {
                            items.append(source->itemText(i));
                        }
                        if (auto *box = choices(source, "currentIndex", label, items)) {
                            box->setAvailable(source->isEnabled());
                        }
                    }
                };
                copyChoices(u"kcfg_Placement"_s, i18n("New windows:"));
                copyChoices(u"kcfg_TitlebarDoubleClickCommand"_s, i18n("Double-click titlebar:"));
            }
        } else if (id == u"kcm_kwinoptions") {
            auto *options = settings(data, "kwinSettings");
            choices(options, "focusPolicy", i18n("Window activation:"),
                    {i18n("Click to focus"), i18n("Focus follows mouse"), i18n("Focus under mouse"), i18n("Focus strictly under mouse")});
            choices(options, "placement", i18n("New windows:"),
                    {i18n("Minimal overlapping"), i18n("Maximized"), i18n("Random"), i18n("Centered"), i18n("In top-left corner"), i18n("Under mouse")});
            choices(options, "titlebarDoubleClickCommand", i18n("Double-click titlebar:"),
                    {i18n("Maximize"), i18n("Maximize vertically"), i18n("Maximize horizontally"), i18n("Minimize"), i18n("Lower"), i18n("Close"), i18n("On all desktops"), i18n("Do nothing")});
        } else if (id == u"kcm_kwintabbox" || id == u"kcm_kwintabbox_x11") {
            action(data, i18n("Alt+Tab:"), i18n("Change how windows switch…"));
        } else if (id == u"kcm_kwin_virtualdesktops" || id == u"kcm_kwin_virtualdesktops_x11") {
            auto *desktops = settings(data, "virtualDesktopsSettings");
            check(desktops, "rollOverDesktops", i18n("Virtual desktops:"), i18n("Navigation wraps around"));
            check(desktops, "desktopChangeOsdEnabled", QString(), i18n("Show on-screen display when switching"));
        } else if (id == u"kcm_baloofile") {
            auto *index = settings(data, "balooSettings");
            if (index && index->property("indexingEnabled").toBool()) {
                check(index, "onlyBasicIndexing", i18n("File search:"), i18n("Index file names only"));
                check(index, "indexHiddenFolders", QString(), i18n("Include hidden files and folders"));
            }
        } else if (id == u"kcm_fonts") {
            auto *fonts = settings(data, "fontsSettings");
            fontButton(fonts, "font", i18n("General text:"));
            fontButton(fonts, "fixed", i18n("Fixed width:"));
            fontButton(fonts, "menuFont", i18n("Menus:"));
        } else if (id == u"kcm_fontinst") {
            action(data, i18n("Installed fonts:"), i18n("Add or remove fonts…"));
        } else if (id == u"kcm_colors") {
            auto *colors = settings(data, "colorsSettings");
            if (colors) {
                modelChoices(colors, "colorScheme", i18n("Color scheme:"), m_backend->property("model"), "schemeName");
                check(m_backend, "accentColorFromWallpaper", i18n("Accent color:"), i18n("Use a color from the wallpaper"));
            }
        } else if (id == u"kcm_wallpaper") {
            action(data, i18n("Wallpaper:"), i18n("Choose a background…"));
        } else if (id == u"kcm_pulseaudio") {
            action(data, i18n("Sound:"), i18n("Adjust volume and devices…"));
        } else if (id == u"kcm_notifications") {
            action(data, i18n("Notifications:"), i18n("Configure notifications…"));
        } else if (id == u"kcm_powerdevilprofilesconfig") {
            action(data, i18n("Power:"), i18n("Adjust power and sleep settings…"));
        } else if (id == u"kcm_workspace") {
            action(data, i18n("Workspace:"), i18n("Change general behavior…"));
        } else if (id == u"kcm_lookandfeel") {
            action(data, i18n("Appearance:"), i18n("Choose a global theme…"));
        } else if (id == u"kcm_icons") {
            action(data, i18n("Icons:"), i18n("Choose an icon set…"));
        } else if (id == u"kcm_componentchooser") {
            auto *browser = settings(data, "browsers");
            if (browser) {
                auto application = [this](QObject *chooser, const QString &label) {
                    if (chooser) {
                        modelChoices(chooser, "index", label, chooser->property("applications"));
                    }
                };
                application(browser, i18n("Web browser:"));
                application(m_backend->property("emailClients").value<QObject *>(), i18n("Email:"));
                application(m_backend->property("fileManagers").value<QObject *>(), i18n("Files:"));
                application(m_backend->property("pdfViewers").value<QObject *>(), i18n("PDF documents:"));
            }
        } else if (id == u"kcm_regionandlang") {
            const QLocale locale;
            addRow(u"info"_s, i18n("Date format:"), locale.toString(QDate::currentDate(), QLocale::LongFormat));
            addRow(u"info"_s, i18n("Number format:"), locale.toString(12345.67, 'f', 2));
            action(data, i18n("Language:"), i18n("Change language and formats…"));
#ifdef HAVE_SONNET
        } else if (id == u"kcm_spellchecking") {
            m_backend = nullptr;
            m_spelling = new Sonnet::Settings(this);
            check(m_spelling, "checkerEnabledByDefault", i18n("Spelling:"), i18n("Check spelling as you type"));
            check(m_spelling, "autodetectLanguage", QString(), i18n("Detect language automatically"));
#endif
        } else if (id == u"kcm_clock") {
            addRow(u"info"_s, i18n("Time zone:"), QString::fromUtf8(QTimeZone::systemTimeZoneId()));
            action(data, i18n("Clock:"), i18n("Set time and time zone…"));
        } else if (id == u"kcm_nighttime") {
            auto *cycle = settings(data, "settings");
            auto *source = choices(cycle, "source", i18n("Day and night:"), {i18n("Follow sunrise and sunset"), i18n("Use fixed times")});
            if (source) {
                for (auto key : {"sunriseStart", "sunsetStart"}) {
                    if (auto *time = bind(cycle, key)) {
                        addRow(u"time"_s, QByteArrayView(key) == "sunriseStart" ? i18n("Day starts:") : i18n("Night starts:"), {}, time,
                               {{u"source"_s, QVariant::fromValue(source)}});
                    }
                }
            }
        } else if (id == u"kcm_kscreen") {
            if (!summary) {
                const auto size = QGuiApplication::primaryScreen()->size();
                addRow(u"info"_s, i18n("Desktop size:"), i18n("%1 × %2", size.width(), size.height()));
            }
            action(data, i18n("Displays:"), i18n("Adjust resolution and scale…"));
        } else if (id == u"kcm_nightlight") {
            auto *night = settings(data, "nightLightSettings");
            if (night) {
                check(night, "active", i18n("Night Light:"), i18n("Use warmer colors at night"));
                if (summary) {
                    return;
                }
                if (auto *temp = bind(night, "nightTemperature")) {
                    addRow(u"number"_s, i18n("Night temperature:"), {}, temp,
                           {{u"minimum"_s, m_backend->property("minNightTemp")}, {u"maximum"_s, m_backend->property("maxNightTemp")},
                            {u"step"_s, 100}, {u"suffix"_s, i18nc("kelvin", " K")}});
                }
            }
        } else if (id == u"kcm_screenlocker") {
            auto *lock = settings(data, "settings");
            check(lock, "lockOnResume", i18n("Screen lock:"), i18n("Lock after waking from sleep"));
            if (lock && lock->property("autolock").toBool() && lock->property("timeout").toDouble() > 0) {
                QStringList labels;
                QVariantList values;
                for (int minutes : {1, 2, 5, 10, 15, 30}) {
                    labels << i18np("1 minute", "%1 minutes", minutes);
                    values << double(minutes);
                }
                const auto current = lock->property("timeout");
                if (!values.contains(current)) {
                    labels << i18n("%1 minutes", QLocale().toString(current.toDouble()));
                    values << current;
                }
                choices(lock, "timeout", i18n("Lock after inactivity:"), labels, values);
            } else {
                action(data, i18n("When idle:"), i18n("Set the locking delay…"));
            }
        } else if (id == u"kcm_kwallet5") {
            action(data, i18n("Passwords:"), i18n("Manage wallet settings…"));
        } else if (id == u"kcm_flatpak") {
            action(data, i18n("Applications:"), i18n("Review app permissions…"));
        } else if (id == u"kcm_recentFiles") {
            if (auto *page = widgetPage(data)) {
                if (auto *history = page->findChild<QSpinBox *>(u"kcfg_keepHistoryFor"_s)) {
                    if (auto *months = bind(history, "value")) {
                        months->setAvailable(history->isEnabled());
                        addRow(u"number"_s, i18n("History in months:"), {}, months,
                               {{u"minimum"_s, history->minimum()}, {u"maximum"_s, history->maximum()}, {u"special"_s, i18n("Forever")}});
                    }
                }
            }
            action(data, i18n("Recent files:"), i18n("Manage or clear history…"));
        } else if (id == u"kcm_feedback") {
            action(data, i18n("User feedback:"), i18n("Choose what to share…"));
        } else if (id == u"kcm_device_automounter") {
            if (auto *page = widgetPage(data)) {
                auto *tree = page->findChild<QTreeView *>(u"deviceView"_s);
                if (tree && tree->model()) {
                    auto *unknown = page->findChild<QCheckBox *>(u"kcfg_AutomountUnknownDevices"_s);
                    const bool all = unknown && unknown->isChecked();
                    mountOption(tree->model(), 2, all ? i18n("All drives:") : i18n("Known drives:"), i18n("Mount when connected"));
                    mountOption(tree->model(), 1, QString(), i18n("Mount at login"));
                }
            }
        } else if (id == u"kcm_kdf") {
            const QStorageInfo home(QDir::homePath());
            if (home.isReady()) {
                addRow(u"info"_s, i18n("Free space:"), QLocale().formattedDataSize(home.bytesAvailable()));
            }
            action(data, i18n("Storage:"), i18n("Check disk usage…"));
        } else if (id == u"kcm_networkmanagement") {
#ifdef HAVE_NETWORKMANAGER
            if (NetworkManager::status() != NetworkManager::Unknown) {
                networkOption(false, i18n("Networking:"), i18n("Enable wired and wireless networking"));
                networkOption(true, i18n("Wi-Fi:"), i18n("Enable Wi-Fi"));
            }
#endif
            action(data, i18n("Connections:"), i18n("Manage saved networks…"));
        } else if (id == u"kcm_proxy") {
            action(data, i18n("Internet:"), i18n("Configure a proxy…"));
        } else if (id == u"kcm_keyboard") {
            action(data, i18n("Keyboard:"), i18n("Change keyboard layout…"));
        } else if (id == u"kcm_plasmasearch") {
            action(data, i18n("Plasma Search:"), i18n("Choose search providers…"));
        } else if (id == u"kcm_autostart") {
            action(data, i18n("Startup apps:"), i18n("Choose what starts at login…"));
        } else if (id == u"kcm_smserver") {
            auto *session = settings(data, "settings");
            check(session, "confirmLogout", i18n("Confirmation:"), i18n("Ask before logout, restart or shutdown"));
            choices(session, "loginMode", i18n("On login:"), {i18n("Restore last session"), i18n("Restore manually saved session"), i18n("Start with an empty session")});
        }
    }

private:
    ModuleView *const m_view;
    const OpenGroupPage m_openPage;
    QList<KPluginMetaData> m_pages;
#ifdef HAVE_SONNET
    Sonnet::Settings *m_spelling = nullptr;
#endif
    QList<PendingSetting *> m_fields;
    QVariantList m_rows;
    KAbstractConfigModule *m_backend = nullptr;

    void sectionRow(const KPluginMetaData &data, const QModelIndex &page)
    {
        const auto id = data.pluginId();
        if (id == u"kcm_bluetooth") {
            auto *toggle = page.data(MenuModel::AuxiliaryActionRole).value<QAction *>();
            if (toggle && toggle->isCheckable() && toggle->isVisible()) {
                // Use the KCM's own action, but defer the change until Apply.
                auto *field = pending(nullptr, toggle, [toggle] { return toggle->isChecked(); }, [toggle](const QVariant &value) {
                    if (toggle->isEnabled() && toggle->isVisible() && toggle->isChecked() != value.toBool()) {
                        toggle->trigger();
                    }
                    return true;
                });
                field->setAvailable(toggle->isEnabled());
                connect(toggle, &QAction::enabledChanged, field, &PendingSetting::setAvailable);
                connect(toggle, &QAction::toggled, field, &PendingSetting::sync);
                addRow(u"check"_s, i18n("Bluetooth:"), i18n("Enable Bluetooth"), field);
                action(data, {}, i18n("Pair or manage devices…"));
            } else {
                action(data, i18n("Bluetooth:"), i18n("Pair or manage devices…"));
            }
        } else if (id == u"kcm_users") {
            action(data, i18n("Accounts:"), i18n("Manage users…"));
        } else if (id == u"kcm_updates") {
            auto *updates = settings(data, "updatesSettings");
            if (updates && updates->property("useUnattendedUpdates").isValid()) {
                check(updates, "useUnattendedUpdates", i18n("Software:"), i18n("Install updates automatically"));
            } else {
                action(data, i18n("Software:"), i18n("Configure updates…"));
            }
        } else if (id == u"kcm_kup") {
            action(data, i18n("Backups:"), i18n("Manage backup plans…"));
        } else if (id == u"kcm_about-distro") {
            action(data, i18n("System information:"), i18n("About this System"));
        }
    }

    void addRow(const QString &kind, const QString &label, const QString &text, PendingSetting *field = nullptr, QVariantMap row = {})
    {
        row.insert(u"kind"_s, kind);
        row.insert(u"label"_s, label);
        row.insert(u"text"_s, text);
        row.insert(u"field"_s, QVariant::fromValue(field));
        m_rows.append(row);
    }

    void action(const KPluginMetaData &data, const QString &label, const QString &text)
    {
        // A queued action lets the QML click finish before navigation deletes the page.
        auto *action = new QAction(text, this);
        connect(action, &QAction::triggered, this, [this, id = data.pluginId()] { m_openPage(id); }, Qt::QueuedConnection);
        addRow(u"action"_s, label, text, nullptr, {{u"action"_s, QVariant::fromValue(action)}});
    }

    // Some legacy KCMs expose their settings only through native widgets.
    // These are hidden plugin backends, never part of the overview layout.
    QWidget *widgetPage(const KPluginMetaData &data)
    {
        auto *host = new QWidget(widget());
        host->hide();
        auto *module = KPluginFactory::instantiatePlugin<KCModule>(data, host).plugin;
        if (!module || !module->authActionName().isEmpty()) {
            return nullptr;
        }
        m_backend = module;
        module->load();
        return module->widget();
    }

    void mountOption(QAbstractItemModel *model, int column, const QString &label, const QString &text)
    {
        // Device Auto-Mount exposes the global flags in its first tree row.
        const QPersistentModelIndex index(model->index(0, column));
        if (!index.data(Qt::CheckStateRole).isValid() || !(index.flags() & Qt::ItemIsUserCheckable)) {
            return;
        }
        auto *field = pending(m_backend, model, [index] { return index.data(Qt::CheckStateRole).toInt() == Qt::Checked; },
                              [index, model](const QVariant &value) {
                                  return index.isValid() && model->setData(index, value.toBool() ? Qt::Checked : Qt::Unchecked, Qt::CheckStateRole);
                              });
        field->setAvailable(index.flags() & Qt::ItemIsEnabled);
        addRow(u"check"_s, label, text, field);
    }

#ifdef HAVE_NETWORKMANAGER
    void networkOption(bool wireless, const QString &label, const QString &text)
    {
        auto *manager = NetworkManager::notifier();
        const auto read = wireless ? NetworkManager::isWirelessEnabled : NetworkManager::isNetworkingEnabled;
        const auto write = wireless ? NetworkManager::setWirelessEnabled : NetworkManager::setNetworkingEnabled;
        auto *field = pending(nullptr, manager, read, [write](const QVariant &value) {
            write(value.toBool());
            return true;
        });
        if (wireless) {
            field->setAvailable(NetworkManager::isWirelessHardwareEnabled());
            connect(manager, &NetworkManager::Notifier::wirelessHardwareEnabledChanged, field, &PendingSetting::setAvailable);
        }
        connect(manager, wireless ? &NetworkManager::Notifier::wirelessEnabledChanged : &NetworkManager::Notifier::networkingEnabledChanged,
                field, &PendingSetting::sync);
        addRow(u"check"_s, label, text, field);
    }
#endif

    void modelChoices(QObject *target, const char *key, const QString &label, const QVariant &source, const QByteArray &idRole = {})
    {
        auto *model = source.value<QAbstractItemModel *>();
        if (!model || !model->rowCount()) {
            return;
        }
        const int role = model->roleNames().key(idRole, -1);
        const int iconRole = model->roleNames().key("icon", -1);
        if (!idRole.isEmpty() && role < 0) {
            return;
        }
        QStringList labels, icons;
        QVariantList values;
        // The last application entry opens a chooser in the full KCM.
        const int count = model->rowCount() - (idRole.isEmpty() ? 1 : 0);
        for (int row = 0; row < count; ++row) {
            const auto index = model->index(row, 0);
            labels << index.data().toString();
            icons << (iconRole < 0 ? QString() : index.data(iconRole).toString());
            values << (idRole.isEmpty() ? QVariant(row) : index.data(role));
        }
        choices(target, key, label, labels, values, icons);
    }

    void fontButton(QObject *target, const char *key, const QString &label)
    {
        if (auto *field = bind(target, key)) {
            addRow(u"font"_s, label, {}, field, {{u"fixed"_s, QByteArrayView(key) == "fixed"}});
        }
    }

    QObject *settings(const KPluginMetaData &data, const char *key)
    {
        m_backend = KQuickConfigModuleLoader::loadModule(data, this, {}, m_view->qmlEngine()).plugin;
        if (!m_backend || !m_backend->authActionName().isEmpty()) {
            return nullptr;
        }
        if (data.pluginId() == u"kcm_fonts") {
            // KFonts::load also registers a preview image provider on a
            // mainUi() that does not exist on the overview.
            auto *fonts = qobject_cast<KQuickManagedConfigModule *>(m_backend);
            if (!fonts) {
                return nullptr;
            }
            fonts->KQuickManagedConfigModule::load();
        } else {
            m_backend->load();
        }
        return m_backend->property(key).value<QObject *>();
    }

    void changed()
    {
        setNeedsSave(std::any_of(m_fields.cbegin(), m_fields.cend(), [](const auto *field) { return field->dirty(); }));
    }

    PendingSetting *pending(KAbstractConfigModule *backend, QObject *target, std::function<QVariant()> read,
                            std::function<bool(const QVariant &)> write)
    {
        auto *field = new PendingSetting(this);
        field->target = target;
        field->backend = backend;
        field->read = std::move(read);
        field->write = std::move(write);
        m_fields.append(field);
        connect(field, &PendingSetting::valueChanged, this, &GroupSettings::changed);
        connect(field, &PendingSetting::availableChanged, this, &GroupSettings::changed);
        connect(target, &QObject::destroyed, field, [field] { field->setAvailable(false); });
        return field;
    }

    PendingSetting *bind(QObject *target, const char *key)
    {
        if (!target || !target->metaObject()->property(target->metaObject()->indexOfProperty(key)).isWritable()) {
            return nullptr;
        }
        auto *field = pending(m_backend, target, [target, key] { return target->property(key); },
                              [target, key](const QVariant &value) { return target->setProperty(key, value); });
        if (auto *config = qobject_cast<KCoreConfigSkeleton *>(target)) {
            auto name = QString::fromLatin1(key);
            auto *item = config->findItem(name);
            if (!item) {
                name[0] = name[0].toUpper();
                item = config->findItem(name);
            }
            field->setAvailable(item && !item->isImmutable());
        }
        return field;
    }

    void check(QObject *target, const char *key, const QString &label, const QString &text)
    {
        if (auto *field = bind(target, key)) {
            addRow(u"check"_s, label, text, field);
        }
    }

    PendingSetting *choices(QObject *target, const char *key, const QString &label, const QStringList &labels,
                            const QVariantList &values = {}, const QStringList &icons = {})
    {
        auto *field = labels.isEmpty() ? nullptr : bind(target, key);
        if (field) {
            addRow(u"choice"_s, label, {}, field, {{u"labels"_s, labels}, {u"values"_s, values}, {u"icons"_s, icons}});
        }
        return field;
    }

    void speed(QObject *target, const QString &label)
    {
        if (auto *field = bind(target, "pointerAcceleration")) {
            addRow(u"speed"_s, label, {}, field);
        }
    }
};
}

KCModule *createGroupSettings(ModuleView *parent, const QString &name, const QList<QPersistentModelIndex> &pages,
                              OpenGroupPage openPage, GroupScope scope, const QString &iconName)
{
    // KCModule installs a layout on its initial host. Give it a private
    // host during construction, before ModuleView takes the finished form.
    QWidget host;
    auto *group = new GroupSettings(&host, name, parent, std::move(openPage), iconName);
    for (const auto &page : pages) {
        group->add(page, scope);
    }
    group->complete();
    group->setParent(parent);
    group->widget()->setParent(parent);
    return group;
}

#include "GroupSettings.moc"
