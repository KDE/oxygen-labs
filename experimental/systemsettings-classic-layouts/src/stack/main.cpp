// SPDX-License-Identifier: GPL-2.0-or-later
#include "stack.h"
#include <KAboutData>
#include <KLocalizedString>
#include <QApplication>
#include <QCommandLineParser>
#include <QResource>
#include <QTextStream>
#include <QTimer>
#include <sys/resource.h>

using namespace Qt::StringLiterals;
int showStack(Stack &stack, int initialWidth);

int main(int argc, char **argv)
{
    if (qEnvironmentVariableIsEmpty("KDE_KIRIGAMI_FORMS_STYLE"))
        qputenv("KDE_KIRIGAMI_FORMS_STYLE", "flat");
    const auto localResources = qEnvironmentVariable("OXYGEN_KCM_STACK_RCC");
    if (!localResources.isEmpty() && !QResource::registerResource(localResources)) {
        qCritical("Cannot load the local KCM layouts.");
        return 2;
    }
    QCoreApplication::setApplicationName(u"oxygen-kcm-stack"_s);
    QApplication app(argc, argv);
    KLocalizedString::setApplicationDomain("systemsettings");
    KAboutData::setApplicationData(KAboutData(u"oxygen-kcm-stack"_s, u"KCM Stack"_s, u"1.0"_s));
    const auto args = app.arguments();
    if (args.size() == 10 && args[1] == u"--render") {
        app.setQuitOnLastWindowClosed(false);
        rlimit limit { 0, 0 };
        setrlimit(RLIMIT_CORE, &limit);
        const Appearance appearance { args[7], args[8], args[9].toInt() != 0 };
        applyTheme(appearance);
        for (const auto &p : inventory())
            if (p.id == args[2])
                return renderPanel(p.meta, args[3], args[4].toInt(), { args[5].toInt(), args[6].toInt() }, appearance.backgrounds);
        return 2;
    }

    QCommandLineParser cli;
    cli.setApplicationDescription(u"Compare installed KDE settings pages in one scrollable column."_s);
    cli.addHelpOption();
    cli.addOptions({ { u"list"_s, u"List modules in order with their layout groups."_s },
        { u"forms"_s, u"Show the modules adapted in the local form template preview."_s },
        { u"candidates"_s, u"Show possible form pages and detail editors. Combine with --forms to include adapted modules."_s },
        { u"export"_s, u"Save a stacked PNG with potentially personal pages masked."_s, u"path"_s },
        { u"open"_s, u"Open a PNG exported by KCM Stack without loading modules."_s, u"path"_s },
        { u"width"_s, u"Set the panel width in pixels (320 to 2400)."_s, u"px"_s, u"880"_s },
        { u"min-height"_s, u"Minimum live and exported panel height in pixels (120 to 1200)."_s, u"px"_s, u"320"_s },
        { u"max-height"_s, u"Optional maximum panel height in pixels (0 for no limit)."_s, u"px"_s, u"0"_s },
        { u"widget-style"_s, u"Preview a Qt widget style, for example Breeze."_s, u"name"_s },
        { u"color-scheme"_s, u"Preview an installed KDE color scheme, for example BreezeDark."_s, u"id"_s },
        { u"no-separators"_s, u"Hide page names, layout headings and dividers between settings pages."_s },
        { u"no-kirigami-backgrounds"_s, u"Show the window background through Kirigami pages."_s },
        { u"system-style"_s, u"Use the desktop style instead of Oxygen."_s } });
    cli.process(app);
    const bool liveOptions = cli.isSet(u"width"_s) || cli.isSet(u"min-height"_s) || cli.isSet(u"max-height"_s)
        || cli.isSet(u"no-kirigami-backgrounds"_s) || cli.isSet(u"color-scheme"_s) || cli.isSet(u"widget-style"_s);
    if (!cli.positionalArguments().isEmpty() || (cli.isSet(u"open"_s) && liveOptions))
        cli.showHelp(2);
    if (cli.isSet(u"system-style"_s))
        qputenv("SYSTEMSETTINGS_USE_DESKTOP_STYLE", "1");
    Stack stack;
    const auto defaultTheme = qEnvironmentVariableIsSet("SYSTEMSETTINGS_USE_DESKTOP_STYLE") ? QString() : u"Oxygen"_s;
    stack.appearance.style = cli.isSet(u"widget-style"_s) ? cli.value(u"widget-style"_s) : defaultTheme;
    stack.appearance.scheme = cli.isSet(u"color-scheme"_s) ? cli.value(u"color-scheme"_s) : defaultTheme;
    stack.appearance.backgrounds = !cli.isSet(u"no-kirigami-backgrounds"_s);
    applyTheme(stack.appearance);
    if (cli.isSet(u"open"_s)) {
        if (!stack.open(cli.value(u"open"_s))) {
            qCritical("Cannot read the KCM Stack PNG or its embedded index.");
            return 2;
        }
    } else {
        stack.width = cli.value(u"width"_s).toInt();
        bool maxOK = false;
        stack.limits.minimum = cli.value(u"min-height"_s).toInt();
        stack.limits.maximum = cli.value(u"max-height"_s).toInt(&maxOK);
        if (stack.width < 320 || stack.width > 2400 || stack.limits.minimum < Stack::floorLow
            || stack.limits.minimum > Stack::floorHigh || !maxOK
            || (stack.limits.maximum && stack.limits.maximum < stack.limits.minimum))
            cli.showHelp(2);
        stack.panels = inventory();
        if (!cli.isSet(u"list"_s))
            stack.loadPageHeadings();
    }
    if (cli.isSet(u"no-separators"_s))
        stack.separators = Stack::Separators::Hidden;
    const bool forms = cli.isSet(u"forms"_s);
    const bool candidates = cli.isSet(u"candidates"_s);
    if (forms || candidates) {
        stack.panels.removeIf([=](const Panel &p) {
            const auto fit = p.formFit();
            if (fit == FormFit::Adapted)
                return !forms;
            return fit == FormFit::Other || !candidates;
        });
    }
    if (stack.panels.isEmpty()) {
        qCritical("No KDE settings modules found.");
        return 2;
    }
    if (cli.isSet(u"list"_s)) {
        QTextStream out(stdout);
        for (const auto &p : stack.panels)
            out << p.id << '\t' << p.heading() << '\t' << p.title << '\n';
        return 0;
    }
    if (cli.isSet(u"export"_s)) {
        app.setQuitOnLastWindowClosed(false);
        stack.changed = [&] {
            if (stack.completed % 10 == 0 || stack.completed == stack.panels.size())
                QTextStream(stderr) << "Processed " << stack.completed << " of " << stack.panels.size() << " modules\n";
            if (stack.completed != stack.panels.size())
                return;
            QList<int> indices;
            for (int i = 0; i < stack.panels.size(); ++i)
                indices.append(i);
            QString error;
            if (!stack.save(cli.value(u"export"_s), indices, error)) {
                qCritical().noquote() << error;
                app.exit(2);
                return;
            }
            QTextStream(stderr) << "Saved " << cli.value(u"export"_s) << " with " << stack.failed << " unavailable modules\n";
            app.exit(stack.failed ? 1 : 0);
        };
        if (cli.isSet(u"open"_s))
            QTimer::singleShot(0, &stack, stack.changed);
        else
            QTimer::singleShot(0, &stack, &Stack::start);
        return app.exec();
    }
    return showStack(stack, cli.isSet(u"width"_s) ? stack.width : 0);
}
