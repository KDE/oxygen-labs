/**
 * SPDX-FileCopyrightText: 2009 Ben Cooksley <bcooksley@kde.org>
 *
 * This file was sourced from the System Settings package
 * SPDX-FileCopyrightText: 2005 Benjamin C Meyer <ben+systempreferences at meyerhome dot net>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include <KAboutData>
#include <KColorScheme>
#include <KCrash>
#include <KSharedConfig>
#include <QApplication>
#include <QCommandLineParser>
#include <QResource>
#include <QStandardPaths>
#include <QStyleFactory>
#include <QSurfaceFormat>

#include <KDBusService>
#include <KLocalizedString>
#include <KPluginMetaData>
#include <KWindowSystem>
#include <iostream>

#include "SettingsBase.h"
#include "kcmmetadatahelpers.h"

int main(int argc, char *argv[])
{
    // The development launcher uses the same executable with independent
    // preferences and permits several previews to run at the same time.
    const bool preview = qEnvironmentVariableIsSet("OXYGEN_SETTINGS_PREVIEW");
    qunsetenv("OXYGEN_SETTINGS_PREVIEW");

    auto format = QSurfaceFormat::defaultFormat();
    format.setOption(QSurfaceFormat::ResetNotification);
    QSurfaceFormat::setDefaultFormat(format);

    const QString binaryName = preview ? QStringLiteral("systemsettings-classic-layouts") : QStringLiteral("oxygen-systemsettings-prototype");
    constexpr auto mode = SidebarMode::SystemSettings;

    if (qgetenv("KDE_KIRIGAMI_FORMS_STYLE") != QByteArrayLiteral("cards")) {
        qputenv("KDE_KIRIGAMI_FORMS_STYLE", "flat");
    }

    // Let the platform theme open this application's configuration from startup.
    QCoreApplication::setApplicationName(binaryName);

    QApplication application(argc, argv);
    QString layouts;
#ifdef OXYGEN_LOCAL_FORMS
    if (!preview || !qEnvironmentVariableIsSet("OXYGEN_INSTALLED_MODULES")) {
        const auto dataDir = SettingsBase::dataDirectory();
        layouts = dataDir + QStringLiteral("/layouts.rcc");
        if (!QResource::registerResource(layouts)) {
            qCritical() << "Cannot load the Oxygen settings layouts from" << layouts;
            return 2;
        }
        qputenv("QML_DISABLE_DISK_CACHE", "1");
        QCoreApplication::addLibraryPath(dataDir + QStringLiteral("/plugins"));
    }
#endif
    const bool useOxygen = preview ? !qEnvironmentVariableIsSet("SYSTEMSETTINGS_USE_DESKTOP_STYLE")
                                   : qEnvironmentVariableIsSet("OXYGEN_PROTOTYPE_STYLE");
    if (useOxygen) {
        if (auto oxygen = QStyleFactory::create(QStringLiteral("Oxygen"))) {
            QApplication::setStyle(oxygen);
        }
        const auto palette = QStandardPaths::locate(QStandardPaths::GenericDataLocation, QStringLiteral("color-schemes/Oxygen.colors"));
        if (!palette.isEmpty()) {
            application.setProperty("KDE_COLOR_SCHEME_PATH", palette);
            QApplication::setPalette(KColorScheme::createApplicationPalette(KSharedConfig::openConfig(palette, KConfig::SimpleConfig)));
        }
    }
    // The ki18n application domain must be set before we make any i18n() calls.
    KLocalizedString::setApplicationDomain(QByteArrayLiteral("systemsettings"));

    const QString previewTitle = layouts.isEmpty() ? i18n("System Settings Preview") : i18n("System Settings Preview (Local Forms)");
    KAboutData aboutData(binaryName,
                         preview ? previewTitle : i18n("System Settings (Oxygen Prototype)"),
                         QStringLiteral(PROJECT_VERSION),
                         i18n("Explore alternative layouts for KDE System Settings."),
                         KAboutLicense::GPL,
                         i18n("(c) 2009, Ben Cooksley"));
    aboutData.setDesktopFileName(binaryName);
    aboutData.setHomepage(QStringLiteral("https://invent.kde.org/libraries/oxygen-labs/-/tree/oxygen-labs/experimental/systemsettings-classic-layouts"));
    application.setWindowIcon(QIcon::fromTheme(QStringLiteral("preferences-system")));

    aboutData.addAuthor(i18n("Ben Cooksley"), i18n("Maintainer"), QStringLiteral("bcooksley@kde.org"));
    aboutData.addAuthor(i18n("Marco Martin"), i18n("Author"), QStringLiteral("mart@kde.org"));
    aboutData.addAuthor(i18n("Mathias Soeken"), i18n("Developer"), QStringLiteral("msoeken@informatik.uni-bremen.de"));
    aboutData.addAuthor(i18n("Will Stephenson"), i18n("Internal module representation, internal module model"), QStringLiteral("wstephenson@kde.org"));

    KAboutData::setApplicationData(aboutData);

    QCoreApplication::setOrganizationDomain(QStringLiteral("kde.org"));

    QCommandLineParser parser;

    parser.addOption(QCommandLineOption(QStringLiteral("list"), i18n("List all possible modules")));
    parser.addPositionalArgument(QStringLiteral("module"), i18n("Configuration module to open"));
    parser.addOption(QCommandLineOption(QStringLiteral("args"), i18n("Arguments for the module"), QStringLiteral("arguments")));

    aboutData.setupCommandLine(&parser);

    parser.process(application);
    aboutData.processCommandLine(&parser);

    if (parser.isSet(QStringLiteral("list"))) {
        std::cout << i18n("The following modules are available:").toLocal8Bit().data() << std::endl;

        constexpr auto source = MetaDataSource::SystemSettings;
        const auto modules = findKCMsMetaData(source) << findExternalKCMModules(source);

        int maxLen = 0;

        for (const auto &metaData : modules) {
            const int len = metaData.pluginId().length();
            if (len > maxLen) {
                maxLen = len;
            }
        }

        for (const auto &metaData : modules) {
            QString entry(QStringLiteral("%1 - %2"));

            entry = entry.arg(metaData.pluginId().leftJustified(maxLen, QLatin1Char(' ')),
                              !metaData.description().isEmpty() ? metaData.description() : i18n("No description available"));

            std::cout << entry.toLocal8Bit().data() << std::endl;
        }
        return 0;
    }

    if (parser.positionalArguments().count() > 1) {
        std::cerr << "Only one module argument may be passed" << std::endl;
        return -1;
    }

    const QStringList args = parser.value(QStringLiteral("args")).split(QRegularExpression(QStringLiteral(" +")), Qt::SkipEmptyParts);
    QString startupModule;

    if (parser.positionalArguments().count() == 1) {
        startupModule = parser.positionalArguments().constFirst();
    }

    if (!args.isEmpty() && startupModule.isEmpty()) {
        std::cerr << "Arguments may only be passed when specifying a module" << std::endl;
        return -1;
    }

    // Reopen the prototype without activating the installed System Settings.
    KDBusService service(preview ? KDBusService::Multiple : KDBusService::Unique);

    KCrash::initialize();

    auto mainWindow = new SettingsBase(mode, startupModule, args);

    QObject::connect(&service, &KDBusService::activateRequested, mainWindow, [mainWindow](const QStringList &arguments) {
        // We can't use startupModule and args from above since they come from the existing instance, so we need to parse arguments.
        // We don't need to do the error checking again though.
        QCommandLineParser parser;
        parser.addPositionalArgument(QStringLiteral("module"), i18n("Configuration module to open"));
        parser.addOption(QCommandLineOption(QStringLiteral("args"), i18n("Arguments for the module"), QStringLiteral("arguments")));

        parser.parse(arguments);

        const QStringList args = parser.value(QStringLiteral("args")).split(QRegularExpression(QStringLiteral(" +")), Qt::SkipEmptyParts);
        QString startupModule;

        if (parser.positionalArguments().count() == 1) {
            startupModule = parser.positionalArguments().constFirst();
        }

        if (!startupModule.isEmpty()) {
            mainWindow->setStartupModule(startupModule);
            mainWindow->setStartupModuleArgs(args);
            mainWindow->reloadStartupModule();
        }

        KWindowSystem::updateStartupId(mainWindow->windowHandle());
        KWindowSystem::activateWindow(mainWindow->windowHandle());
    });

    return application.exec();
}
