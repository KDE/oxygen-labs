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
#include <QFile>
#include <QFontDialog>
#include <QFormLayout>
#include <QPushButton>
#include <QScreen>
#include <QSpinBox>
#include <QStorageInfo>
#include <QTimeEdit>
#include <QTimeZone>
#include <QTreeView>
#include <QJsonObject>
#include <QLabel>
#include <QMetaProperty>
#include <QPointer>
#include <QSlider>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>

using namespace Qt::StringLiterals;

namespace
{
// Keep edits local until Apply. The original plugins own validation,
// persistence and service notifications, just as on their full pages.
class GroupSettings final : public KCModule
{
public:
    GroupSettings(QWidget *parent, const QString &name, ModuleView *view, OpenGroupPage openPage, const QString &iconName)
        : KCModule(parent, KPluginMetaData(QJsonObject{{"KPlugin"_L1, QJsonObject{{"Name"_L1, name}, {"Id"_L1, "classic_group"_L1}, {"Icon"_L1, iconName}}}}, u"classic_group"_s))
        , m_view(view)
        , m_openPage(std::move(openPage))
    {
        setButtons(Apply);
        auto *layout = new QVBoxLayout(widget());
        auto *body = new QWidget(widget());
        auto *form = new QFormLayout(body);
        m_form = form;
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        if (QFile::exists(u":/oxygen/forms/FormMetrics.qml"_s)) {
            // The toolbar names the group. Use the same form adapter as the
            // native settings pages to align labels and controls.
            layout->addStretch(1);
            layout->addWidget(body);
            layout->addStretch(2);
            return;
        }
        form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
        form->setFormAlignment(Qt::AlignHCenter | Qt::AlignTop);
        const int em = widget()->fontMetrics().height();
        form->setRowWrapPolicy(QFormLayout::WrapLongRows);
        body->setMaximumWidth(27 * em);
        form->setVerticalSpacing(em / 2);
        form->setHorizontalSpacing(em * 2 / 3);
        auto *title = new QLabel(i18n("Common settings"));
        auto font = title->font();
        font.setBold(true);
        title->setFont(font);
        form->addRow(title);
        m_titleRows = form->rowCount();
        layout->addStretch(1);
        auto *row = new QHBoxLayout;
        row->addStretch(1);
        row->addWidget(body, 100);
        row->addStretch(1);
        layout->addLayout(row);
        layout->addStretch(2);
    }

    void complete()
    {
        if (m_form->rowCount() == m_titleRows) {
            for (const auto &page : std::as_const(m_pages)) {
                action(page, QString(), page.name());
            }
        }
        if (m_fields.isEmpty()) {
            setButtons(NoAdditionalButton);
        }
    }

    void load() override
    {
        for (auto &field : m_fields) {
            if (field.target) {
                field.reset();
                field.initial = field.read();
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
        for (const auto &field : std::as_const(m_fields)) {
            if (field.dirty() && field.commit()) {
                if (field.backend) {
                    changed.insert(field.backend);
                }
#ifdef HAVE_SONNET
                if (field.target == m_spelling) {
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
                            box->setEnabled(source->isEnabled());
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
            m_form->addRow(i18n("Date format:"), new QLabel(locale.toString(QDate::currentDate(), QLocale::LongFormat)));
            m_form->addRow(i18n("Number format:"), new QLabel(locale.toString(12345.67, 'f', 2)));
            action(data, i18n("Language:"), i18n("Change language and formats…"));
#ifdef HAVE_SONNET
        } else if (id == u"kcm_spellchecking") {
            m_backend = nullptr;
            m_spelling = new Sonnet::Settings(this);
            check(m_spelling, "checkerEnabledByDefault", i18n("Spelling:"), i18n("Check spelling as you type"));
            check(m_spelling, "autodetectLanguage", QString(), i18n("Detect language automatically"));
#endif
        } else if (id == u"kcm_clock") {
            m_form->addRow(i18n("Time zone:"), new QLabel(QString::fromUtf8(QTimeZone::systemTimeZoneId())));
            action(data, i18n("Clock:"), i18n("Set time and time zone…"));
        } else if (id == u"kcm_nighttime") {
            auto *cycle = settings(data, "settings");
            auto *source = choices(cycle, "source", i18n("Day and night:"), {i18n("Follow sunrise and sunset"), i18n("Use fixed times")});
            if (source) {
                for (auto key : {"sunriseStart", "sunsetStart"}) {
                    auto *time = new QTimeEdit;
                    connect(time, &QTimeEdit::timeChanged, this, &GroupSettings::changed);
                    if (bind(cycle, key, QByteArrayView(key) == "sunriseStart" ? i18n("Day starts:") : i18n("Night starts:"), time,
                             [time] { return time->time(); }, [time](QVariant v) { time->setTime(v.toTime()); })) {
                        auto update = [this, time](int index) { m_form->setRowVisible(time, index == 1); };
                        connect(source, &QComboBox::currentIndexChanged, time, update);
                        update(source->currentIndex());
                    }
                }
            }
        } else if (id == u"kcm_kscreen") {
            if (!summary) {
                const auto size = QGuiApplication::primaryScreen()->size();
                m_form->addRow(i18n("Desktop size:"), new QLabel(i18n("%1 × %2", size.width(), size.height())));
            }
            action(data, i18n("Displays:"), i18n("Adjust resolution and scale…"));
        } else if (id == u"kcm_nightlight") {
            auto *night = settings(data, "nightLightSettings");
            if (night) {
                check(night, "active", i18n("Night Light:"), i18n("Use warmer colors at night"));
                if (summary) {
                    return;
                }
                auto *temp = new QSpinBox;
                temp->setRange(m_backend->property("minNightTemp").toInt(), m_backend->property("maxNightTemp").toInt());
                temp->setSingleStep(100);
                temp->setSuffix(i18nc("kelvin", " K"));
                connect(temp, &QSpinBox::valueChanged, this, &GroupSettings::changed);
                bind(night, "nightTemperature", i18n("Night temperature:"), temp, [temp] { return temp->value(); },
                     [temp](QVariant v) { temp->setValue(v.toInt()); });
            }
        } else if (id == u"kcm_screenlocker") {
            auto *lock = settings(data, "settings");
            check(lock, "lockOnResume", i18n("Screen lock:"), i18n("Lock after waking from sleep"));
            if (lock && lock->property("autolock").toBool() && lock->property("timeout").toDouble() > 0) {
                auto *delay = new QComboBox;
                for (int minutes : {1, 2, 5, 10, 15, 30}) {
                    delay->addItem(i18np("1 minute", "%1 minutes", minutes), double(minutes));
                }
                const auto current = lock->property("timeout");
                if (delay->findData(current) < 0) {
                    delay->addItem(i18n("%1 minutes", QLocale().toString(current.toDouble())), current);
                }
                connect(delay, &QComboBox::activated, this, &GroupSettings::changed);
                bind(lock, "timeout", i18n("Lock after inactivity:"), delay, [delay] { return delay->currentData(); },
                     [delay](QVariant v) { delay->setCurrentIndex(delay->findData(v)); });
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
                    auto *months = new QSpinBox;
                    months->setRange(history->minimum(), history->maximum());
                    months->setSpecialValueText(i18n("Forever"));
                    months->setEnabled(history->isEnabled());
                    connect(months, &QSpinBox::valueChanged, this, &GroupSettings::changed);
                    bind(history, "value", i18n("History in months:"), months, [months] { return months->value(); },
                         [months](QVariant v) { months->setValue(v.toInt()); });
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
                m_form->addRow(i18n("Free space:"), new QLabel(QLocale().formattedDataSize(home.bytesAvailable())));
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
    struct Field {
        KAbstractConfigModule *backend;
        QPointer<QObject> target;
        std::function<QVariant()> read;
        std::function<void()> reset;
        std::function<bool()> commit;
        QVariant initial;
        bool dirty() const { return target && read() != initial; }
    };
    ModuleView *const m_view;
    const OpenGroupPage m_openPage;
    QList<KPluginMetaData> m_pages;
#ifdef HAVE_SONNET
    Sonnet::Settings *m_spelling = nullptr;
#endif
    QList<Field> m_fields;
    QFormLayout *m_form;
    int m_titleRows = 0;
    KAbstractConfigModule *m_backend = nullptr;

    void sectionRow(const KPluginMetaData &data, const QModelIndex &page)
    {
        const auto id = data.pluginId();
        if (id == u"kcm_bluetooth") {
            auto *toggle = page.data(MenuModel::AuxiliaryActionRole).value<QAction *>();
            if (toggle && toggle->isCheckable() && toggle->isVisible()) {
                // Use the KCM's own action, but defer the change until Apply.
                auto *box = new QCheckBox(i18n("Enable Bluetooth"));
                box->setEnabled(toggle->isEnabled());
                connect(box, &QCheckBox::clicked, this, &GroupSettings::changed);
                connect(toggle, &QAction::enabledChanged, box, &QCheckBox::setEnabled);
                connect(toggle, &QObject::destroyed, box, [box] { box->setEnabled(false); });
                const int row = m_fields.size();
                m_fields.append({nullptr, toggle, [box] { return box->isChecked(); }, [box, toggle] { box->setChecked(toggle->isChecked()); },
                                 [box, toggle] {
                                     if (toggle->isEnabled() && toggle->isVisible() && toggle->isChecked() != box->isChecked()) {
                                         toggle->trigger();
                                     }
                                     return true;
                                 }, {}});
                connect(toggle, &QAction::toggled, this, [this, row](bool enabled) { syncToggle(row, enabled); });
                m_form->addRow(i18n("Bluetooth:"), box);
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

    void syncToggle(int row, bool enabled)
    {
        auto &field = m_fields[row];
        if (!field.dirty()) {
            field.reset();
        }
        field.initial = enabled;
        changed();
    }

    void action(const KPluginMetaData &data, const QString &label, const QString &text)
    {
        auto *button = new QPushButton(text);
        button->setMaximumWidth(widget()->fontMetrics().height() * 18);
        // Opening a page deletes the overview and its buttons.
        connect(button, &QPushButton::clicked, this, [this, id = data.pluginId()] { m_openPage(id); }, Qt::QueuedConnection);
        m_form->addRow(label, button);
    }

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
        auto *box = new QCheckBox(text);
        box->setEnabled(index.flags() & Qt::ItemIsEnabled);
        connect(box, &QCheckBox::clicked, this, &GroupSettings::changed);
        m_fields.append({m_backend, model, [box] { return box->isChecked(); },
                         [box, index] { box->setChecked(index.data(Qt::CheckStateRole).toInt() == Qt::Checked); },
                         [box, index, model] { return model->setData(index, box->checkState(), Qt::CheckStateRole); }, {}});
        m_form->addRow(label, box);
    }

#ifdef HAVE_NETWORKMANAGER
    void networkOption(bool wireless, const QString &label, const QString &text)
    {
        auto *box = new QCheckBox(text);
        auto *manager = NetworkManager::notifier();
        const auto read = wireless ? NetworkManager::isWirelessEnabled : NetworkManager::isNetworkingEnabled;
        const auto write = wireless ? NetworkManager::setWirelessEnabled : NetworkManager::setNetworkingEnabled;
        connect(box, &QCheckBox::clicked, this, &GroupSettings::changed);
        if (wireless) {
            box->setEnabled(NetworkManager::isWirelessHardwareEnabled());
            connect(manager, &NetworkManager::Notifier::wirelessHardwareEnabledChanged, box, &QCheckBox::setEnabled);
        }
        const int row = m_fields.size();
        m_fields.append({nullptr, manager, [box] { return box->isChecked(); }, [box, read] { box->setChecked(read()); },
                         [write, box] { write(box->isChecked()); return true; }, {}});
        connect(manager, wireless ? &NetworkManager::Notifier::wirelessEnabledChanged : &NetworkManager::Notifier::networkingEnabledChanged,
                this, [this, row](bool enabled) { syncToggle(row, enabled); });
        m_form->addRow(label, box);
    }
#endif

    void modelChoices(QObject *target, const char *key, const QString &label, const QVariant &source, const QByteArray &idRole = {})
    {
        auto *model = source.value<QAbstractItemModel *>();
        if (!model || !model->rowCount()) {
            return;
        }
        auto *box = new QComboBox;
        const int role = model->roleNames().key(idRole, -1);
        const int iconRole = model->roleNames().key("icon", -1);
        // The last application entry opens a chooser in the full KCM.
        const int count = model->rowCount() - (idRole.isEmpty() ? 1 : 0);
        for (int row = 0; row < count; ++row) {
            auto index = model->index(row, 0);
            const auto icon = iconRole < 0 ? QIcon() : QIcon::fromTheme(index.data(iconRole).toString());
            box->addItem(icon, index.data(Qt::DisplayRole).toString(), idRole.isEmpty() ? QVariant(row) : index.data(role));
        }
        if (!box->count() || (!idRole.isEmpty() && role < 0)) {
            delete box;
            return;
        }
        box->setPlaceholderText(i18n("Choose…"));
        connect(box, &QComboBox::activated, this, &GroupSettings::changed);
        bind(target, key, label, box, [box] { return box->currentData(); }, [box](QVariant v) { box->setCurrentIndex(box->findData(v)); });
    }

    void fontButton(QObject *target, const char *key, const QString &label)
    {
        auto *button = new QPushButton;
        const auto display = [button](QVariant value) {
            const auto font = value.value<QFont>();
            button->setProperty("selectedFont", font);
            button->setText(i18n("%1, %2 pt", font.family(), QLocale().toString(font.pointSizeF(), 'g', 4)));
        };
        auto read = [button] { return button->property("selectedFont"); };
        const bool fixed = QByteArrayView(key) == "fixed";
        connect(button, &QPushButton::clicked, this, [this, button, read, display, fixed] {
            bool accepted = false;
            auto font = QFontDialog::getFont(&accepted, read().value<QFont>(), button, i18n("Choose Font"),
                                             fixed ? QFontDialog::MonospacedFonts : QFontDialog::FontDialogOptions());
            if (accepted) {
                if (font.pointSizeF() < 4) {
                    font.setPointSize(4);
                }
                display(font);
                changed();
            }
        });
        bind(target, key, label, button, read, display);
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
        setNeedsSave(std::any_of(m_fields.cbegin(), m_fields.cend(), [](const auto &f) { return f.dirty(); }));
    }

    bool bind(QObject *target, const char *key, const QString &label, QWidget *editor,
              std::function<QVariant()> read, std::function<void(QVariant)> reset)
    {
        if (!target || !target->metaObject()->property(target->metaObject()->indexOfProperty(key)).isWritable()) {
            delete editor;
            return false;
        }
        if (auto *config = qobject_cast<KCoreConfigSkeleton *>(target)) {
            // KConfigXT properties start lowercase even when their
            // corresponding skeleton items start with a capital letter.
            auto name = QString::fromLatin1(key);
            auto *item = config->findItem(name);
            if (!item) {
                name[0] = name[0].toUpper();
                item = config->findItem(name);
            }
            editor->setDisabled(!item || item->isImmutable());
        }
        connect(target, &QObject::destroyed, editor, [editor] { editor->setEnabled(false); });
        m_fields.append({m_backend, target, read, [target, key, reset] { reset(target->property(key)); },
                         [target, key, read] { return target->setProperty(key, read()); }, {}});
        const int em = widget()->fontMetrics().height();
        editor->setMinimumWidth(11 * em);
        if (!qobject_cast<QCheckBox *>(editor)) {
            editor->setMaximumWidth(18 * em);
        }
        m_form->addRow(label, editor);
        return true;
    }

    void check(QObject *target, const char *key, const QString &label, const QString &text)
    {
        auto *box = new QCheckBox(text);
        connect(box, &QCheckBox::clicked, this, &GroupSettings::changed);
        bind(target, key, label, box, [box] { return box->isChecked(); }, [box](QVariant v) { box->setChecked(v.toBool()); });
    }

    QComboBox *choices(QObject *target, const char *key, const QString &label, const QStringList &items)
    {
        auto *box = new QComboBox;
        box->addItems(items);
        connect(box, &QComboBox::activated, this, &GroupSettings::changed);
        return bind(target, key, label, box, [box] { return box->currentIndex(); }, [box](QVariant v) { box->setCurrentIndex(v.toInt()); }) ? box : nullptr;
    }

    void speed(QObject *target, const QString &label)
    {
        auto *slider = new QSlider(Qt::Horizontal);
        slider->setRange(-100, 100);
        slider->setPageStep(20);
        slider->setTickInterval(20);
        slider->setTickPosition(QSlider::TicksBelow);
        connect(slider, &QSlider::valueChanged, this, &GroupSettings::changed);
        bind(target, "pointerAcceleration", label, slider, [slider] { return slider->value() / 100.0; },
             [slider](QVariant v) { const QSignalBlocker block(slider); slider->setValue(qRound(100 * v.toDouble())); });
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
    group->load();
    return group;
}
