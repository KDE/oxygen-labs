// SPDX-License-Identifier: GPL-2.0-or-later
#include "stack.h"
#include "privacy.h"
#include "widgetform.h"
#include <QApplication>
#include <QImageReader>
#include <QImageWriter>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QPalette>
#include <QProcess>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QTextLayout>
#include <QSaveFile>
#include <QStyle>
#include <QStyleOption>
#include <QTimer>

using namespace Qt::StringLiterals;

// Lay out module names with the same metrics as native form sections. The
// stack owns the title so unloaded and privacy-masked pages still have one.
class PageHeadings
{
public:
    PageHeadings()
    {
        QQmlComponent component(&engine, QUrl(u"qrc:/oxygen/forms/FormMetrics.qml"_s));
        metrics.reset(component.create());
        if (!metrics)
            qWarning() << component.errors();
    }

    bool valid() const { return bool(metrics); }

    int height(const QString &title, int width)
    {
        const auto &text = layout(title, width);
        return qCeil(text.boundingRect().bottom()) + value("rowGap");
    }

    void paint(QPainter &painter, const QString &title, int width, int top)
    {
        const auto &text = layout(title, width);
        const auto last = text.lineAt(text.lineCount() - 1);
        const int base = qRound(last.y() + last.ascent());
        const int gap = value("columnGap");
        const int start = value("controlOffset");
        const int end = start + value("fieldSpace");
        const int advance = qCeil(last.naturalTextWidth());
        auto ink = qApp->palette().color(QPalette::WindowText);
        painter.save();
        painter.translate(value("inset"), top);
        painter.setPen(ink);
        text.draw(&painter, QPointF());
        ink.setAlphaF(.10);
        if (start > 0) {
            const int leading = value("labelArea") - advance - gap;
            if (leading > 0)
                painter.fillRect(0, base, leading, 1, ink);
            painter.fillRect(start, base, end - start, 1, ink);
        } else if (text.lineCount() == 1 && end - advance - gap >= value("unit")) {
            painter.fillRect(advance + gap, base, end - advance - gap, 1, ink);
        }
        painter.restore();
    }

private:
    int value(const char *key) const { return metrics->property(key).toInt(); }

    const QTextLayout &layout(const QString &title, int width)
    {
        if (width != lastWidth) {
            lastWidth = width;
            layouts.clear();
            metrics->setProperty("pageWidth", width);
        }
        auto &text = layouts[title];
        if (text)
            return *text;
        const bool stacked = metrics->property("stacked").toBool();
        const int size = value(stacked ? "contentWidth" : "labelWidth");
        const int x = stacked ? 0 : value("labelArea") - size;
        text = std::make_shared<QTextLayout>(title, sectionFont(qApp->font(), metrics.get()));
        QTextOption options;
        options.setAlignment(stacked ? Qt::AlignLeft : Qt::AlignRight);
        options.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        text->setTextOption(options);
        text->setCacheEnabled(true);
        text->beginLayout();
        qreal y = value("sectionTopPadding");
        for (auto line = text->createLine(); line.isValid(); line = text->createLine()) {
            line.setLineWidth(size);
            line.setPosition(QPointF(x, y));
            y += line.height();
        }
        text->endLayout();
        return *text;
    }

    QQmlEngine engine;
    std::unique_ptr<QObject> metrics;
    int lastWidth = 0;
    QHash<QString, std::shared_ptr<QTextLayout>> layouts;
};

Stack::Stack() = default;

void Stack::loadPageHeadings()
{
    if (!QFile::exists(u":/oxygen/forms/FormMetrics.qml"_s))
        return;
    headings = std::make_unique<PageHeadings>();
    if (!headings->valid())
        headings.reset();
}

Stack::~Stack()
{
    for (auto *job : running) {
        job->disconnect(this);
        job->kill();
        job->waitForFinished(1000);
    }
}

void Stack::start()
{
    if (!directory.isValid()) {
        for (auto &p : panels)
            p.failure = u"Cannot create a temporary directory"_s;
        completed = failed = panels.size();
        changed();
        return;
    }
    schedule();
}

void Stack::schedule()
{
    while (running.size() < 4 && next < panels.size())
        capture(next++, false);
}

void Stack::capture(int index, bool retry)
{
    auto *job = new QProcess(this);
    running.insert(job);
    auto env = QProcessEnvironment::systemEnvironment();
    if (retry)
        env.insert(u"QT_QUICK_BACKEND"_s, u"software"_s);
    env.insert(u"QT_SCALE_FACTOR"_s, u"1"_s);
    env.insert(u"QT_FORCE_STDERR_LOGGING"_s, u"1"_s);
    if (!env.contains(u"SYSTEMSETTINGS_USE_DESKTOP_STYLE"_s))
        env.insert(u"QT_QPA_PLATFORMTHEME"_s, u"kde"_s);
    if (retry)
        env.insert(u"QT_QPA_PLATFORM"_s, u"offscreen"_s);
    job->setProcessEnvironment(env);
    job->setStandardOutputFile(QProcess::nullDevice());
    job->setStandardErrorFile(QProcess::nullDevice());
    const QString file = directory.filePath(QString::number(index) + u".png"_s);
    auto finish = [this, job, index, retry, file](bool ok) {
        if (!running.remove(job))
            return;
        job->deleteLater();
        auto &p = panels[index];
        if (ok)
            p.image.load(file, "PNG");
        QFile::remove(file);
        if (p.image.isNull()) {
            if (!retry) {
                capture(index, true);
                return;
            }
            p.failure = u"Preview unavailable"_s;
            ++failed;
            qWarning().noquote() << p.id << p.failure;
        } else {
            p.kind = p.image.text(u"Layout"_s);
            p.maskedByWorker = p.image.text(u"Masked"_s) == u"1";
        }
        ++completed;
        schedule();
        changed();
    };
    connect(job, &QProcess::finished, this,
        [finish](int code, QProcess::ExitStatus status) { finish(code == 0 && status == QProcess::NormalExit); });
    connect(job, &QProcess::errorOccurred, this, [finish](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            finish(false);
    });
    // Give a slow module one longer attempt without blocking the other workers.
    QTimer::singleShot(retry ? 45000 : 15000, job, &QProcess::kill);
    job->start(QCoreApplication::applicationFilePath(),
        { u"--render"_s, panels[index].id, file, QString::number(width), QString::number(limits.minimum),
            QString::number(limits.maximum), appearance.style, appearance.scheme, QString::number(appearance.backgrounds) });
}

int Stack::panelHeight(int index) const
{
    const auto &image = panels[index].image;
    return image.isNull() ? limits.apply(panels[index].naturalHeight) : image.height();
}

int Stack::pageTitleHeight(const Panel &panel) const
{
    if (!separateTitles)
        return 0;
    if (!panel.savedTitle.isNull())
        return panel.savedTitle.height();
    return headings ? headings->height(panel.title, width) : titleHeight;
}

// A section starts at its first matching module, even after filtering.
// Keep the separator outside the height and measuring logic of each KCM.
int Stack::headerHeight(const QList<int> &indices, int row) const
{
    if (separators == Separators::Hidden)
        return 0;
    const auto &panel = panels.at(indices.at(row));
    const int title = pageTitleHeight(panel);
    const auto &section = panel.section;
    if (!section.isEmpty() && (row == 0 || section != panels.at(indices.at(row - 1)).section))
        return headingHeight + title;
    // A form heading already draws its own horizontal rules.
    if (headings || !panel.savedTitle.isNull())
        return title;
    return title + (row > 0 && separators == Separators::All ? dividerHeight : 0);
}

void Stack::paintHeader(QPainter &painter, int index, int height) const
{
    const auto &panel = panels.at(index);
    // Filtering can turn a divider into a group heading. Only reuse the
    // saved strip if the same page still needs the same kind of header.
    const auto saved = savedBands.constFind(panel.id);
    if (saved != savedBands.constEnd() && saved->height() == height) {
        painter.drawImage(0, 0, *saved);
        return;
    }
    if (separateTitles && (headings || !panel.savedTitle.isNull())) {
        const int h = pageTitleHeight(panel);
        height -= h;
        if (panel.savedTitle.isNull())
            headings->paint(painter, panel.title, width, height);
        else
            painter.drawImage(0, height, panel.savedTitle);
    } else if (separateTitles) {
        height -= titleHeight;
        painter.save();
        auto font = qApp->font();
        font.setPixelSize(10);
        font.setWeight(QFont::Normal);
        painter.setFont(font);
        painter.setPen(qApp->palette().color(QPalette::WindowText));
        painter.setOpacity(0.24);
        const auto text = painter.fontMetrics().elidedText(panel.title, Qt::ElideRight, width - 36);
        painter.drawText(QRect(18, height, width - 36, titleHeight), Qt::AlignVCenter | Qt::AlignLeft, text);
        painter.restore();
    }
    if (height == dividerHeight) {
        auto ink = qApp->palette().color(QPalette::WindowText);
        ink.setAlphaF(0.18);
        painter.fillRect(18, dividerHeight / 2, width - 36, 1, ink);
        return;
    }
    if (height != headingHeight)
        return;
    const auto &section = panel.section;
    painter.save();
    auto font = qApp->font();
    font.setPixelSize(12);
    font.setWeight(QFont::DemiBold);
    painter.setFont(font);
    painter.setPen(qApp->palette().color(QPalette::WindowText));
    painter.setOpacity(0.65);
    const auto text = painter.fontMetrics().elidedText(section, Qt::ElideRight, width - 48);
    painter.drawText(QRect(18, 0, width - 36, headingHeight), Qt::AlignVCenter | Qt::AlignLeft, text);
    const int start = 30 + painter.fontMetrics().horizontalAdvance(text);
    painter.setOpacity(0.18);
    painter.drawLine(start, headingHeight / 2, width - 18, headingHeight / 2);
    painter.restore();
}

void Stack::paintPanel(QPainter &painter, int index) const
{
    const auto &p = panels[index];
    painter.save();
    if (p.image.isNull()) {
        painter.fillRect(0, 0, width, panelHeight(index), qApp->palette().window());
        painter.setPen(qApp->palette().windowText().color());
        if (!p.failure.isEmpty())
            painter.drawText(0, 0, width, panelHeight(index), Qt::AlignCenter, p.title + u"\n"_s + p.failure);
    } else {
        painter.drawImage(0, 0, p.image);
    }
    painter.restore();
}

bool Stack::save(const QString &path, const QList<int> &indices, QString &error) const
{
    int total = 0;
    for (int row = 0; row < indices.size(); ++row)
        total += headerHeight(indices, row) + panelHeight(indices.at(row));
    QImage canvas(width, total, QImage::Format_RGB32);
    if (canvas.isNull()) {
        error = u"Cannot allocate the full image."_s;
        return false;
    }
    QWidget backdrop;
    backdrop.resize(canvas.size());
    backdrop.ensurePolished();
    canvas.fill(backdrop.palette().color(QPalette::Window));
    int top = 0;
    QJsonArray rows;
    for (int row = 0; row < indices.size(); ++row) {
        const int i = indices.at(row);
        const auto &p = panels[i];
        const int header = headerHeight(indices, row);
        const int h = panelHeight(i);
        const int bandHeight = header + h;
        // Qt's raster painter can clip coordinates above 32767. Give each
        // panel a local origin directly on its destination scanlines.
        QImage band(canvas.scanLine(top), width, bandHeight, canvas.bytesPerLine(), canvas.format());
        QPainter painter(&band);
        if (backdrop.testAttribute(Qt::WA_StyledBackground)) {
            // Draw the same portion of a single window under every layer.
            QStyleOption option;
            option.initFrom(&backdrop);
            option.rect = QRect(0, top, width, bandHeight);
            painter.save();
            painter.translate(0, -top);
            backdrop.style()->drawPrimitive(QStyle::PE_Widget, &option, &painter, &backdrop);
            painter.restore();
        }
        if (header) {
            paintHeader(painter, i, header);
            painter.translate(0, header);
        }
        // Saved PNGs have no widget geometry. Redraw sensitive panels from
        // scratch even if an imported file claims they are already masked.
        const bool mask = maskPage(p.id);
        if (mask && !p.maskedByWorker)
            painter.drawImage(0, 0, maskedPanel(QSize(width, h)));
        else
            paintPanel(painter, i);
        rows.append(QJsonObject { { u"id"_s, p.id }, { u"title"_s, p.title }, { u"icon"_s, p.icon }, { u"category"_s, p.category },
            { u"formTitle"_s, header && (headings || !p.savedTitle.isNull()) ? pageTitleHeight(p) : 0 },
            { u"section"_s, p.section }, { u"layout"_s, p.kind }, { u"height"_s, h }, { u"header"_s, header },
            { u"masked"_s, mask }, { u"failure"_s, p.failure } });
        top += bandHeight;
    }
    if (separateTitles)
        canvas.setText(u"KCMStackTitles"_s, u"separate"_s);
    if (separators != Separators::HeadingsOnly)
        canvas.setText(u"KCMStackSeparators"_s, separators == Separators::All ? u"on"_s : u"off"_s);
    canvas.setText(u"KCMStack"_s, QString::fromLatin1(QJsonDocument(rows).toJson(QJsonDocument::Compact).toBase64()));
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || !file.setPermissions(QFile::ReadOwner | QFile::WriteOwner)) {
        error = file.errorString();
        return false;
    }
    QImageWriter writer(&file, "PNG");
    if (!writer.write(canvas)) {
        error = writer.errorString();
        return false;
    }
    if (file.commit())
        return true;
    error = file.errorString();
    return false;
}

bool Stack::open(const QString &path)
{
    // A complete desktop inventory often exceeds Qt's default 256 MiB limit.
    const int limit = QImageReader::allocationLimit();
    QImageReader::setAllocationLimit(1536);
    QImageReader reader(path, "PNG");
    const auto image = reader.read();
    QImageReader::setAllocationLimit(limit);
    if (image.isNull())
        return false;
    const auto data = QByteArray::fromBase64(image.text(u"KCMStack"_s).toLatin1());
    const auto rows = QJsonDocument::fromJson(data).array();
    int top = 0;
    width = image.width();
    // Captures predating the toggle have headings but no inter-page lines.
    separateTitles = image.text(u"KCMStackTitles"_s) == u"separate";
    const auto mode = image.text(u"KCMStackSeparators"_s);
    separators = mode == u"on" ? Separators::All : mode == u"off" ? Separators::Hidden : Separators::HeadingsOnly;
    for (const auto &row : rows) {
        auto obj = row.toObject();
        const int h = obj.value(u"height"_s).toInt();
        // Earlier exports included a separate 34 px metadata strip per page.
        const int bar = obj.value(u"header"_s).toInt(34);
        if (bar < 0 || h <= 0 || h > image.height() - top - bar)
            return false;
        Panel p;
        p.id = obj.value(u"id"_s).toString();
        p.title = obj.value(u"title"_s).toString();
        p.icon = obj.value(u"icon"_s).toString();
        p.category = obj.value(u"category"_s).toString();
        p.section = obj.value(u"section"_s).toString();
        const int title = obj.value(u"formTitle"_s).toInt();
        if (title > 0 && title <= bar) {
            p.savedTitle = image.copy(0, top + bar - title, width, title);
        } else if (bar > 0 && bar <= headingHeight + titleHeight) {
            savedBands.insert(p.id, image.copy(0, top, width, bar));
        }
        p.kind = obj.value(u"layout"_s).toString();
        p.failure = obj.value(u"failure"_s).toString();
        if (!p.failure.isEmpty())
            ++failed;
        p.image = image.copy(0, top + bar, width, h);
        panels.append(p);
        top += bar + h;
    }
    completed = panels.size();
    return !panels.isEmpty() && top == image.height();
}
