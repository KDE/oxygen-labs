// SPDX-License-Identifier: GPL-2.0-or-later
#include "widgetform.h"
#include <KLocalizedString>
#include <QAbstractButton>
#include <QAbstractSpinBox>
#include <QBoxLayout>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QEvent>
#include <QFile>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QGraphicsOpacityEffect>
#include <QLabel>
#include <QLineEdit>
#include <QLinearGradient>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QRadioButton>
#include <QSlider>
#include <QStackedWidget>
#include <QStyle>
#include <QTabBar>
#include <QTabWidget>
#include <QTextLayout>
#include <QTimer>
#include <QWidget>

#include <algorithm>

using namespace Qt::StringLiterals;

QFont sectionFont(QFont font, const QObject *metrics)
{
    const auto scale = metrics->property("sectionFontScale").toReal();
    if (font.pointSizeF() > 0)
        font.setPointSizeF(font.pointSizeF() * scale);
    else if (font.pixelSize() > 0)
        font.setPixelSize(qRound(font.pixelSize() * scale));
    font.setWeight(static_cast<QFont::Weight>(metrics->property("sectionFontWeight").toInt()));
    return font;
}

namespace {
// Match EtchedSeparator.qml on native forms without embedding a Quick
// scene for each heading. Let Qt fill the edges from palette brushes.
QWidget *sectionRule(QWidget *page, const QObject *metrics)
{
    auto *rule = new QWidget(page);
    const bool etched = metrics->property("etchedSectionLine").toBool();
    rule->setFixedHeight(etched ? 2 : 1);
    auto *edges = new QVBoxLayout(rule);
    edges->setContentsMargins(0, 0, 0, 0);
    edges->setSpacing(0);
    const auto addEdge = [&](QPalette::ColorRole role, qreal opacity) {
        auto *edge = new QWidget(rule);
        edge->setFixedHeight(1);
        auto palette = page->palette();
        auto ink = palette.color(etched ? QPalette::Active : QPalette::Current, role);
        ink.setAlphaF(opacity);
        if (etched) {
            const bool rtl = page->isRightToLeft();
            QLinearGradient fade(rtl ? 1 : 0, 0, rtl ? 0 : 1, 0);
            fade.setCoordinateMode(QGradient::ObjectBoundingMode);
            fade.setColorAt(0.65, ink);
            ink.setAlpha(0);
            fade.setColorAt(1, ink);
            palette.setBrush(QPalette::Window, fade);
        } else {
            palette.setColor(QPalette::Window, ink);
        }
        edge->setPalette(palette);
        edge->setAutoFillBackground(true);
        edges->addWidget(edge);
    };
    if (etched) {
        addEdge(QPalette::Shadow, 0.25);
        addEdge(QPalette::Light, 0.65);
    } else {
        addEdge(QPalette::WindowText, 0.10);
    }
    return rule;
}

// Read the same width-dependent metrics as SettingsForm.qml. Account for
// group boxes, tabs and nested layouts when positioning the native fields.
class WidgetForm final : public QObject
{
public:
    WidgetForm(QWidget *page, QObject *metrics, const QString &id, const QString &iconName)
        : QObject(page)
        , page(page)
        , metrics(metrics)
        , choices(id == u"kcm_netpref" || id == u"kcm_proxy")
        , tabs(id == u"kcm_kwallet5")
        , audio(id == u"kcm_audiocd")
        , cddb(id == u"kcm_cddb")
        , mixed(cddb || id == u"kcm_spellchecking" || id == u"kcm_recentFiles"
            || id == u"kcm_kwinscreenedges" || id == u"kcm_kwinscreenedges_x11")
        , tabPage(audio || cddb || id == u"kcm_kwinoptions_x11")
    {
        metrics->setParent(this);
        if (tabPage)
            page->setProperty("oxygenFormTab", true);
        const auto addHeading = [this, page](QVBoxLayout *box, int index, QWidget *content, const QString &title) {
            auto *row = new QHBoxLayout;
            auto *caption = new QLabel(title);
            caption->setTextFormat(Qt::PlainText);
            caption->setWordWrap(true);
            caption->setFont(sectionFont(page->font(), this->metrics));
            row->addWidget(caption);
            auto *rule = sectionRule(page, this->metrics);
            // Align the bottom edge with the last baseline.
            auto *line = new QVBoxLayout;
            line->setContentsMargins(0, 0, 0, qMax(0, caption->fontMetrics().descent() - 1));
            line->addWidget(rule, 0, Qt::AlignBottom);
            row->addLayout(line, 1);
            box->insertLayout(index, row);
            headings.append({content, row, caption, rule});
        };
        if (id == u"kcm_kgamma" && !prepareGammaForm())
            return; // Unsupported graphics hardware has only a message.

        // Treat non-interactive flat group titles as section headings.
        // Leave checkable and framed groups under the native style's control.
        for (auto *group : page->findChildren<QGroupBox *>()) {
            auto *box = qobject_cast<QVBoxLayout *>(group->parentWidget()->layout());
            if (!box || box->indexOf(group) < 0 || !group->isFlat() || group->isCheckable() || group->title().isEmpty())
                continue;
            if (audio || mixed)
                group->installEventFilter(this);
            else if (tabPage)
                prepareActionRows(group);
            addHeading(box, box->indexOf(group), group, KLocalizedString::removeAcceleratorMarker(group->title()));
            group->setAccessibleName(group->title());
            group->setTitle({});
            if (mixed)
                group->setContentsMargins(0, 0, 0, 0);
            if (choices && group->layout()) {
                // The module centres these controls within the group.
                group->layout()->setAlignment(Qt::AlignLeft | Qt::AlignTop);
                for (auto *item : group->findChildren<QCheckBox *>())
                    group->layout()->setAlignment(item, Qt::AlignLeft);
            }
        }
        // Measure the native size hint only once. The selected value should
        // never cause an entire row to change size.
        const int small = metrics->property("smallWidth").toInt();
        const int medium = metrics->property("mediumWidth").toInt();
        const int large = metrics->property("largeWidth").toInt();
        for (auto *spin : page->findChildren<QAbstractSpinBox *>()) {
            const int hint = spin->sizeHint().width();
            spin->setFixedWidth(hint <= small ? small : medium);
        }
        for (auto *editor : page->findChildren<QLineEdit *>()) {
            if (mixed)
                continue;
            if (!qobject_cast<QAbstractSpinBox *>(editor->parentWidget()) && !qobject_cast<QComboBox *>(editor->parentWidget()))
                editor->setMaximumWidth(qMin(large, editor->maximumWidth()));
        }
        for (auto *combo : page->findChildren<QComboBox *>()) {
            const bool pictureSelector = testPictures && combo->parentWidget() == page;
            combo->setFixedWidth(!tabPage && !pictureSelector && combo->sizeHint().width() <= small ? small : medium);
        }

        // A selector with an adjacent action can yield space to the button.
        for (auto *row : page->findChildren<QHBoxLayout *>()) {
            if (row->count() != 2)
                continue;
            auto *combo = qobject_cast<QComboBox *>(row->itemAt(0)->widget());
            auto *button = qobject_cast<QAbstractButton *>(row->itemAt(1)->widget());
            if (!combo || !button)
                continue;
            row->setSpacing(metrics->property("fieldGap").toInt());
            if (tabPage && !cddb) {
                helpSelector = combo;
                helpButton = button;
                continue;
            }
            combo->setMinimumWidth(0);
            combo->setMaximumWidth(medium);
            combo->setMinimumContentsLength(8);
            combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            combo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            button->setFixedWidth(qMax(small, button->sizeHint().width()));
        }
        if (tabs) {
            // The wide tab's minimum width includes both columns and the
            // heading margins. Let the stack shrink the page first so its
            // resize event can switch the form to a single column.
            if (metrics->property("stackPreview").toBool()) {
                auto policy = page->sizePolicy();
                policy.setHorizontalPolicy(QSizePolicy::Ignored);
                page->setSizePolicy(policy);
            }
            // A manually hidden tab bar still contributes to the widget's
            // size hint. Let Qt omit it when there is only one tab.
            if (auto *book = page->findChild<QTabWidget *>(); book && book->count() == 1 && book->tabBar()->isHidden())
                book->setTabBarAutoHide(true);
            // The first native line precedes the existing Close Behavior heading.
            if (auto *line = page->findChild<QWidget *>(u"kseparator"_s))
                line->hide();
            auto *footer = page->findChild<QWidget *>(u"kseparator2"_s);
            auto *launch = page->findChild<QWidget *>(u"_launch"_s);
            auto *outer = footer ? qobject_cast<QVBoxLayout *>(footer->parentWidget()->layout()) : nullptr;
            auto *bar = page->findChild<QHBoxLayout *>(u"launchButtonBar"_s);
            if (launch && outer && outer->indexOf(footer) >= 0 && bar && bar->count() == 2
                && bar->itemAt(0)->spacerItem() && bar->indexOf(launch) == 1) {
                addHeading(outer, outer->indexOf(footer), launch, i18nc("@title:group", "Wallet tools"));
                footer->hide();
                // Use the existing leading spacer for the form indent. Spare
                // height belongs below the action, not above its heading.
                launch->setMinimumWidth(medium);
                bar->setContentsMargins(0, 0, 0, 0);
                bar->setSpacing(0);
                bar->addStretch(1);
                standaloneRows.append(bar);
                outer->addStretch(1);
            }

            // The enable switch sits above the form on the first tab.
            auto *check = page->findChild<QCheckBox *>(u"_enabled"_s);
            auto *box = check ? qobject_cast<QVBoxLayout *>(check->parentWidget()->layout()) : nullptr;
            if (box && box->indexOf(check) == 0) {
                box->removeWidget(check);
                auto *row = new QHBoxLayout;
                row->setSpacing(0);
                row->addSpacing(0);
                row->addWidget(check, 0, Qt::AlignLeft);
                row->addStretch(1);
                box->insertLayout(0, row);
                standaloneRows.append(row);
                // The outer form already spaces the next section.
                box->setContentsMargins(-1, -1, -1, 0);
                const int last = box->count() - 1;
                if (auto *bottom = box->itemAt(last)->spacerItem()) {
                    bottom->changeSize(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);
                    box->setStretch(last, 1);
                }
            }
        }
        // The proxy grid mixes radio buttons with expandable forms. Reserve
        // the label column for those forms and inset only the button rows.
        if (id == u"kcm_proxy") {
            if (auto *grid = qobject_cast<QGridLayout *>(page->layout())) {
                for (int i = grid->count() - 1; i >= 0; --i) {
                    auto *item = grid->itemAt(i);
                    auto *line = qobject_cast<QHBoxLayout *>(item->layout());
                    if (qobject_cast<QRadioButton *>(item->widget())) {
                        int row, column, rows, columns;
                        grid->getItemPosition(i, &row, &column, &rows, &columns);
                        line = new QHBoxLayout;
                        line->addItem(grid->takeAt(i));
                        grid->addLayout(line, row, column, rows, columns);
                    } else if (!line || !line->count() || !qobject_cast<QRadioButton *>(line->itemAt(0)->widget())) {
                        continue;
                    }
                    // Some options already have a row for a help button.
                    line->insertSpacing(0, 0);
                    standaloneRows.append(line);
                }
                for (auto *box : page->findChildren<QGroupBox *>(Qt::FindDirectChildrenOnly))
                    box->installEventFilter(this);
            }
        }
        // Only adapted forms need an opening section. Keep an existing
        // first group title and skip over any leading layout spacers.
        auto *outer = page->layout();
        int first = 0;
        while (first < outer->count() && outer->itemAt(first)->spacerItem())
            ++first;
        const bool startsWithHeading = std::any_of(headings.cbegin(), headings.cend(), [&](const auto &heading) {
            return first < outer->count() && outer->itemAt(first)->layout() == heading.row;
        });
        if (first < outer->count() && !startsWithHeading && !tabs && !testPictures) {
            QString title = i18nc("@title:group", "General");
            if (id == u"kcm_proxy")
                title = i18nc("@title:group", "Configuration");
            else if (id == u"kcm_recentFiles")
                title = i18nc("@title:group", "History");
            else if (id == u"kcm_spellchecking")
                title = i18nc("@title:group", "Language");
            if (auto *box = qobject_cast<QVBoxLayout *>(outer)) {
                addHeading(box, first, page, title);
            } else if (!outer->menuBar()) {
                // Use the layout's reserved top slot without renumbering
                // rows in a native grid or form.
                auto *header = new QWidget(page);
                auto *box = new QVBoxLayout(header);
                box->setContentsMargins(0, metrics->property("columnGap").toInt(), 0, 0);
                addHeading(box, 0, page, title);
                outer->setMenuBar(header);
            }
        }
        if (QCoreApplication::applicationName() != u"oxygen-kcm-stack") {
            if (tabPage) {
                // Keep the tab strip pinned. Balance only the controls inside
                // each tab, reusing its existing trailing stretch.
                auto *box = qobject_cast<QVBoxLayout *>(page->layout());
                if (box && box->count() && box->itemAt(box->count() - 1)->spacerItem()) {
                    box->setStretch(box->count() - 1, 2);
                    box->insertStretch(0, 1);
                }
            } else if (choices) {
                // The native proxy grid reserves a fixed height at the end.
                auto *layout = page->layout();
                for (int i = 0; i < layout->count(); ++i) {
                    auto *spacer = layout->itemAt(i)->spacerItem();
                    if (spacer && spacer->expandingDirections().testFlag(Qt::Vertical)) {
                        spacer->changeSize(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);
                    }
                }
            }
        }
        // This label stays out of the layout and never changes the scroll range.
        if (!iconName.isEmpty()) {
            const auto pixmap = QIcon::fromTheme(iconName).pixmap(QSize(256, 256), 1.0);
            if (!pixmap.isNull()) {
                artwork = new QLabel(page);
                artwork->setAttribute(Qt::WA_TransparentForMouseEvents);
                artwork->setScaledContents(true);
                originalArtwork = pixmap;
                artworkFade = new QGraphicsOpacityEffect(artwork);
                artwork->setGraphicsEffect(artworkFade);
                artwork->lower();
                artwork->hide();
            }
        }
        settle.setSingleShot(true);
        connect(&settle, &QTimer::timeout, this, &WidgetForm::alignRows);
        page->installEventFilter(this);
        refresh();
    }

    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched != page) {
            // Encoder mode switches show and hide entire settings groups.
            if (event->type() == QEvent::Show || event->type() == QEvent::Hide || event->type() == QEvent::EnabledChange)
                settle.start(0);
            return false;
        }
        if (artwork && event->type() == QEvent::LayoutRequest && !settle.isActive())
            positionArtwork();
        if (event->type() == QEvent::Resize || event->type() == QEvent::Show)
            refresh();
        return false;
    }

private:
    // KGamma supplies an unlabelled picture stack between a horizontal
    // selector and four existing GammaCtrl rows. Preserve the controls,
    // their buddies and the connections that change the displayed picture.
    bool prepareGammaForm()
    {
        auto *box = qobject_cast<QVBoxLayout *>(page->layout());
        if (!box || box->count() != 5)
            return false;
        auto *selector = qobject_cast<QHBoxLayout *>(box->itemAt(0)->layout());
        auto *pictures = qobject_cast<QStackedWidget *>(box->itemAt(1)->widget());
        auto *line = qobject_cast<QFrame *>(box->itemAt(2)->widget());
        auto *form = qobject_cast<QFormLayout *>(box->itemAt(3)->layout());
        auto *options = box->itemAt(4)->widget();
        auto *row = options ? qobject_cast<QHBoxLayout *>(options->layout()) : nullptr;
        if (!selector || selector->count() < 2 || !pictures || !line || line->frameShape() != QFrame::HLine
            || !form || !row || row->count() != 3)
            return false;
        auto *label = qobject_cast<QLabel *>(selector->itemAt(0)->widget());
        auto *choice = qobject_cast<QComboBox *>(selector->itemAt(1)->widget());
        auto *system = qobject_cast<QCheckBox *>(row->itemAt(0)->widget());
        auto *sync = qobject_cast<QCheckBox *>(row->itemAt(1)->widget());
        auto *screen = qobject_cast<QComboBox *>(row->itemAt(2)->widget());
        if (!label || !choice || !system || !sync || !screen)
            return false;
        for (int i = 0; i < pictures->count(); ++i) {
            auto *pic = qobject_cast<QLabel *>(pictures->widget(i));
            if (!pic)
                return false;
            originals.append(pic->pixmap());
        }
        for (int i = 0; i < form->rowCount(); ++i) {
            auto *item = form->itemAt(i, QFormLayout::FieldRole);
            if (auto *channel = item ? item->widget() : nullptr) {
                if (!channel->layout() || !channel->findChild<QSlider *>() || !channel->findChild<QLabel *>())
                    return false;
                channels.append(channel);
            }
        }
        if (channels.size() != 4)
            return false;

        testPictures = pictures;
        delete selector;
        box->removeWidget(pictures);
        auto *test = new QFormLayout;
        test->addRow(label, choice);
        test->setWidget(1, QFormLayout::FieldRole, pictures);
        box->insertLayout(0, test);
        for (int i = 0; i < pictures->count(); ++i) {
            auto *pic = qobject_cast<QLabel *>(pictures->widget(i));
            pic->setMinimumSize(0, 0);
            pic->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
            pic->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        }

        // Reuse the normal flat-group heading and the shared field widths.
        delete line;
        box->removeItem(form);
        for (int i = form->count() - 1; i >= 0; --i) {
            if (form->itemAt(i)->spacerItem())
                delete form->takeAt(i);
        }
        auto *group = new QGroupBox(i18nc("@title:group", "Gamma correction"), page);
        group->setFlat(true);
        group->setLayout(form);
        box->insertWidget(1, group);
        delete row;
        auto *footer = new QFormLayout(options);
        footer->setWidget(0, QFormLayout::FieldRole, system);
        auto *screens = new QHBoxLayout;
        sync->setMinimumWidth(metrics->property("smallWidth").toInt());
        screens->addWidget(sync);
        screens->addWidget(screen);
        screens->setSpacing(metrics->property("fieldGap").toInt());
        screens->setAlignment(Qt::AlignLeft);
        footer->setLayout(1, QFormLayout::FieldRole, screens);
        box->addStretch(1);
        return true;
    }

    void sizeGammaRows(int space)
    {
        const int small = metrics->property("smallWidth").toInt();
        const int medium = metrics->property("mediumWidth").toInt();
        const int gap = metrics->property("fieldGap").toInt();
        for (auto *channel : std::as_const(channels)) {
            channel->layout()->setContentsMargins(0, 0, 0, 0);
            channel->layout()->setSpacing(gap);
            channel->setFixedWidth(qMin(space, medium + gap + small));
            auto *value = channel->findChild<QLabel *>();
            value->setFixedWidth(small);
            value->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        }
        // Never stretch a calibration target. Keep the original pixels
        // whenever they fit and always shrink from the original pixmap.
        if (testPictures->maximumWidth() == space || !space)
            return;
        int height = 0;
        for (int i = 0; i < originals.size(); ++i) {
            const auto &source = originals.at(i);
            if (source.isNull())
                continue;
            const auto pix = source.deviceIndependentSize().width() > space
                ? source.scaledToWidth(qRound(space * source.devicePixelRatio())) : source;
            qobject_cast<QLabel *>(testPictures->widget(i))->setPixmap(pix);
            height = qMax(height, qCeil(pix.deviceIndependentSize().height()));
        }
        testPictures->setFixedSize(space, height);
    }

    // The titlebar matrix and modifier shortcuts are regular form rows
    // displayed in nested, independently centred layouts by the X11 KCM.
    // Reuse the original widgets, buddies, models and setting connections.
    void prepareActionRows(QGroupBox *group)
    {
        auto *box = qobject_cast<QHBoxLayout *>(group->layout());
        if (!box || box->count() != 3)
            return;
        const int gap = metrics->property("fieldGap").toInt();
        if (auto *grid = qobject_cast<QGridLayout *>(box->itemAt(1)->layout())) {
            if (grid->columnCount() != 3 || grid->rowCount() != 5)
                return;
            const auto cell = [grid](int row, int column) -> QWidget * {
                auto *item = grid->itemAtPosition(row, column);
                return item ? item->widget() : nullptr;
            };
            for (int row = 0; row < 4; ++row) {
                if ((row && !cell(row, 0)) || !cell(row, 1) || !cell(row, 2))
                    return;
            }
            auto *check = qobject_cast<QCheckBox *>(cell(4, 1));
            if (!check)
                return;
            auto *form = new QFormLayout;
            for (int row = 0; row < 4; ++row) {
                if (row)
                    form->setWidget(row, QFormLayout::LabelRole, cell(row, 0));
                auto *pair = new QHBoxLayout;
                pair->setSpacing(gap);
                for (int column : {1, 2}) {
                    auto *widget = cell(row, column);
                    if (auto *label = qobject_cast<QLabel *>(widget))
                        label->setAlignment(Qt::AlignCenter);
                    pair->addWidget(widget);
                }
                pairs.append(pair);
                form->setLayout(row, QFormLayout::FieldRole, pair);
            }
            form->setWidget(4, QFormLayout::FieldRole, check);
            frameOption = check;
            frameText = check->text();
            delete box;
            group->setLayout(form);
            return;
        }

        auto *keyForm = qobject_cast<QFormLayout *>(box->itemAt(0)->layout());
        auto *plus = qobject_cast<QLabel *>(box->itemAt(1)->widget());
        auto *actions = qobject_cast<QFormLayout *>(box->itemAt(2)->layout());
        if (!keyForm || keyForm->rowCount() != 1 || !plus || !actions || !actions->rowCount())
            return;
        for (int row = 0; row < actions->rowCount(); ++row) {
            auto *label = actions->itemAt(row, QFormLayout::LabelRole);
            auto *field = actions->itemAt(row, QFormLayout::FieldRole);
            if (!label || !qobject_cast<QLabel *>(label->widget()) || !field || !qobject_cast<QComboBox *>(field->widget()))
                return;
        }
        auto *key = group->findChild<QComboBox *>(u"kcfg_CommandAllKey"_s);
        if (!key)
            return;
        plus->hide();
        box->removeItem(keyForm);
        while (actions->rowCount()) {
            auto row = actions->takeRow(0);
            auto *label = qobject_cast<QLabel *>(row.labelItem->widget());
            const auto update = [label, text = label->text()](const QString &modifier) {
                label->setText(i18nc("@label:listbox keyboard modifier and mouse action", "%1 + %2", modifier, text));
            };
            connect(key, &QComboBox::currentTextChanged, label, update);
            update(key->currentText());
            keyForm->addRow(label, row.fieldItem->widget());
            delete row.labelItem;
            delete row.fieldItem;
        }
        delete box;
        group->setLayout(keyForm);
        actionSelectors = page->findChildren<QComboBox *>();
    }

    void wrapButton(QAbstractButton *button, const QString &caption, int space)
    {
        const int gap = metrics->property("fieldGap").toInt();
        // QCheckBox does not wrap its caption automatically.
        const int decoration = button->style()->pixelMetric(QStyle::PM_IndicatorWidth)
            + button->style()->pixelMetric(QStyle::PM_CheckBoxLabelSpacing) + gap;
        QTextLayout text(caption, button->font());
        QStringList lines;
        text.beginLayout();
        for (auto line = text.createLine(); line.isValid(); line = text.createLine()) {
            line.setLineWidth(qMax(1, space - decoration));
            lines << caption.mid(line.textStart(), line.textLength()).trimmed();
        }
        text.endLayout();
        button->setText(lines.join(u'\n'));
    }

    void sizeAudioRows(int space, int gap)
    {
        const int medium = metrics->property("mediumWidth").toInt();
        const int small = metrics->property("smallWidth").toInt();
        for (auto *form : page->findChildren<QFormLayout *>()) {
            for (int i = 0; i < form->rowCount(); ++i) {
                auto *field = form->itemAt(i, QFormLayout::FieldRole);
                if (auto *key = field ? qobject_cast<QGridLayout *>(field->layout()) : nullptr) {
                    auto *first = key->itemAtPosition(0, 0);
                    if (auto *slider = first ? qobject_cast<QSlider *>(first->widget()) : nullptr) {
                        slider->setFixedWidth(space);
                        key->setVerticalSpacing(gap);
                        continue;
                    }
                    key->setColumnMinimumWidth(0, small);
                    key->setHorizontalSpacing(metrics->property("columnGap").toInt());
                    key->setVerticalSpacing(gap);
                }
                auto *row = field ? qobject_cast<QHBoxLayout *>(field->layout()) : nullptr;
                if (!row || row->count() != 2)
                    continue;
                auto *first = row->itemAt(0)->widget();
                auto *second = row->itemAt(1)->widget();
                if ((!qobject_cast<QAbstractButton *>(first) && !qobject_cast<QSlider *>(first))
                    || (!qobject_cast<QComboBox *>(second) && !qobject_cast<QAbstractSpinBox *>(second)))
                    continue;
                row->setSpacing(gap);
                row->setAlignment(Qt::AlignLeft);
                const int width = qBound(small, space - medium - gap, medium);
                if (auto *combo = qobject_cast<QComboBox *>(second))
                    combo->setFixedWidth(width);
                const int lead = qMax(0, qMin(medium, space - gap - second->maximumWidth()));
                if (auto *button = qobject_cast<QAbstractButton *>(first)) {
                    if (!button->property("oxygenCaption").isValid())
                        button->setProperty("oxygenCaption", button->text());
                    wrapButton(button, button->property("oxygenCaption").toString(), lead);
                }
                first->setFixedWidth(lead);
            }
        }
    }

    void sizeActionRows(int space)
    {
        const int gap = metrics->property("fieldGap").toInt();
        if (space <= gap)
            return;
        const int first = (space - gap) / 2;
        for (auto *pair : std::as_const(pairs)) {
            pair->itemAt(0)->widget()->setFixedWidth(first);
            pair->itemAt(1)->widget()->setFixedWidth(space - gap - first);
        }
        if (frameOption)
            wrapButton(frameOption, frameText, space);
        const int preferred = metrics->property("mediumWidth").toInt() + gap + metrics->property("smallWidth").toInt();
        for (auto *selector : std::as_const(actionSelectors)) {
            const int extra = selector == helpSelector && !helpButton->isHidden() ? helpButton->sizeHint().width() + gap : 0;
            selector->setFixedWidth(qBound(0, space - extra, preferred));
        }
    }

    void refresh()
    {
        metrics->setProperty("pageWidth", page->width());
        const int edge = metrics->property("inset").toInt();
        const int start = edge + metrics->property("controlOffset").toInt();
        const int gap = metrics->property("columnGap").toInt();
        const int spacing = metrics->property("rowGap").toInt();
        auto *outer = page->layout();
        if (mixed) {
            outer->setContentsMargins(edge, gap, edge, gap);
            outer->setSpacing(spacing);
            const int space = metrics->property("fieldSpace").toInt();
            const int medium = metrics->property("mediumWidth").toInt();
            const int wide = metrics->property("threeColumns").toInt();
            for (auto *form : page->findChildren<QFormLayout *>()) {
                for (int i = 0; i < form->rowCount(); ++i) {
                    auto *cell = form->itemAt(i, QFormLayout::FieldRole);
                    if (!cell)
                        continue;
                    auto *w = cell->widget();
                    if (auto *check = qobject_cast<QCheckBox *>(w); check && !check->text().isEmpty()) {
                        if (!check->property("oxygenCaption").isValid())
                            check->setProperty("oxygenCaption", check->text());
                        wrapButton(check, check->property("oxygenCaption").toString(), space);
                        check->setMaximumWidth(space);
                    } else if (qobject_cast<QLineEdit *>(w)) {
                        w->setFixedWidth(qMin(wide, space));
                    } else if (qobject_cast<QComboBox *>(w)) {
                        w->setFixedWidth(qMin(medium, space));
                    } else if (auto *pair = qobject_cast<QHBoxLayout *>(cell->layout()); pair && pair->count() == 2) {
                        pair->setSpacing(metrics->property("fieldGap").toInt());
                        const int freeWidth = space - pair->itemAt(1)->sizeHint().width() - pair->spacing();
                        auto *first = pair->itemAt(0)->widget();
                        if (auto *combo = qobject_cast<QComboBox *>(first)) {
                            combo->setFixedWidth(qBound(0, freeWidth, medium));
                        } else if (auto *spin = qobject_cast<QAbstractSpinBox *>(first)) {
                            // History durations need the medium field, even when
                            // the adjacent menu has to move to a second line.
                            spin->setFixedWidth(qMin(space, medium));
                            pair->setAlignment(Qt::AlignLeft);
                            pair->setDirection(freeWidth < medium ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
                        }
                    }
                }
            }
            settle.start(0);
            return;
        }
        if (tabPage || testPictures) {
            // Align from the tab's own origin. Its QFormLayout may itself
            // be the top-level layout, so don't inset that layout twice.
            if (!qobject_cast<QFormLayout *>(outer)) {
                const int pad = headings.isEmpty() ? 0 : gap;
                outer->setContentsMargins(0, pad, 0, pad);
                outer->setSpacing(spacing);
            }
            const int space = metrics->property("fieldSpace").toInt();
            if (testPictures)
                sizeGammaRows(space);
            else if (audio)
                sizeAudioRows(space, metrics->property("fieldGap").toInt());
            else
                sizeActionRows(space);
            settle.start(0);
            return;
        }
        const int frame = tabs ? 0 : edge;
        const int end = page->width() - start - metrics->property("fieldSpace").toInt();
        // Account for the native flat frame even when labels stack above the fields.
        int left = frame;
        if (choices && standaloneRows.isEmpty())
            left = headings.isEmpty() ? start : qMax(0, edge - headings.first().group->contentsMargins().left());
        outer->setContentsMargins(left, gap, choices ? end : frame, gap);
        outer->setSpacing(spacing);
        settle.start(0);
    }

    bool boxHasContentBefore(QHBoxLayout *row) const
    {
        auto *box = row->parentWidget()->layout();
        for (int i = 0; i < box->count(); ++i) {
            if (!box->itemAt(i)->spacerItem())
                return box->itemAt(i)->layout() != row;
        }
        return false;
    }

    void alignRows()
    {
        const int start = metrics->property("inset").toInt() + metrics->property("controlOffset").toInt();
        const int gap = metrics->property("columnGap").toInt();
        const int spacing = metrics->property("rowGap").toInt();
        // Force pending layout requests before measuring nested tab and group
        // offsets. Reading an invalidated layout returns an empty rectangle.
        page->layout()->activate();
        for (auto *rowLayout : std::as_const(standaloneRows)) {
            rowLayout->parentWidget()->layout()->activate();
            const int x = rowLayout->parentWidget()->mapTo(page, rowLayout->geometry().topLeft()).x();
            rowLayout->itemAt(0)->spacerItem()->changeSize(qMax(0, start - x), 0, QSizePolicy::Fixed, QSizePolicy::Fixed);
            rowLayout->invalidate();
        }
        const bool narrow = metrics->property("stacked").toBool();
        const int labelWidth = metrics->property("labelWidth").toInt();
        const int labelArea = metrics->property("labelArea").toInt();
        const int space = metrics->property("fieldSpace").toInt();
        const int maxTitle = metrics->property("maximumHeadingWidth").toInt();
        for (const auto &[group, row, caption, rule] : std::as_const(headings)) {
            auto *parent = row->parentWidget();
            parent->layout()->activate();
            const auto area = parent->layout()->contentsRect();
            const int origin = parent->mapTo(page, area.topLeft()).x();
            const int advance = qCeil(QFontMetricsF(caption->font()).horizontalAdvance(caption->text()));
            const int textWidth = narrow ? qMin(space, advance + 1) : qBound(labelArea, advance, maxTitle);
            caption->setFixedWidth(textWidth);
            caption->setAlignment(Qt::AlignBottom | (narrow ? Qt::AlignLeft : Qt::AlignRight));
            caption->setEnabled(group->isEnabled());
            caption->setVisible(!group->isHidden());
            rule->setVisible(!group->isHidden() && (!narrow || space - textWidth - gap >= metrics->property("unit").toInt()));
            row->setSpacing(gap);
            int above = 0;
            if (!group->isHidden()) {
                if (!caption->text().isEmpty())
                    above = metrics->property("sectionTopPadding").toInt();
                if ((tabPage || testPictures || mixed) && boxHasContentBefore(row))
                    above += qMax(0, metrics->property("sectionGap").toInt() - spacing);
            }
            row->setContentsMargins(qMax(0, start - origin - (narrow ? 0 : labelArea + gap)), above,
                qMax(0, origin + area.width() - start - space), 0);
            if (choices && group != page && group->layout())
                group->layout()->setContentsMargins(qMax(0, start - origin - group->contentsMargins().left()), 0, 0, 0);
        }
        for (auto *form : page->findChildren<QFormLayout *>()) {
            if (!form->parentWidget()->isVisibleTo(page) || !form->rowCount())
                continue;
            form->parentWidget()->layout()->activate();
            const int origin = form->parentWidget()->mapTo(page, form->geometry().topLeft()).x();
            // Changing label widths invalidates the layout's geometry.
            const int right = qMax(0, origin + form->geometry().width() - start - space);
            bool labelled = false;
            for (int row = 0; row < form->rowCount(); ++row) {
                if (tabPage) {
                    auto *field = form->itemAt(row, QFormLayout::FieldRole);
                    if (auto *note = field ? qobject_cast<QLabel *>(field->widget()) : nullptr) {
                        note->setWordWrap(true);
                        if (audio)
                            note->setFixedWidth(space);
                        else
                            note->setMaximumWidth(space);
                    }
                }
                auto *item = form->itemAt(row, QFormLayout::LabelRole);
                auto *label = item ? qobject_cast<QLabel *>(item->widget()) : nullptr;
                if (!label)
                    continue;
                labelled = true;
                label->setWordWrap(true);
                label->setAlignment(Qt::AlignVCenter | (narrow ? Qt::AlignLeft : Qt::AlignRight));
                if (narrow) {
                    label->setMinimumWidth(0);
                    label->setMaximumWidth(QWIDGETSIZE_MAX);
                } else {
                    label->setFixedWidth(labelWidth);
                }
            }
            const int labelSpace = labelled && !narrow ? labelWidth + gap : 0;
            const int pad = tabPage && headings.isEmpty() ? gap : 0;
            form->setContentsMargins(qMax(0, start - origin - labelSpace), pad, right, pad);
            form->setFormAlignment(Qt::AlignTop | Qt::AlignLeft);
            form->setLabelAlignment(Qt::AlignVCenter | (narrow ? Qt::AlignLeft : Qt::AlignRight));
            form->setRowWrapPolicy(narrow ? QFormLayout::WrapAllRows : QFormLayout::DontWrapRows);
            form->setHorizontalSpacing(labelled ? gap : 0);
            form->setVerticalSpacing(spacing);
        }
        if (artwork)
            positionArtwork();
    }

    void positionArtwork()
    {
        const int side = std::min({256, page->width(), page->height()});
        artwork->setVisible(side >= 96);
        if (side < 96)
            return;
        page->layout()->activate();
        const QRect corner(page->isRightToLeft() ? 0 : page->width() - side, page->height() - side, side, side);
        artwork->setGeometry(corner);
        bool soften = false;
        for (auto *child : page->findChildren<QWidget *>()) {
            if (child == artwork || !child->isVisibleTo(page) || (child->layout() && !child->autoFillBackground()))
                continue;
            if (corner.intersects(QRect(child->mapTo(page, QPoint()), child->size()))) {
                soften = true;
                break;
            }
        }
        // Filter once per icon. The label scales the result back to the same
        // footprint without affecting the sharpness of the controls above it.
        if (soften && softArtwork.isNull())
            softArtwork = originalArtwork.scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        const auto &pixmap = soften ? softArtwork : originalArtwork;
        if (artwork->pixmap().cacheKey() != pixmap.cacheKey())
            artwork->setPixmap(pixmap);
        artworkFade->setOpacity(soften ? 0.10 : 0.20);
    }

    QLabel *artwork = nullptr;
    QGraphicsOpacityEffect *artworkFade = nullptr;
    QPixmap originalArtwork;
    QPixmap softArtwork;
    QStackedWidget *testPictures = nullptr;
    QList<QPixmap> originals;
    QList<QWidget *> channels;
    QTimer settle;
    QWidget *page;
    QObject *metrics;
    const bool choices;
    const bool tabs;
    const bool audio;
    const bool cddb;
    const bool mixed;
    const bool tabPage;
    struct Heading {
        QWidget *group;
        QHBoxLayout *row;
        QLabel *caption;
        QWidget *rule;
    };
    QList<Heading> headings;
    QList<QHBoxLayout *> pairs;
    QList<QComboBox *> actionSelectors;
    QComboBox *helpSelector = nullptr;
    QAbstractButton *helpButton = nullptr;
    QCheckBox *frameOption = nullptr;
    QString frameText;
    QList<QHBoxLayout *> standaloneRows;
};
}

void attachWidgetForm(QWidget *page, QQmlEngine *engine, const QString &id, const QString &iconName)
{
    QFile modules(u":/oxygen/forms/widgets.txt"_s);
    if (!page->layout() || !modules.open(QIODevice::ReadOnly) || !modules.readAll().split('\n').contains(id.toUtf8()))
        return;
    QQmlComponent component(engine, QUrl(u"qrc:/oxygen/forms/FormMetrics.qml"_s));
    const auto attach = [&](QWidget *target) {
        if (auto *metrics = component.create())
            new WidgetForm(target, metrics, id, iconName);
        else
            qWarning() << component.errors();
    };
    if (id == u"kcm_kwinoptions_x11" || id == u"kcm_audiocd" || id == u"kcm_cddb") {
        if (auto *book = page->findChild<QTabWidget *>()) {
            for (int i = 0; i < book->count(); ++i) {
                auto *tab = book->widget(i);
                if (tab->layout() && (id != u"kcm_audiocd" || prepareAudioForm(tab))
                    && (id != u"kcm_cddb" || prepareCddbForm(tab)))
                    attach(tab);
            }
        }
        return;
    }
    if (id == u"kcm_recentFiles" || id == u"kcm_spellchecking" || id == u"kcm_kwinscreenedges" || id == u"kcm_kwinscreenedges_x11") {
        if (auto *content = preparePanelForm(page, id)) {
            page->setProperty("oxygenFormPanel", true);
            attach(content);
        }
        return;
    }
    attach(page);
}
