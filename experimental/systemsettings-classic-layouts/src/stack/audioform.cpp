// SPDX-License-Identifier: GPL-2.0-or-later
#include "widgetform.h"
#include <KLocalizedString>
#include <QBoxLayout>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>

using namespace Qt::StringLiterals;

namespace {
// Change only the layouts. Keep each widget in the group that owns its
// settings, validation, enabled state and connections to the encoder.
QFormLayout *formFor(QWidget *owner)
{
    delete owner->layout();
    auto *form = new QFormLayout(owner);
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    return form;
}

void field(QFormLayout *form, QWidget *widget)
{
    if (widget)
        form->setWidget(form->rowCount(), QFormLayout::FieldRole, widget);
}

void pair(QFormLayout *form, QWidget *first, QWidget *second)
{
    if (!first || !second) {
        field(form, first ? first : second);
        return;
    }
    auto *row = new QHBoxLayout;
    row->addWidget(first);
    row->addWidget(second);
    form->setLayout(form->rowCount(), QFormLayout::FieldRole, row);
}

// The three naming sections each have a template editor and a two-column
// key to the supported macros. Keep that key as a table inside the field.
void namingSection(QWidget *owner, QWidget *editor, QWidget *hint)
{
    auto *layout = owner->layout();
    auto *key = layout ? layout->findChild<QGridLayout *>(Qt::FindDirectChildrenOnly) : nullptr;
    if (!key || key->columnCount() != 2 || !editor || !hint)
        return;
    layout->removeItem(key);
    key->setColumnStretch(1, 1);
    auto *form = formFor(owner);
    form->addRow(i18nc("@label:textbox file or album name pattern", "Template:"), editor);
    field(form, hint);
    form->setLayout(form->rowCount(), QFormLayout::FieldRole, key);
}

void bitrateRows(QGroupBox *group)
{
    auto *grid = qobject_cast<QGridLayout *>(group->layout());
    if (!grid)
        return;
    const auto at = [grid](int row, int column) -> QWidget * {
        auto *item = grid->itemAtPosition(row, column);
        return item ? item->widget() : nullptr;
    };
    QList<std::pair<QWidget *, QWidget *>> rows;
    for (int i = 0; i < grid->rowCount(); ++i) {
        auto *first = at(i, 1);
        auto *second = at(i, 2);
        if (first)
            rows.emplaceBack(first, second == first ? nullptr : second);
    }
    if (rows.isEmpty())
        return;
    auto *form = formFor(group);
    for (const auto &[first, second] : rows)
        pair(form, first, second);
}

// Follow the new row order, including controls that a mode switch
// can enable later. Leave composite controls' internal focus chains alone.
void orderFields(QLayout *layout, QWidget *&previous)
{
    for (int i = 0; i < layout->count(); ++i) {
        auto *item = layout->itemAt(i);
        if (auto *child = item->layout()) {
            orderFields(child, previous);
        } else if (auto *w = item->widget()) {
            if (w->focusPolicy() != Qt::NoFocus) {
                if (previous)
                    QWidget::setTabOrder(previous, w);
                previous = w;
            } else if (w->layout()) {
                orderFields(w->layout(), previous);
            }
        }
    }
}
}

// The plugin supplies the encoder pages at runtime. Only adapt the known
// layouts, leaving any additional encoder plugins alone.
bool prepareAudioForm(QWidget *page)
{
    const auto name = page->objectName();
    const auto widget = [page](const QString &id) { return page->findChild<QWidget *>(id); };
    const auto group = [page](const QString &id) { return page->findChild<QGroupBox *>(id); };
    const auto sections = [page](std::initializer_list<QWidget *> groups) {
        delete page->layout();
        auto *box = new QVBoxLayout(page);
        for (auto *g : groups)
            box->addWidget(g);
    };

    if (name == u"tabGeneral") {
        auto *priority = widget(u"encoderPriority"_s);
        auto *level = widget(u"niceLevel"_s);
        auto *box = group(u"encoderPriorityGroupBox"_s);
        if (!priority || !priority->layout() || !level || !box)
            return false;
        priority->setMinimumWidth(0);
        priority->layout()->setContentsMargins(0, 0, 0, 0);
        level->setMinimumWidth(0);
        field(formFor(box), priority);
    } else if (name == u"tabNames") {
        auto *file = group(u"fileNameGroupBox"_s);
        auto *album = group(u"albumNameGroupBox"_s);
        auto *location = group(u"fileLocationGroupBox"_s);
        auto *replacement = group(u"groupBox2"_s);
        auto *detail = widget(u"fileLocationVerticalWidget"_s);
        auto *locationBox = location ? qobject_cast<QVBoxLayout *>(location->layout()) : nullptr;
        auto *check = widget(u"fileLocationCheckBox"_s);
        if (!file || !album || !locationBox || !detail || !check || !replacement)
            return false;
        for (auto id : {u"kseparator"_s, u"kseparator_2"_s, u"line1"_s}) {
            if (auto *separator = widget(id))
                separator->hide();
        }
        sections({file, album, location, replacement});
        namingSection(file, widget(u"fileNameLineEdit"_s), widget(u"textLabel1_2"_s));
        namingSection(album, widget(u"albumNameLineEdit"_s), widget(u"fileNameLabel_2"_s));
        namingSection(detail, widget(u"fileLocationLineEdit"_s), widget(u"fileNameLabel_3"_s));
        // Preserve the original enable connection to the whole detail area.
        locationBox->setContentsMargins(0, 0, 0, 0);
        auto *toggle = new QFormLayout;
        locationBox->insertLayout(0, toggle);
        field(toggle, check);

        auto *form = formFor(replacement);
        field(form, widget(u"textLabel1"_s));
        form->addRow(widget(u"textLabel2_2"_s), widget(u"kcfg_replaceInput"_s));
        form->addRow(widget(u"textLabel3_2"_s), widget(u"kcfg_replaceOutput"_s));
        field(form, widget(u"exampleLabel"_s));
        form->addRow(widget(u"inputlabel"_s), widget(u"example"_s));
        form->addRow(widget(u"outputLabel"_s), widget(u"exampleOutput"_s));
    } else if (name == u"EncoderFLACConfig") {
        auto *level = group(u"groupBox"_s);
        auto *slider = widget(u"horizontalSlider"_s);
        auto *value = widget(u"kcfg_flac_compression_level"_s);
        if (!level || !slider || !value)
            return false;
        level->setTitle(i18nc("@title:group", "FLAC Compression Level"));
        pair(formFor(level), slider, value);
    } else if (name == u"EncoderLameConfig") {
        auto *method = group(u"buttonGroup1"_s);
        auto *options = group(u"GroupBox1_2"_s);
        auto *filters = group(u"GroupBox83_2"_s);
        auto *constant = group(u"cbr_settings"_s);
        auto *variable = group(u"vbr_settings"_s);
        auto *methodForm = method ? qobject_cast<QFormLayout *>(method->layout()) : nullptr;
        if (!methodForm || !options || !filters || !constant || !variable)
            return false;
        if (auto *separator = widget(u"kseparator"_s))
            separator->hide();
        sections({method, constant, variable, filters, options});
        // Use the same slider and endpoint arrangement as Encoder Priority.
        auto *quality = widget(u"qualityLabel"_s);
        auto *slider = widget(u"kcfg_quality"_s);
        auto *low = widget(u"TextLabel3_2"_s);
        auto *high = widget(u"TextLabel2_2"_s);
        if (quality && slider && low && high && methodForm->indexOf(quality) >= 0) {
            auto previous = methodForm->takeRow(quality);
            delete previous.labelItem;
            delete previous.fieldItem;
            auto *scale = new QGridLayout;
            scale->addWidget(slider, 0, 0, 1, 2);
            scale->addWidget(low, 1, 0, Qt::AlignLeft);
            scale->addWidget(high, 1, 1, Qt::AlignRight);
            methodForm->addRow(quality, scale);
        }
        formFor(constant)->addRow(widget(u"TextLabel4_2"_s), widget(u"kcfg_cbr_bitrate"_s));
        bitrateRows(variable);
        auto *filterForm = formFor(filters);
        pair(filterForm, widget(u"kcfg_enable_lowpass"_s), widget(u"kcfg_lowfilterfreq"_s));
        pair(filterForm, widget(u"kcfg_set_lpf_width"_s), widget(u"kcfg_lowfilterwidth"_s));
        pair(filterForm, widget(u"kcfg_enable_highpass"_s), widget(u"kcfg_highfilterfreq"_s));
        pair(filterForm, widget(u"kcfg_set_hpf_width"_s), widget(u"kcfg_highfilterwidth"_s));
        auto *optionForm = formFor(options);
        for (auto id : {u"kcfg_copyright"_s, u"kcfg_original"_s, u"kcfg_iso"_s, u"kcfg_crc"_s, u"kcfg_id3_tag"_s})
            field(optionForm, widget(id));
    } else if (name == u"EncoderVorbisConfig") {
        auto *bitrate = group(u"vorbis_bitrate_settings"_s);
        auto *options = group(u"GroupBox193"_s);
        auto *comments = widget(u"kcfg_vorbis_comments"_s);
        if (!bitrate || !options || !comments)
            return false;
        bitrateRows(bitrate);
        field(formFor(options), comments);
    } else if (name == u"EncoderOpusConfig") {
        auto *bitrate = group(u"opus_bitrate_settings"_s);
        auto *complexity = group(u"opus_complexity_settings"_s);
        auto *options = group(u"fileOptions"_s);
        auto *slider = widget(u"complexitySlider"_s);
        auto *value = widget(u"kcfg_opus_complexity"_s);
        auto *comments = widget(u"kcfg_opus_comments"_s);
        if (!bitrate || !complexity || !options || !slider || !value || !comments)
            return false;
        bitrateRows(bitrate);
        pair(formFor(complexity), slider, value);
        field(formFor(options), comments);
    } else {
        return false;
    }
    QWidget *previous = nullptr;
    orderFields(page->layout(), previous);
    // Reserve no fixed blank space for the tallest tab. Give any extra
    // height from the preview's minimum-height slider to a trailing stretch.
    if (auto *box = qobject_cast<QVBoxLayout *>(page->layout()); box && box->count()) {
        const int last = box->count() - 1;
        if (auto *spacer = box->itemAt(last)->spacerItem()) {
            spacer->changeSize(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);
            box->setStretch(last, 1);
        } else {
            box->addStretch(1);
        }
    }
    return true;
}
