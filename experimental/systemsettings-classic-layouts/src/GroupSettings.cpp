// SPDX-License-Identifier: GPL-2.0-or-later
#include "GroupSettings.h"

#include <KAuthorized>
#include <KCoreConfigSkeleton>
#include <KLocalizedString>
#include <KPluginFactory>

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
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
    GroupSettings(QWidget *parent, const QString &name)
        : KCModule(parent, KPluginMetaData(QJsonObject{{"KPlugin"_L1, QJsonObject{{"Name"_L1, name}, {"Id"_L1, "classic_group"_L1}}}}, u"classic_group"_s))
    {
        setButtons(Apply);
        auto *layout = new QVBoxLayout(widget());
        auto *body = new QWidget(widget());
        auto *form = new QFormLayout(body);
        form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
        form->setFormAlignment(Qt::AlignHCenter | Qt::AlignTop);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        const int em = widget()->fontMetrics().height();
        form->setVerticalSpacing(em / 2);
        form->setHorizontalSpacing(em * 2 / 3);
        auto *title = new QLabel(i18n("Common settings"));
        auto font = title->font();
        font.setBold(true);
        title->setFont(font);
        form->addRow(title);
        layout->addStretch(1);
        layout->addWidget(body, 0, Qt::AlignHCenter);
        layout->addStretch(2);
        m_form = form;
    }

    bool empty() const { return m_fields.isEmpty(); }

    void load() override
    {
        for (auto &field : m_fields) {
            if (field.target) {
                const auto value = field.target->property(field.key);
                field.reset(value);
                field.initial = field.read();
            }
        }
        setNeedsSave(false);
    }

    void save() override
    {
        QSet<KAbstractConfigModule *> changed;
        for (const auto &field : std::as_const(m_fields)) {
            if (field.dirty() && field.target->setProperty(field.key, field.read())) {
                changed.insert(field.backend);
            }
        }
        for (auto *module : changed) {
            module->save();
        }
        load();
    }

    void add(const KPluginMetaData &data)
    {
        const auto id = data.pluginId();
        if (data.isHidden() || !KAuthorized::authorizeControlModule(id)) {
            return;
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
            if (!mouse && device->property("tapFingerCount").toInt() > 0) {
                check(device, "tapToClick", i18n("Tapping:"), i18n("Tap to click"));
            }
            if (device->property("supportsNaturalScroll").toBool()) {
                check(device, "naturalScroll", mouse ? i18n("Mouse wheel:") : i18n("Touchpad scrolling:"), i18n("Invert scroll direction"));
            }
        } else if (id == u"kcm_kwinoptions") {
            auto *options = settings(data, "kwinSettings");
            choices(options, "focusPolicy", i18n("Window activation:"),
                    {i18n("Click to focus"), i18n("Focus follows mouse"), i18n("Focus under mouse"), i18n("Focus strictly under mouse")});
            choices(options, "placement", i18n("New windows:"),
                    {i18n("Minimal overlapping"), i18n("Maximized"), i18n("Random"), i18n("Centered"), i18n("In top-left corner"), i18n("Under mouse")});
            choices(options, "titlebarDoubleClickCommand", i18n("Double-click titlebar:"),
                    {i18n("Maximize"), i18n("Maximize vertically"), i18n("Maximize horizontally"), i18n("Minimize"), i18n("Lower"), i18n("Close"), i18n("On all desktops"), i18n("Do nothing")});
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
        const char *key;
        std::function<QVariant()> read;
        std::function<void(QVariant)> reset;
        QVariant initial;
        bool dirty() const { return target && read() != initial; }
    };
    QList<Field> m_fields;
    QFormLayout *m_form;
    KAbstractConfigModule *m_backend = nullptr;

    QObject *settings(const KPluginMetaData &data, const char *key)
    {
        m_backend = KPluginFactory::instantiatePlugin<KAbstractConfigModule>(data, this).plugin;
        if (!m_backend || !m_backend->authActionName().isEmpty()) {
            return nullptr;
        }
        m_backend->load();
        return m_backend->property(key).value<QObject *>();
    }

    void changed()
    {
        setNeedsSave(std::any_of(m_fields.cbegin(), m_fields.cend(), [](const auto &f) { return f.dirty(); }));
    }

    void bind(QObject *target, const char *key, const QString &label, QWidget *editor,
              std::function<QVariant()> read, std::function<void(QVariant)> reset)
    {
        if (!target || !target->metaObject()->property(target->metaObject()->indexOfProperty(key)).isWritable()) {
            delete editor;
            return;
        }
        if (auto *config = qobject_cast<KCoreConfigSkeleton *>(target)) {
            editor->setDisabled(config->isImmutable(QString::fromLatin1(key)));
        }
        connect(target, &QObject::destroyed, editor, [editor] { editor->setEnabled(false); });
        m_fields.append({m_backend, target, key, read, reset, {}});
        editor->setMinimumWidth(widget()->fontMetrics().height() * 14);
        m_form->addRow(label, editor);
    }

    void check(QObject *target, const char *key, const QString &label, const QString &text)
    {
        auto *box = new QCheckBox(text);
        connect(box, &QCheckBox::clicked, this, &GroupSettings::changed);
        bind(target, key, label, box, [box] { return box->isChecked(); }, [box](QVariant v) { box->setChecked(v.toBool()); });
    }

    void choices(QObject *target, const char *key, const QString &label, const QStringList &items)
    {
        auto *box = new QComboBox;
        box->addItems(items);
        connect(box, &QComboBox::activated, this, &GroupSettings::changed);
        bind(target, key, label, box, [box] { return box->currentIndex(); }, [box](QVariant v) { box->setCurrentIndex(v.toInt()); });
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

KCModule *createGroupSettings(QWidget *parent, const QString &name, const QList<KPluginMetaData> &pages)
{
    // KCModule installs a layout on its initial host. Give it a private
    // host during construction, before ModuleView takes the finished form.
    QWidget host;
    auto *group = new GroupSettings(&host, name);
    for (const auto &page : pages) {
        group->add(page);
    }
    if (group->empty()) {
        delete group;
        return nullptr;
    }
    group->setParent(parent);
    group->widget()->setParent(parent);
    group->load();
    return group;
}
