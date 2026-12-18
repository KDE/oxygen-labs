// SPDX-License-Identifier: GPL-2.0-or-later
#include "guides.h"
#include "privacy.h"
#include "stack.h"
#include <KColorSchemeManager>
#include <KColorSchemeModel>
#include <QAbstractScrollArea>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QPainter>
#include <QProgressDialog>
#include <QScrollBar>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
#include <QStyleFactory>
#include <QTimer>
#include <QToolBar>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

// A module click navigates the stack. Merely passing over the index
// must not start a row animation or move the highlight with the pointer.
class ModuleTree : public QTreeWidget
{
public:
    using QTreeWidget::QTreeWidget;

protected:
    bool viewportEvent(QEvent *event) override
    {
        switch (event->type()) {
        case QEvent::HoverEnter:
        case QEvent::HoverMove:
        case QEvent::HoverLeave:
        case QEvent::ToolTip:
            return true;
        default:
            return QTreeWidget::viewportEvent(event);
        }
    }

    void drawRow(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        auto neutral = option;
        neutral.state &= ~(QStyle::State_MouseOver | QStyle::State_Selected | QStyle::State_HasFocus);
        QTreeWidget::drawRow(painter, neutral, index);
    }
};

// Catch wheel events before a control can use them to change a value.
// Keep popup windows and the sidebar outside the stack's input policy.
class PanelInput final : public QObject
{
public:
    PanelInput(QWidget *viewport, Guides *guides, QTimer &measure)
        : QObject(viewport)
        , viewport(viewport)
        , guides(guides)
        , measure(measure)
    {
        settled.setSingleShot(true);
        connect(&settled, &QTimer::timeout, this, [this] { this->measure.start(0); });
        qApp->installEventFilter(this);
    }

    bool eventFilter(QObject *target, QEvent *event) override
    {
        const auto type = event->type();
        if (type != QEvent::Wheel && type != QEvent::MouseButtonRelease && type != QEvent::KeyRelease)
            return false;
        auto *widget = qobject_cast<QWidget *>(target);
        if (!widget || widget == viewport || widget == guides || !viewport->isAncestorOf(widget) || widget->window() != viewport->window())
            return false;
        if (type != QEvent::Wheel) {
            // Switching a tab or expanding a row changes the required height.
            measure.start(80);
            // Recheck after the transition and any scrollbar reflow.
            settled.start(460);
            return false;
        }
        auto *wheel = static_cast<QWheelEvent *>(event);
        if (wheel->modifiers().testFlag(Qt::AltModifier) || QApplication::activePopupWidget())
            return false;
        QWheelEvent scroll(viewport->mapFromGlobal(wheel->globalPosition()), wheel->globalPosition(),
            wheel->pixelDelta(), wheel->angleDelta(), wheel->buttons(), wheel->modifiers(), wheel->phase(),
            wheel->inverted(), wheel->source(), wheel->pointingDevice());
        QApplication::sendEvent(viewport, &scroll);
        event->accept();
        return true;
    }

private:
    QWidget *viewport;
    Guides *guides;
    QTimer &measure;
    QTimer settled;
};

// Keep the scroll range in pixels. Only visible panels are painted, so even
// the last page of a very tall capture has small local drawing coordinates.
class Strip : public QAbstractScrollArea
{
public:
    explicit Strip(Stack &stack)
        : stack(stack)
        , live(stack.completed == 0)
        , guides(new Guides(viewport()))
    {
        // Let the top-level style paint through the live modules.
        viewport()->setAttribute(Qt::WA_OpaquePaintEvent, !live);
        viewport()->setAutoFillBackground(!live);
        if (live)
            viewport()->setBackgroundRole(QPalette::Window);
        viewport()->setAttribute(Qt::WA_Hover, false);
        loader.setSingleShot(true);
        connect(&loader, &QTimer::timeout, this, [this] { loadNext(); });
        measure.setSingleShot(true);
        connect(&measure, &QTimer::timeout, this, [this] { updateHeights(); });
        if (live)
            new PanelInput(viewport(), guides, measure);
        setFrameShape(QFrame::NoFrame);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
        setFocusPolicy(Qt::StrongFocus);
        verticalScrollBar()->setSingleStep(42);
        horizontalScrollBar()->setSingleStep(42);
        connect(verticalScrollBar(), &QScrollBar::valueChanged, this, [this] { sync(); });
    }

    Stack &stack;
    QList<int> indices;
    qreal zoom = 0;
    const bool live;
    Guides *guides;
    int fixedWidth = 0;
    std::function<void()> widthChanged;
    std::function<void(int)> positionChanged;

    void setInteractive(bool enabled)
    {
        interactive = enabled;
        if (!enabled)
            setFocus();
        guides->setAttribute(Qt::WA_TransparentForMouseEvents, enabled);
        for (auto *host : std::as_const(pages))
            host->setInteractive(enabled);
    }

    void setBackgrounds(bool enabled)
    {
        stack.appearance.backgrounds = enabled;
        for (auto *host : std::as_const(pages))
            host->setBackgrounds(enabled);
        window()->update();
        viewport()->update();
    }

    void changeTheme(const QString &style, const QString &scheme)
    {
        if (style == stack.appearance.style && scheme == stack.appearance.scheme)
            return;
        // Modules can cache both palette brushes and the widget style in
        // their QML engines. Reload them without losing our scroll anchor.
        loader.stop();
        measure.stop();
        loading = true;
        warming.clear();
        qDeleteAll(pages);
        pages.clear();
        stack.appearance.style = style;
        stack.appearance.scheme = scheme;
        applyTheme(stack.appearance);
        stack.loadPageHeadings();
        loading = false;
        arrange();
    }

    void jump(int row)
    {
        if (row >= 0 && row < indices.size())
            verticalScrollBar()->setValue(tops[row]);
        sync();
    }

    void arrange(bool reset = false)
    {
        auto *vertical = verticalScrollBar();
        const int row = current();
        const bool atEnd = !reset && vertical->maximum() > 0 && vertical->value() == vertical->maximum();
        const qreal fraction = row < 0 || reset ? 0 : (vertical->value() - tops[row]) / qreal(tops[row + 1] - tops[row]);
        if (live) {
            const int w = fixedWidth ? fixedWidth : qBound(320, viewport()->width(), 2400);
            if (w != stack.width) {
                stack.width = w;
                // Keep the previous measurements until the new layout settles.
                // Resetting every row here makes the whole stack jump on resize.
                measure.start(120);
            }
            if (widthChanged)
                widthChanged();
        } else {
            scale = zoom > 0 ? zoom : qMax(0.1, qreal(viewport()->width()) / stack.width);
        }
        horizontalScrollBar()->setRange(0, qMax(0, qRound(stack.width * scale) - viewport()->width()));
        horizontalScrollBar()->setPageStep(viewport()->width());
        tops = { 0 };
        for (int r = 0; r < indices.size(); ++r) {
            const int height = stack.headerHeight(indices, r) + stack.panelHeight(indices[r]);
            tops.append(tops.last() + qRound(height * scale));
        }
        vertical->setPageStep(viewport()->height());
        vertical->setRange(0, qMax(0, tops.last() - viewport()->height()));
        int y = row < 0 || reset || row >= indices.size() ? 0 : tops[row] + qRound((tops[row + 1] - tops[row]) * fraction);
        vertical->setValue(atEnd ? vertical->maximum() : y);
        sync();
        viewport()->update();
    }

protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QAbstractScrollArea::resizeEvent(event);
        arrange();
    }
    void scrollContentsBy(int, int) override
    {
        positionPages();
        viewport()->update();
    }
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(viewport());
        // The dark surround belongs only to the saved-image viewer.
        if (!live)
            painter.fillRect(viewport()->rect(), QColor(30, 37, 43));
        if (indices.isEmpty()) {
            painter.setPen(live ? palette().color(QPalette::WindowText) : QColor(Qt::white));
            painter.drawText(viewport()->rect(), Qt::AlignCenter, u"No matching modules"_s);
            return;
        }
        painter.setRenderHint(QPainter::SmoothPixmapTransform, scale != 1.0);
        const int x = qMax(0, (viewport()->width() - qRound(stack.width * scale)) / 2) - horizontalScrollBar()->value();
        const int y = verticalScrollBar()->value();
        for (int r = current(); r >= 0 && r < indices.size() && tops[r] < y + viewport()->height(); ++r) {
            const int i = indices[r];
            const int header = stack.headerHeight(indices, r);
            const bool paintPage = !live || !stack.panels[i].failure.isEmpty();
            if (!header && !paintPage)
                continue;
            painter.save();
            painter.translate(x, tops[r] - y);
            painter.scale(scale, qreal(tops[r + 1] - tops[r]) / (header + stack.panelHeight(i)));
            if (header) {
                // A saved image with separators off has no pixels for this band.
                if (!live)
                    painter.fillRect(0, 0, stack.width, header, palette().window());
                stack.paintHeader(painter, i, header);
                painter.translate(0, header);
            }
            if (paintPage)
                stack.paintPanel(painter, i);
            painter.restore();
        }
    }

private:
    QList<int> tops;
    QHash<int, PanelHost *> pages;
    QTimer loader, measure;
    bool loading = false;
    bool interactive = false;

    // Keep a buffer of native modules, but only draw visible pages. New
    // neighbours get a layout pass off screen before they go into the buffer.
    static constexpr int preload = 10;
    QSet<int> warming;
    void positionPages()
    {
        const int x = qMax(0, (viewport()->width() - qRound(stack.width * scale)) / 2) - horizontalScrollBar()->value();
        const int y = verticalScrollBar()->value();
        guides->place(QRect(x, 0, qRound(stack.width * scale), viewport()->height()), scale);
        if (!live || loading)
            return;
        for (auto it = pages.cbegin(); it != pages.cend(); ++it) {
            const int row = indices.indexOf(it.key());
            const bool inside = row >= 0 && row + 1 < tops.size() && tops[row] < y + viewport()->height() && tops[row + 1] > y;
            auto *host = it.value();
            if (inside || (row >= 0 && warming.contains(it.key()))) {
                if (host->isHidden() && !warming.contains(it.key()) && !measure.isActive())
                    measure.start(120);
                const QRect area(x, tops[row] + stack.headerHeight(indices, row) - y, stack.width, stack.panelHeight(it.key()));
                if (host->geometry() != area)
                    host->setGeometry(area);
                if (host->isHidden())
                    host->show();
            } else if (!host->isHidden()) {
                host->hide();
            }
        }
        // Continuous wheel events must not keep restarting the loader.
        if (!loader.isActive())
            loader.start(24);
    }

    void loadNext()
    {
        if (loading || !live)
            return;
        loading = true;
        const int first = current();
        int last = first;
        const int bottom = verticalScrollBar()->value() + viewport()->height();
        while (last >= 0 && last + 1 < indices.size() && tops[last + 1] < bottom)
            ++last;

        // Discard distant pages in small batches after a large jump.
        int discarded = 0;
        for (int i : pages.keys()) {
            const int row = indices.indexOf(i);
            if (row < 0 || row < first - preload || row > last + preload) {
                warming.remove(i);
                delete pages.take(i);
                if (++discarded == 2)
                    break;
            }
        }

        // Fill holes in the viewport first, then alternate below and above it.
        int next = -1;
        auto consider = [&](int row) {
            if (next < 0 && row >= 0 && row < indices.size() && !pages.contains(indices[row]))
                next = indices[row];
        };
        for (int row = first; row <= last; ++row)
            consider(row);
        for (int offset = 1; first >= 0 && next < 0 && offset <= preload; ++offset) {
            consider(last + offset);
            consider(first - offset);
        }
        if (next >= 0) {
            const QSize initialSize(stack.width, stack.panelHeight(next));
            auto *host = new PanelHost(stack.panels[next].meta, stack.appearance.backgrounds, initialSize, viewport());
            host->setInteractive(interactive);
            pages.insert(next, host);
            warming.insert(next);
            host->stackUnder(guides);
            QTimer::singleShot(180, host, [this, next] {
                warming.remove(next);
                updateHeights(next);
            });
            // Some models publish their rows after the page is already shown.
            QTimer::singleShot(850, host, [this, next] { updateHeights(next); });
        }
        loading = false;
        if (next >= 0 || discarded == 2)
            positionPages();
    }

    void updateHeights(int index = -1)
    {
        if (loading) {
            measure.start(100);
            return;
        }
        // Finishing a preload must not continually resize and repaint unrelated
        // visible KCMs, especially ones with animated content.
        bool changed = false;
        for (auto it = pages.cbegin(); it != pages.cend(); ++it) {
            const int i = it.key();
            if ((index >= 0 && i != index) || it.value()->isHidden() || warming.contains(i))
                continue;
            const int before = stack.panelHeight(i);
            auto &p = stack.panels[i];
            p.kind = it.value()->measure(p.naturalHeight);
            changed |= before != stack.panelHeight(i);
        }
        if (changed)
            arrange();
        else if (index >= 0)
            positionPages();
    }
    qreal scale = 1;
    int current() const
    {
        if (tops.size() < 2)
            return -1;
        return qBound(
            0, int(std::upper_bound(tops.begin(), tops.end(), verticalScrollBar()->value()) - tops.begin()) - 1, int(tops.size()) - 2);
    }
    void sync()
    {
        positionPages();
        const int row = current();
        if (row < 0 || row >= indices.size())
            return;
        auto *bar = verticalScrollBar();
        const bool atEnd = bar->maximum() > 0 && bar->value() == bar->maximum();
        if (positionChanged)
            positionChanged(atEnd ? indices.size() - 1 : row);
    }
};

static void exportStack(QMainWindow &window, Strip &strip)
{
    const QString suggested = u".preview/KCM-Stack-%1.png"_s.arg(strip.stack.width);
    auto path = QFileDialog::getSaveFileName(&window, u"Export stacked modules"_s, suggested, u"PNG images (*.png)"_s);
    if (path.isEmpty())
        return;
    if (!path.endsWith(u".png"_s, Qt::CaseInsensitive))
        path += u".png"_s;
    Stack capture;
    capture.width = strip.stack.width;
    capture.limits = strip.stack.limits;
    capture.appearance = strip.stack.appearance;
    capture.separators = strip.stack.separators;
    capture.separateTitles = strip.stack.separateTitles;
    QList<int> indices;
    for (int i : strip.indices) {
        indices.append(capture.panels.size());
        capture.panels.append(strip.stack.panels[i]);
    }
    if (strip.live) {
        capture.loadPageHeadings();
        const auto bounds = capture.limits.maximum ? u"height %1–%2 px"_s.arg(capture.limits.minimum).arg(capture.limits.maximum)
                                                   : u"minimum height %1 px"_s.arg(capture.limits.minimum);
        QProgressDialog progress(u"Capturing %1 modules at %2 px wide, %3…"_s.arg(indices.size()).arg(capture.width).arg(bounds),
            u"Cancel"_s, 0, indices.size(), &window);
        progress.setWindowTitle(u"Export PNG"_s);
        progress.setAutoClose(false);
        progress.setAutoReset(false);
        capture.changed = [&] {
            progress.setValue(capture.completed);
            if (capture.completed == indices.size())
                progress.accept();
        };
        QTimer::singleShot(0, &capture, &Stack::start);
        if (progress.exec() != QDialog::Accepted)
            return;
    }
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const auto masked = std::count_if(capture.panels.cbegin(), capture.panels.cend(), [](const Panel &p) { return maskPage(p.id); });
    QString error;
    const bool saved = capture.save(path, indices, error);
    QApplication::restoreOverrideCursor();
    if (!saved)
        QMessageBox::warning(&window, u"Could not export PNG"_s, error);
    else if (capture.failed)
        QMessageBox::warning(&window, u"Exported with gaps"_s,
            u"%1 modules could not be captured. Their positions are marked in the PNG."_s.arg(capture.failed));
    else
        window.statusBar()->showMessage(u"Saved %1  ·  %2 pages masked"_s.arg(path).arg(masked), 8000);
}

static void addHeightControls(QToolBar *tools, Strip *strip)
{
    auto &limits = strip->stack.limits;
    auto *group = new QWidget;
    group->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    auto *row = new QHBoxLayout(group);
    row->setContentsMargins(4, 0, 4, 0);
    row->setSpacing(5);
    auto addRange = [row](const QString &name, const QString &hint) {
        auto *label = new QLabel(name);
        auto *slider = new QSlider(Qt::Horizontal);
        auto *pixels = new QSpinBox;
        label->setBuddy(slider);
        slider->setAccessibleName(name);
        slider->setSingleStep(10);
        slider->setPageStep(100);
        slider->setMinimumWidth(55);
        slider->setMaximumWidth(132);
        pixels->setAccessibleName(name + u" in pixels"_s);
        pixels->setSuffix(u" px"_s);
        pixels->setKeyboardTracking(false);
        for (QWidget *widget : QList<QWidget *> { label, slider, pixels }) {
            widget->setToolTip(hint);
            row->addWidget(widget);
        }
        return std::pair { slider, pixels };
    };
    const auto [low, minimum] = addRange(u"Min height"_s, u"Short pages get at least this much space."_s);
    row->addSpacing(8);
    const auto [high, maximum] = addRange(u"Max height"_s, u"Slide all the way right or type 0 for no limit."_s);
    low->setRange(Stack::floorLow, Stack::floorHigh);
    minimum->setRange(low->minimum(), low->maximum());
    maximum->setRange(0, QWIDGETSIZE_MAX);
    maximum->setSpecialValueText(u"No limit"_s);
    group->setMaximumWidth(group->sizeHint().width() + 120);
    tools->addWidget(group);

    // Keep an unlimited maximum distinct from the numerical end of the slider.
    const auto sync = [=, &limits] {
        const QSignalBlocker a(low), b(minimum), c(high), d(maximum);
        low->setMaximum(limits.maximum ? qMin(Stack::floorHigh, limits.maximum) : Stack::floorHigh);
        minimum->setMaximum(low->maximum());
        low->setValue(limits.minimum);
        minimum->setValue(limits.minimum);
        high->setMinimum(limits.minimum);
        high->setMaximum(qMax(3000, qMax(high->maximum() - 1, limits.maximum)) + 1);
        high->setValue(limits.maximum ? limits.maximum : high->maximum());
        maximum->setValue(limits.maximum);
    };
    sync();
    const auto setMinimum = [=, &limits](int value) {
        limits.minimum = value;
        sync();
        strip->arrange();
    };
    const auto setMaximum = [=, &limits](int value) {
        limits.maximum = value ? qMax(value, limits.minimum) : 0;
        sync();
        strip->arrange();
    };
    QObject::connect(low, &QSlider::valueChanged, strip, setMinimum);
    QObject::connect(minimum, &QSpinBox::valueChanged, strip, setMinimum);
    QObject::connect(high, &QSlider::valueChanged, strip, [=](int value) { setMaximum(value == high->maximum() ? 0 : value); });
    QObject::connect(maximum, &QSpinBox::valueChanged, strip, setMaximum);
}

static void addAppearanceControls(QVBoxLayout *column, Strip *strip)
{
    auto *section = new QGridLayout;
    section->setContentsMargins(5, 3, 5, 5);
    section->setColumnStretch(1, 1);
    auto *heading = new QLabel(u"Preview theme"_s);
    auto font = heading->font();
    font.setBold(true);
    heading->setFont(font);
    section->addWidget(heading, 0, 0, 1, 2);

    const auto combo = [section](int row, const QString &name) {
        auto *label = new QLabel(name);
        auto *box = new QComboBox;
        box->setAccessibleName(name);
        box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        box->setMinimumContentsLength(8);
        label->setBuddy(box);
        section->addWidget(label, row, 0);
        section->addWidget(box, row, 1);
        return box;
    };
    const auto &appearance = strip->stack.appearance;
    auto *style = combo(1, u"Style"_s);
    style->addItem(u"Desktop default"_s, QString());
    auto names = QStyleFactory::keys();
    names.sort(Qt::CaseInsensitive);
    for (const auto &name : names) {
        style->addItem(name, name);
        if (name.compare(appearance.style, Qt::CaseInsensitive) == 0)
            style->setCurrentIndex(style->count() - 1);
    }
    auto *colors = combo(2, u"Colors"_s);
    auto *manager = KColorSchemeManager::instance();
    colors->setModel(manager->model());
    colors->setCurrentIndex(qMax(0, manager->indexForSchemeId(appearance.scheme).row()));

    auto *backgrounds = new QCheckBox(u"Kirigami backgrounds"_s);
    backgrounds->setChecked(appearance.backgrounds);
    backgrounds->setToolTip(u"Show Kirigami view and header backgrounds. Turn off to see the window through them."_s);
    section->addWidget(backgrounds, 3, 0, 1, 2);
    column->addLayout(section);

    const auto apply = [strip, style, colors] {
        strip->changeTheme(style->currentData().toString(), colors->currentData(KColorSchemeModel::IdRole).toString());
    };
    QObject::connect(style, &QComboBox::activated, strip, apply, Qt::QueuedConnection);
    QObject::connect(colors, &QComboBox::activated, strip, apply, Qt::QueuedConnection);
    QObject::connect(backgrounds, &QCheckBox::toggled, strip, &Strip::setBackgrounds);
}

int showStack(Stack &stack, int initialWidth)
{
    QMainWindow window;
    auto *split = new QSplitter(&window);
    auto *sidebar = new QWidget(split);
    auto *column = new QVBoxLayout(sidebar);
    column->setContentsMargins(6, 6, 6, 0);
    auto *search = new QLineEdit(sidebar);
    search->setPlaceholderText(u"Find a module or layout…"_s);
    search->setClearButtonEnabled(true);
    column->addWidget(search);
    auto *layouts = new QComboBox(sidebar);
    layouts->setAccessibleName(u"Layout group"_s);
    layouts->setToolTip(u"Filter the preview and export by template use or layout."_s);
    layouts->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    layouts->setMinimumContentsLength(10);
    layouts->addItem(u"All layouts  ·  %1"_s.arg(stack.panels.size()), QString());
    const QMap<FormFit, QString> fitNames {
        { FormFit::Adapted, u"Adapted forms"_s },
        { FormFit::Page, u"Page candidates"_s },
        { FormFit::Detail, u"Detail candidates"_s },
        { FormFit::Other, u"Other modules"_s },
    };
    QList<FormFit> fits;
    for (const auto &p : std::as_const(stack.panels))
        fits.append(p.formFit());
    // Captures made before the form review can mix candidates and other
    // modules. Keep their jump list in image order without repeated headers.
    const bool grouped = fits.size() > 1 && fits.first() != fits.last() && std::is_sorted(fits.cbegin(), fits.cend());
    constexpr int fitRole = Qt::UserRole + 1;
    for (const auto &[fit, name] : fitNames.asKeyValueRange()) {
        const auto count = fits.count(fit);
        if (count && count < fits.size()) {
            layouts->addItem(u"%1  ·  %2"_s.arg(name).arg(count));
            layouts->setItemData(layouts->count() - 1, int(fit), fitRole);
        }
    }
    if (layouts->count() > 1)
        layouts->insertSeparator(layouts->count());
    for (int first = 0; first < stack.panels.size();) {
        const auto &section = stack.panels.at(first).section;
        int end = first + 1;
        while (end < stack.panels.size() && stack.panels.at(end).section == section)
            ++end;
        if (!section.isEmpty())
            layouts->addItem(u"%1  ·  %2"_s.arg(section).arg(end - first), section);
        first = end;
    }
    layouts->setVisible(layouts->count() > 1);
    column->addWidget(layouts);
    auto *tree = new ModuleTree(sidebar);
    tree->setHeaderHidden(true);
    tree->viewport()->setAttribute(Qt::WA_Hover, false);
    tree->setMouseTracking(false);
    tree->setSelectionMode(QAbstractItemView::NoSelection);
    tree->setFocusPolicy(Qt::TabFocus);
    tree->setRootIsDecorated(false);
    tree->setIconSize(QSize(22, 22));
    tree->setIndentation(10);
    tree->setItemsExpandable(false);
    tree->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    tree->setTextElideMode(Qt::ElideRight);
    column->addWidget(tree);
    auto *strip = new Strip(stack);
    split->addWidget(strip);
    if (strip->live)
        addAppearanceControls(column, strip);
    strip->fixedWidth = initialWidth;
    split->setStretchFactor(1, 1);
    split->setCollapsible(1, false);
    strip->setMinimumWidth(320 + strip->verticalScrollBar()->sizeHint().width());
    split->setHandleWidth(7);
    window.setCentralWidget(split);
    const bool local = !qEnvironmentVariableIsEmpty("OXYGEN_KCM_STACK_RCC");
    const auto liveTitle = local ? u"KCM Stack — Local sources"_s : u"KCM Stack — Live layout preview"_s;
    window.setWindowTitle(strip->live ? liveTitle : u"KCM Stack — Saved capture"_s);
    window.setWindowIcon(QIcon::fromTheme(u"preferences-system"_s));
    auto *tools = window.addToolBar(u"Layout"_s);
    tools->setMovable(false);
    tools->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    auto *index = tools->addAction(QIcon::fromTheme(u"sidebar-show"_s), u"Modules"_s);
    index->setCheckable(true);
    index->setChecked(true);
    index->setShortcut(QKeySequence(Qt::Key_F9));
    QObject::connect(index, &QAction::toggled, sidebar, &QWidget::setVisible);
    tools->addSeparator();
    QAction *interact = nullptr;
    if (strip->live) {
        interact = tools->addAction(u"Interact"_s);
        interact->setCheckable(true);
        interact->setToolTip(u"Use live controls. Some actions take effect immediately. Turn off to edit guides."_s);
        QObject::connect(interact, &QAction::toggled, strip, &Strip::setInteractive);
        auto *fit = new QCheckBox(u"Fit width"_s);
        fit->setChecked(!initialWidth);
        tools->addWidget(fit);
        auto *width = new QSpinBox;
        width->setAccessibleName(u"Panel width in pixels"_s);
        width->setRange(320, 2400);
        width->setSingleStep(1);
        width->setSuffix(u" px"_s);
        width->setKeyboardTracking(false);
        width->setToolTip(u"Type a panel width or drag the sidebar divider in Fit width mode."_s);
        tools->addWidget(width);
        strip->widthChanged = [width, &stack] {
            QSignalBlocker block(width);
            width->setValue(stack.width);
        };
        QObject::connect(fit, &QCheckBox::toggled, strip, [=](bool on) {
            strip->fixedWidth = on ? 0 : width->value();
            strip->arrange();
        });
        QObject::connect(width, &QSpinBox::valueChanged, strip, [=](int value) {
            fit->setChecked(false);
            strip->fixedWidth = value;
            strip->arrange();
        });

        tools->addSeparator();
        addHeightControls(tools, strip);
    } else {
        auto *zoom = new QComboBox;
        zoom->addItems({ u"Fit width"_s, u"100%"_s, u"75%"_s, u"50%"_s, u"33%"_s, u"25%"_s });
        tools->addWidget(zoom);
        QObject::connect(zoom, &QComboBox::currentIndexChanged, strip, [strip](int item) {
            constexpr qreal steps[] = { 0, 1, .75, .50, .33, .25 };
            strip->zoom = steps[item];
            strip->arrange();
        });
    }
    tools->addSeparator();
    auto *separators = tools->addAction(u"Separators"_s);
    separators->setCheckable(true);
    separators->setChecked(stack.separators != Stack::Separators::Hidden);
    separators->setToolTip(u"Show page names, group headings and lines between pages in the preview and exported PNG."_s);
    QObject::connect(separators, &QAction::toggled, strip, [strip](bool on) {
        strip->stack.separators = on ? Stack::Separators::All : Stack::Separators::Hidden;
        strip->arrange();
    });
    strip->guides->addTools(tools);
    if (!strip->live) {
        auto *space = new QWidget;
        space->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        tools->addWidget(space);
    }
    auto *save = tools->addAction(QIcon::fromTheme(u"document-save-as"_s), u"Export PNG…"_s);
    save->setToolTip(u"Save matching modules without guides. Potentially personal pages are masked automatically."_s);
    save->setShortcut(QKeySequence::Save);
    QObject::connect(save, &QAction::triggered, &window, [&] { exportStack(window, *strip); });

    auto *position = new QLabel;
    window.statusBar()->addPermanentWidget(position);
    window.statusBar()->setSizeGripEnabled(false);
    auto *description = new QLabel(
        strip->live ? u"Live preview  ·  Drag the divider to test layouts"_s : u"Saved capture  ·  %1 px wide"_s.arg(stack.width));
    window.statusBar()->addWidget(description);
    if (interact) {
        QObject::connect(interact, &QAction::toggled, description, [description](bool on) {
            description->setText(on ? u"Live controls · Some actions take effect immediately · Alt+wheel scrolls inside a page"_s
                                    : u"Preview · Drag guides to align fields · Turn on Interact to test controls"_s);
        });
        interact->setChecked(local);
    }
    strip->positionChanged = [&](int row) {
        const int i = strip->indices.at(row);
        if (position->toolTip() != stack.panels[i].id)
            position->setToolTip(stack.panels[i].id);
        const auto count = u"%1 / %2"_s.arg(row + 1).arg(strip->indices.size());
        position->setText(maskPage(stack.panels[i].id) ? u"Masked on export  ·  "_s + count : count);
    };
    auto filter = [&] {
        QSignalBlocker block(tree);
        tree->clear();
        strip->indices.clear();
        const auto query = search->text().trimmed();
        const auto section = layouts->currentData().toString();
        const auto selectedFit = layouts->currentData(fitRole);
        QTreeWidgetItem *heading = nullptr;
        for (int i = 0; i < stack.panels.size(); ++i) {
            const auto &p = stack.panels.at(i);
            const auto fit = fits.at(i);
            if (selectedFit.isValid() && selectedFit.toInt() != int(fit))
                continue;
            if (!section.isEmpty() && section != p.section)
                continue;
            if (!query.isEmpty()
                && !(p.title + u' ' + p.id + u' ' + p.section + u' ' + p.category + u' ' + (strip->live ? QString() : p.kind))
                    .contains(query, Qt::CaseInsensitive))
                continue;
            if (grouped && layouts->currentIndex() == 0
                && (strip->indices.isEmpty() || fits.at(strip->indices.last()) != fit)) {
                auto *band = new QTreeWidgetItem(tree, { fitNames.value(fit) });
                band->setData(0, Qt::UserRole, strip->indices.size());
                band->setFlags(Qt::ItemIsEnabled);
                auto font = tree->font();
                font.setCapitalization(QFont::AllUppercase);
                font.setWeight(QFont::DemiBold);
                band->setFont(0, font);
                auto tint = tree->palette().text().color();
                tint.setAlphaF(.06);
                band->setBackground(0, tint);
                band->setSizeHint(0, QSize(0, 32));
                heading = nullptr;
            }
            if (!heading || heading->text(0) != p.heading()) {
                heading = new QTreeWidgetItem(tree, { p.heading() });
                heading->setData(0, Qt::UserRole, strip->indices.size());
                heading->setFlags(Qt::ItemIsEnabled);
                auto font = heading->font(0);
                font.setBold(true);
                heading->setFont(0, font);
                heading->setSizeHint(0, QSize(0, 32));
                heading->setExpanded(true);
            }
            auto *item = new QTreeWidgetItem(heading, { p.title });
            item->setIcon(0, QIcon::fromTheme(p.icon));
            item->setData(0, Qt::AccessibleDescriptionRole, p.id);
            item->setSizeHint(0, QSize(0, 29));
            item->setData(0, Qt::UserRole, strip->indices.size());
            strip->indices.append(i);
        }
        save->setEnabled(!strip->indices.isEmpty());
        position->setText(u"0 / 0"_s);
        strip->arrange(true);
    };
    QObject::connect(search, &QLineEdit::textChanged, &window, filter);
    QObject::connect(layouts, &QComboBox::currentIndexChanged, &window, filter);
    // The index is a jump list. Scrolling the preview never selects or moves a row.
    const auto jump = [strip](QTreeWidgetItem *item) {
        if (item)
            strip->jump(item->data(0, Qt::UserRole).toInt());
    };
    QObject::connect(tree, &QTreeWidget::itemClicked, &window, jump);
    QObject::connect(tree, &QTreeWidget::itemActivated, &window, jump);
    QObject::connect(new QShortcut(QKeySequence::Find, &window), &QShortcut::activated, &window, [=] {
        index->setChecked(true);
        search->setFocus();
        search->selectAll();
    });
    QObject::connect(new QShortcut(QKeySequence::Close, &window), &QShortcut::activated, &window, &QWidget::close);
    window.resize(1145, 890);
    split->setSizes({ 248, 897 });
    filter();
    window.show();
    strip->setFocus();
    int result = qApp->exec();
    strip->positionChanged = { };
    strip->widthChanged = { };
    return result;
}
