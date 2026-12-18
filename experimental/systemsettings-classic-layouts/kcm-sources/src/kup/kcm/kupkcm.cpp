// SPDX-FileCopyrightText: 2020 Simon Persson <simon.persson@mykolab.com>
//
// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL

#include "kupkcm.h"
#include "backupplan.h"
#include "backupplanwidget.h"
#include "kupdaemon.h"
#include "kupsettings.h"
#include "planstatuswidget.h"

#include <QApplication>
#include <QCheckBox>
#include <QDBusInterface>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedLayout>
#include <QTimer>

#include <KAboutData>
#include <KBusyIndicatorWidget>
#include <KConfigDialogManager>
#include <KLineEdit>
#include <KLocalizedString>
#include <KMessageBox>
#include <KPluginFactory>
#include <KProcess>

K_PLUGIN_CLASS_WITH_JSON(KupKcm, "kcm_kup.json")

KupKcm::KupKcm(QObject *pParent, const KPluginMetaData &pPluginMetaData, const QVariantList &pArgs)
    : KCModule(pParent, pPluginMetaData)
    , mSourcePageToShow(0)
{
    setObjectName(QStringLiteral("kcm_kup")); // needed for the kconfigdialogmanager magic
    setButtons((Apply | buttons()) & ~Default);

    QListIterator<QVariant> lIter(pArgs);
    while (lIter.hasNext()) {
        QVariant lVariant = lIter.next();
        if (lVariant.userType() == QMetaType::QString) {
            QString lArgument = lVariant.toString();
            if (lArgument == QStringLiteral("show_sources") && lIter.hasNext()) {
                mSourcePageToShow = lIter.next().toString().toInt();
            }
        }
    }

    // The tools may take a while to start. Keep navigation responsive and
    // build the plan widgets only when the supported backends are known.
    auto *loading = new KBusyIndicatorWidget(widget());
    loading->setObjectName(QStringLiteral("kcmLoadingIndicator"));
    loading->setAccessibleName(i18n("Loading Backups…"));
    loading->setFixedSize(32, 32);
    auto *placeholder = new QVBoxLayout(widget());
    placeholder->addWidget(loading, 0, Qt::AlignCenter);

    mPendingChecks = 3;
    auto check = [this, loading](const QString &program, const QStringList &arguments, auto onSuccess) {
        auto *process = new QProcess(qApp);
        process->setProcessChannelMode(QProcess::MergedChannels);
        auto complete = [this, process, loading, onSuccess](bool success) {
            if (success) {
                onSuccess(process->readAllStandardOutput());
            }
            if (--mPendingChecks == 0) {
                delete loading;
                delete widget()->layout();
                initialize();
                load();
            }
        };
        // Finish only once. FailedToStart is the one failure for which
        // QProcess does not also emit finished.
        connect(process, &QProcess::errorOccurred, this, [complete](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) {
                complete(false);
            }
        });
        connect(process, &QProcess::finished, this, [complete](int code, QProcess::ExitStatus status) {
            complete(status == QProcess::NormalExit && code == 0);
        });
        connect(process, &QProcess::stateChanged, process, [process](QProcess::ProcessState state) {
            if (state == QProcess::NotRunning) {
                process->deleteLater();
            }
        });
        connect(this, &QObject::destroyed, process, &QProcess::kill);
        QTimer::singleShot(10000, process, &QProcess::kill);
        process->start(program, arguments);
    };
    check(QStringLiteral("bup"), {QStringLiteral("version")}, [this](const QByteArray &output) {
        mBupVersion = QString::fromUtf8(output);
    });
    check(QStringLiteral("bup"), {QStringLiteral("fsck"), QStringLiteral("--par2-ok")}, [this](const QByteArray &) {
        mPar2Available = true;
    });
    check(QStringLiteral("rsync"), {QStringLiteral("--version")}, [this](const QByteArray &output) {
        mRsyncVersion = QString::fromLocal8Bit(output).section(QLatin1Char('\n'), 0, 0).split(QLatin1Char(' '), Qt::SkipEmptyParts).value(2);
    });
}

void KupKcm::initialize()
{
    if (mBupVersion.isEmpty() && mRsyncVersion.isEmpty()) {
        auto lSorryIcon = new QLabel;
        lSorryIcon->setPixmap(QIcon::fromTheme(QStringLiteral("dialog-error")).pixmap(64, 64));
        QString lInstallMessage = i18n(
            "<h2>Backup programs are missing</h2>"
            "<p>Before you can activate any backup plan you need to "
            "install either of</p>"
            "<ul><li>bup, for versioned backups</li>"
            "<li>rsync, for synchronized backups</li></ul>");
        auto lSorryText = new QLabel(lInstallMessage);
        lSorryText->setWordWrap(true);
        auto lHLayout = new QHBoxLayout;
        lHLayout->addWidget(lSorryIcon);
        lHLayout->addWidget(lSorryText, 1);
        widget()->setLayout(lHLayout);
    } else {
        mConfig = KSharedConfig::openConfig(QStringLiteral("kuprc"));
        mSettings = new KupSettings(mConfig, this);
        for (int i = 0; i < mSettings->mNumberOfPlans; ++i) {
            mPlans.append(new BackupPlan(i + 1, mConfig, this));
            mConfigManagers.append(nullptr);
            mPlanWidgets.append(nullptr);
            mStatusWidgets.append(nullptr);
        }
        createSettingsFrontPage();
        addConfig(mSettings, mFrontPage);

        mStackedLayout = new QStackedLayout;
        mStackedLayout->addWidget(mFrontPage);
        widget()->setLayout(mStackedLayout);
    }
}

void KupKcm::load()
{
    if (!mFrontPage) {
        return;
    }
    // status will be set correctly after construction, set to checked here to
    // match the enabled status of other widgets
    mEnableCheckBox->setChecked(true);
    for (int i = 0; i < mSettings->mNumberOfPlans; ++i) {
        if (!mConfigManagers.at(i))
            createPlanWidgets(i);
        mConfigManagers.at(i)->updateWidgets();
    }
    for (int i = mSettings->mNumberOfPlans; i < mPlans.count();) {
        completelyRemovePlan(i);
    }
    KCModule::load();
    // this call is needed because it could have been set true before, now load() is called
    // because user pressed reset button. need to manually reset the "changed" state to false
    // in this case.
    unmanagedWidgetChangeState(false);
    if (mSourcePageToShow > 0) {
        mStackedLayout->setCurrentIndex(mSourcePageToShow);
        mPlanWidgets[mSourcePageToShow - 1]->showSourcePage();
        mSourcePageToShow = 0; // only trigger on first load after startup.
    }
}

void KupKcm::save()
{
    if (!mFrontPage) {
        return;
    }
    int lPlansRemoved = 0;
    for (int i = 0; i < mPlans.count(); ++i) {
        auto *lPlan = mPlans.at(i);
        auto *lManager = mConfigManagers.at(i);
        if (lManager == nullptr) {
            lPlan->setDefaults();
            lPlan->save();
            delete mPlans.takeAt(i);
            mConfigManagers.removeAt(i);
            mStatusWidgets.removeAt(i);
            delete mPlanWidgets.takeAt(i);
            ++lPlansRemoved;
            --i;
            continue;
        }
        if (lPlansRemoved != 0) {
            // config manager does not detect a changed group name of the config items.
            // To work around, read default settings - config manager will then notice
            // changed values and save current widget status into the config using the
            // new group name. If all settings for the plan already was default then
            // nothing was saved anyway, either under old or new group name.
            // This also removes all entries from the config file under the old plan
            // number group.
            lPlan->setDefaults();
            lPlan->save();

            lPlan->setPlanNumber(i + 1);
        }
        mPlanWidgets.at(i)->saveExtraData();
        lManager->updateSettings();
        mStatusWidgets.at(i)->updateIcon();

        QWidget *wid = widget();

        if (lPlan->mDestinationType == 1 && lPlan->mExternalUUID.isEmpty()) {
            KMessageBox::information(wid,
                                     xi18nc("@info %1 is the name of the backup plan",
                                            "%1 does not have a destination!<nl/>"
                                            "No backups will be saved by this plan.",
                                            lPlan->mDescription),
                                     xi18nc("@title:window", "Warning"),
                                     QString(),
                                     KMessageBox::Dangerous);
        }

        if (lPlan->mPathsIncluded.isEmpty()) {
            KMessageBox::information(wid,
                                     xi18nc("@info %1 is the name of the backup plan",
                                            "%1 does not include any files!<nl/>"
                                            "This plan will not be activated.",
                                            lPlan->mDescription),
                                     xi18nc("@title:window", "Warning"),
                                     QString(),
                                     KMessageBox::Dangerous);
        }
    }
    mSettings->mNumberOfPlans = mPlans.count();
    mSettings->save();

    KCModule::save();

    QDBusInterface lInterface(KUP_DBUS_SERVICE_NAME, KUP_DBUS_OBJECT_PATH);
    if (lInterface.isValid()) {
        lInterface.call(QStringLiteral("reloadConfig"));
    } else {
        KProcess::startDetached(QStringLiteral("kup-daemon"));
    }
}

void KupKcm::updateChangedStatus()
{
    bool lHasUnmanagedChanged = false;
    foreach (KConfigDialogManager *lConfigManager, mConfigManagers) {
        if (!lConfigManager || lConfigManager->hasChanged()) {
            lHasUnmanagedChanged = true;
            break;
        }
    }
    if (mPlanWidgets.count() != mSettings->mNumberOfPlans)
        lHasUnmanagedChanged = true;
    unmanagedWidgetChangeState(lHasUnmanagedChanged);
}

void KupKcm::showFrontPage()
{
    mStackedLayout->setCurrentIndex(0);
}

void KupKcm::createSettingsFrontPage()
{
    mFrontPage = new QWidget;
    auto lHLayout = new QHBoxLayout;
    auto lVLayout = new QVBoxLayout;
    auto lScrollArea = new QScrollArea;
    auto lCentralWidget = new QWidget(lScrollArea);
    mVerticalLayout = new QVBoxLayout;
    lScrollArea->setWidget(lCentralWidget);
    lScrollArea->setWidgetResizable(true);
    lScrollArea->setFrameStyle(QFrame::NoFrame);

    auto lAddPlanButton = new QPushButton(QIcon::fromTheme(QStringLiteral("list-add")), xi18nc("@action:button", "Add New Plan…"));
    connect(lAddPlanButton, &QPushButton::clicked, this, [this] {
        mPlans.append(new BackupPlan(mPlans.count() + 1, mConfig, this));
        if (mBupVersion.isEmpty())
            mPlans.last()->mBackupType = 1;
        mConfigManagers.append(nullptr);
        mPlanWidgets.append(nullptr);
        mStatusWidgets.append(nullptr);
        createPlanWidgets(mPlans.count() - 1);
        updateChangedStatus();
        emit mStatusWidgets.at(mPlans.count() - 1)->configureMe();
    });

    mEnableCheckBox = new QCheckBox(xi18nc("@option:check", "Backups enabled"));
    mEnableCheckBox->setObjectName(QStringLiteral("kcfg_Backups enabled"));
    connect(mEnableCheckBox, &QCheckBox::toggled, lAddPlanButton, &QPushButton::setEnabled);

    lHLayout->addWidget(mEnableCheckBox);
    lHLayout->addStretch();
    lHLayout->addWidget(lAddPlanButton);
    lVLayout->addLayout(lHLayout);
    lVLayout->addWidget(lScrollArea);
    mFrontPage->setLayout(lVLayout);

    auto lFilediggerButton = new QPushButton(xi18nc("@action:button", "Open and restore from existing backups"));
    connect(lFilediggerButton, &QPushButton::clicked, [] {
        KProcess::startDetached(QStringLiteral("kup-filedigger"));
    });
    mVerticalLayout->addWidget(lFilediggerButton);
    mVerticalLayout->addStretch(1);
    lCentralWidget->setLayout(mVerticalLayout);
}

void KupKcm::createPlanWidgets(int pIndex)
{
    auto lPlanWidget = new BackupPlanWidget(mPlans.at(pIndex), mBupVersion, mRsyncVersion, mPar2Available);
    connect(lPlanWidget, SIGNAL(requestOverviewReturn()), this, SLOT(showFrontPage()));
    auto lConfigManager = new KConfigDialogManager(lPlanWidget, mPlans.at(pIndex));
    lConfigManager->setObjectName(objectName());
    connect(lConfigManager, SIGNAL(widgetModified()), this, SLOT(updateChangedStatus()));
    auto lStatusWidget = new PlanStatusWidget(mPlans.at(pIndex));
    connect(lStatusWidget, &PlanStatusWidget::removeMe, this, [this] {
        int lIndex = mStatusWidgets.indexOf(qobject_cast<PlanStatusWidget *>(sender()));
        if (lIndex < mSettings->mNumberOfPlans)
            partiallyRemovePlan(lIndex);
        else
            completelyRemovePlan(lIndex);
        updateChangedStatus();
    });
    connect(lStatusWidget, &PlanStatusWidget::configureMe, this, [this] {
        int lIndex = mStatusWidgets.indexOf(qobject_cast<PlanStatusWidget *>(sender()));
        mStackedLayout->setCurrentIndex(lIndex + 1);
    });
    connect(lStatusWidget, &PlanStatusWidget::duplicateMe, this, [this] {
        int lIndex = mStatusWidgets.indexOf(qobject_cast<PlanStatusWidget *>(sender()));
        auto lNewPlan = new BackupPlan(mPlans.count() + 1, mConfig, this);
        lNewPlan->copyFrom(*mPlans.at(lIndex));
        mPlans.append(lNewPlan);
        mConfigManagers.append(nullptr);
        mPlanWidgets.append(nullptr);
        mStatusWidgets.append(nullptr);
        createPlanWidgets(mPlans.count() - 1);
        // crazy trick to make the config system realize that stuff has changed
        // and will need to be saved.
        lNewPlan->setDefaults();
        updateChangedStatus();
    });
    connect(mEnableCheckBox, &QCheckBox::toggled, lStatusWidget, &PlanStatusWidget::setEnabled);
    connect(lPlanWidget->mDescriptionEdit, &KLineEdit::textChanged, lStatusWidget->mDescriptionLabel, &QLabel::setText);

    mConfigManagers[pIndex] = lConfigManager;
    mPlanWidgets[pIndex] = lPlanWidget;
    mStackedLayout->insertWidget(pIndex + 1, lPlanWidget);
    mStatusWidgets[pIndex] = lStatusWidget;
    // always insert at end, before the file digger button and strech space at the bottom.
    mVerticalLayout->insertWidget(mVerticalLayout->count() - 2, lStatusWidget);
}

void KupKcm::completelyRemovePlan(int pIndex)
{
    delete mConfigManagers.takeAt(pIndex);
    delete mStatusWidgets.takeAt(pIndex);
    delete mPlanWidgets.takeAt(pIndex);
    delete mPlans.takeAt(pIndex);
}

void KupKcm::partiallyRemovePlan(int pIndex)
{
    mConfigManagers.at(pIndex)->deleteLater();
    mConfigManagers[pIndex] = nullptr;
    mStatusWidgets.at(pIndex)->deleteLater();
    mStatusWidgets[pIndex] = nullptr;
}

#include "kupkcm.moc"
