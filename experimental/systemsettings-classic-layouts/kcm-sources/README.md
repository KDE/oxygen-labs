# Shared layouts for KDE settings modules

KCM Stack is part of the [Oxygen design experiment](../README.md).
The prototype includes AI-generated code. Use it to test layout ideas
and identify where a shared form breaks down. Some controls are incomplete
or use sample data. The live modules can still change desktop settings.

From the parent directory, run `./kcm-sources/preview --forms` to compare
the adapted modules in one scrolling window. The preview loads the QML
files in this checkout and uses the installed KDE libraries. Try
`./preview --stack --forms` alongside it to compare with the desktop.
**Changes in live controls can affect the real desktop immediately.**

[Review all 118 modules in preview order](FORM-REVIEW.md). The first 44 use the template, followed by 13 page candidates and 22 detail candidates. The remaining 39 are grouped separately. Choose a group in **All layouts**, or run `./kcm-sources/preview --forms --candidates` from the project directory to compare the first 79. Use `--candidates` alone for the 35 prospective modules.

The [source index](INDEX.md) and [15 original layout groups](by-layout/) retain the source snapshot order. Each shortcut leads to a module folder in [src](src/). Files stay in their original project structure so they can be rebuilt. A shared file has a single editable copy.

## Shared form template

[FormMetrics.qml](templates/FormMetrics.qml) defines the same columns for eight layout groups. The 32 QML modules in the original snapshot keep their existing controls and bindings. Simple pages inherit [SettingsForm.qml](templates/SettingsForm.qml) and pass `settingsMetrics: root.formMetrics` into their Kirigami forms. Add an optional section heading to the same form. The 12 Qt Widgets modules in [widgets.txt](templates/widgets.txt) use [the native adapter](../src/stack/widgetform.cpp) to read the same metrics.

In wide windows, the centred content area spans up to 42 grid units. Labels and headings share a right-aligned column 9 grid units wide, with one large spacing before the controls. At content widths below 28 units, all groups place the labels above their fields. Rows can grow to fit the text. [KDE layout guidance](https://develop.kde.org/hig/layout_and_nav/) informed the spacing.

KDE Wallet has two versions of the same form. The [Kirigami layout](src/kwalletmanager/src/kcm/ui/main.qml) uses the QML from the installed KWalletManager 26.12.0 module (`kcm_kwallet`). The plugin supplies the New Wallet dialog. The 26.08 snapshot still uses the Qt Widgets adapter for `kcm_kwallet5`.

### Page artwork

Template pages use the active theme’s 256 × 256 module or group icon in the bottom trailing corner. [FormArtwork.qml](templates/FormArtwork.qml) and the native form adapter keep it at 20% opacity in open space. Where controls share the corner, they soften the icon and reduce its opacity to 10%. Qt Quick software rendering uses the opacity change alone. The icon only shrinks if the page itself is smaller than 256 logical pixels and disappears below 96. It stays outside the layout and does not change scrolling or focus.

[GroupOverview.qml](templates/GroupOverview.qml) builds the group pages with Kirigami and Qt Quick Controls. [GroupSettings.cpp](../src/GroupSettings.cpp) supplies the available settings and keeps edits pending until Apply or Reset.

### Section headings

In QML forms, `formMetrics.sectionLine` supplies the separator after a title. The prototype uses [an etched line](templates/EtchedSeparator.qml) for titled sections under Oxygen. Other styles supply their own Qt Quick Controls menu separator. To override it on one page, set `formMetrics.sectionLine: Kirigami.Separator { weight: Kirigami.Separator.Weight.Light }` on the settings form. The heading sets the width and centres the separator’s implicit height on the last text baseline.

In the local KCM Stack, every module starts with its name in the shared section style. The name uses the same font, label width, top padding and baseline as the sections inside a form. Long names wrap. Narrow layouts put the name on the left. **Separators** hides or restores these page titles together with the layout group names. The controls inside the module and their own section headings stay in place.

The stack draws the name outside the live module so an exported PNG can show it even when the controls are masked. The installed layout comparison keeps its small page labels.

[FormHeading.qml](templates/FormHeading.qml) aligns short titles with the right edge of the labels. Longer titles extend into the separator space before wrapping, leaving at least one grid unit for the line. The line follows the final text baseline and ends at the edge of the field column. Start each template form with a short translated `FormGroup.title` or a section with a `FormData.label`. The native adapter supplies an opening heading when the first controls have no group title. A group without a title still has a centred rule as a fallback. In stacked layouts the title starts at the left margin, and the rule occupies the remaining space. A plain spacer stays empty. This applies to both Kirigami forms and the flat groups in the native adapter. The **Separators** toolbar switch controls the boundaries between pages independently.

### Nested options

On a flat form entry, set `parentOption` to the checkbox or radio button that controls it. Mouse and Touchpad use the parent’s caption inset for a single indent. The style can give its indicator a larger hit area than the space it actually reserves for text. Helper text follows the caption of its own control. For a row inside a FormLayout, use `formMetrics.optionIndent(parentOption)` for the leading layout margin.

### Field widths

[FormMetrics.qml](templates/FormMetrics.qml) defines one small width of six grid units and one gap using Kirigami’s small spacing. Two small fields plus a gap equal one medium field. Two medium fields plus a gap equal one large field. At the current scale the widths are 108, 220 and 444 logical pixels with a 4 px gap. A medium slider and small number field together span 332 px. The field column shrinks to the available space.

[FieldSizing.qml](templates/FieldSizing.qml) applies those sizes automatically in both versions of Kirigami forms. Use ordinary controls, a RowLayout for a pair or a GridLayout for a slider, number field and captions. The template handles the spacing and width hints. Leave full-width section rows for headings and explanatory text. The Qt Widgets adapter reads the same metrics. Run the [field alignment tests](tests/tst_fieldwidths.qml) from this directory with `/usr/lib/qt6/bin/qmltestrunner -input tests`.

For repeated rows with an optional action, set `formMetrics.actionColumns: 3` on the page to align the fields and buttons. Both Animations pages use this setting. The template reserves a single slot for the button even when it is hidden. Remove per-row spacers for that button. The [option layout tests](tests/tst_optionlayout.qml) cover button visibility, resizing and mirrored captions.

Locations and Fonts use the same three-column text field followed by a button at its natural width. Default Applications and the selectors under **Font rendering** use the medium width. For an action beside a field, put the field and button first in a RowLayout. A FocusScope may wrap the row for keyboard navigation. Keep helper loaders out of the layout so they add no gaps. On the native Wallet page, the enable switch and launch button use the same control offset as the form.

### Form tabs

Window Behavior and Power Management put the existing navigation bar in the header of SettingsForm. Each tab uses the page's metrics and reports its own height. A pair of selectors shares the field column. For a longer action name, request `Layout.preferredWidth: root.settingsMetrics.span(3)` on a standalone selector. Advanced Power Settings uses the same page template.

All five tabs in Window Behavior (X11) use the native adapter. Titlebar Actions uses pairs of equal-width fields. Window Actions shows the selected modifier on each shortcut row. Modules with calendars, shortcut grids and file lists keep their current layouts.

[Audio CDs](../src/stack/audioform.cpp) uses the same adapter for General, Names and the FLAC, MP3, Ogg Vorbis and optional Opus encoder tabs. The existing controls keep their connections. The priority and quality sliders share the field column, with captions below the endpoints. Each tab reports its own height as encoder options appear or disappear. The preview minimum still applies. Audio CDs stays masked in exports because its templates may include personal paths.

### Display controls

Display Configuration sizes the page to include the active output and the global settings below it. Gamma and Night Light use a medium slider with a small readout. The test pictures retain their aspect ratio and shrink only when the field is too narrow.

Day-Night Cycle uses sample coordinates (0°, 0°) for automatic location in this preview. A slow location provider can block the GUI thread while the stack preloads neighbouring pages. Manual coordinates, map selection and custom times remain interactive. Display Configuration, Gamma, Night Light and Day-Night Cycle stay masked on export. Both Screen Edges pages keep the monitor diagram above the window tiling and edge settings.

### Forms with lists and device details

[SettingsList.qml](templates/SettingsList.qml) supplies the page metrics to a scrolling list. Use [ListForm](templates/ListForm.qml) for labelled fields in a header or footer. Use [ListHeader](templates/ListHeader.qml) for a title with actions or [ListSection](templates/ListSection.qml) for a section heading. [ListEntry](templates/ListEntry.qml) insets the contents and keeps the whole row clickable. [OptionField](templates/OptionField.qml) places actions on the next line when space runs out. The [resize tests](tests/tst_listforms.qml) cover both a field and a full list row.

Keyboard, Push Services, Virtual Desktops and File Search share these components. About this System, Energy and Game Controller use the same columns for device details. Bluetooth and Thunderbolt keep their device actions in the list and use form columns on detail pages.

The [Qt Widgets adaptations](../src/stack/panelform.cpp) reuse the original controls for the CDDB tabs, both Screen Edges pages, Spell Check and Recent Files. Recent Files keeps the radio buttons in their original settings group and moves the history menu below the duration on narrow pages. The application list can use the full content width.

Use **Interact** to switch tabs and operate live controls. Some actions can change the desktop immediately. Turn it off to drag guides. Exported images use freshly loaded modules on their initial tabs and preserve the privacy masks.

To compare the 44 modules in the same order, run these two commands in separate terminals from the project directory.

```bash
./preview --stack --forms --no-kirigami-backgrounds
./kcm-sources/preview --forms --no-kirigami-backgrounds
```

The [index](INDEX.md) lists the original page components. Display Configuration retains its interactive display arrangement above the same form columns. The file checksums in the [full source snapshot](../BUILD.md#rebuild-the-oxygen-prototype) describe the state before this experiment.

## Try the same forms in Classic System Settings

The standalone app and `./preview` build the local forms by default. Run `./preview kcm_recentFiles` to try a native page or `./preview kcm_keyboard` for QML. Icon, Tree and Sidebar views share the same page loader. Relaunch the preview after editing a layout.

Run `./preview --installed` for a single comparison with installed pages. Configure a separate build with `-DOXYGEN_LOCAL_FORMS=OFF` for a persistent comparison. These choices leave the installed System Settings and the two stack launchers unchanged. Settings are live and Apply saves changes to the desktop.

## Compare a change

Run these commands from `systemsettings-classic-layouts`. Leave the first window open as a reference and launch the second in another terminal.

```bash
./preview --stack --no-kirigami-backgrounds
./kcm-sources/preview --no-kirigami-backgrounds
```

The second window says **KCM Stack — Local sources**. Edit a QML file, save it and relaunch that window. Choose a group in **All layouts** and try the same narrow and wide sizes in both windows. The local launcher takes a fresh snapshot at startup. Exports from that window use the same snapshot and the usual privacy masks. The live preview shows real settings.

## Where a shared change applies

These counts come from the source files. A page can use several shared components.

| Layout code | What to compare |
| --- | --- |
| [SimpleKCM.qml](shared/kcmutils/src/qml/components/SimpleKCM.qml) | Outer margins and header spacing on 30 direct users, plus the shared report template |
| [FormLayout.qml](shared/kirigami/src/layouts/FormLayout.qml) | Label alignment, row spacing and the narrow layout in 35 modules that use FormLayout in their QML |
| [ScrollViewKCM.qml](shared/kcmutils/src/qml/components/ScrollViewKCM.qml) | List boundaries and headers on 22 pages |
| [GridViewKCM.qml](shared/kcmutils/src/qml/components/GridViewKCM.qml) and [GridDelegate.qml](shared/kcmutils/src/qml/components/GridDelegate.qml) | Grid margins on 10 pages, plus item spacing where the delegate is used |
| [AbstractKCM.qml](shared/kcmutils/src/qml/components/AbstractKCM.qml) | Base page layout for lists, grids and 10 direct users |
| [CommandOutputKCM.qml](src/kinfocenter/src/qml/CommandOutputKCM.qml) | The same text report layout on 17 Info Center pages |

The launcher bundles the 90 QML pages and the QML part of Date & Time. It also picks up changes to [20 shared files](baseline/shared-layouts.tsv). Editing shared templates disables the QML cache for this preview to ensure the new files load. Other framework files, including [desktop style controls](shared/qqc2-desktop-style/org.kde.desktop/) and the [Sonnet spelling form](shared/sonnet/src/ui/configui.ui), are reference sources and need their own builds.

## Qt Widgets and C++

The [full source snapshot](../BUILD.md#rebuild-the-oxygen-prototype) supplies the complete package trees for native builds. Run the following in that extracted project. For the 27 Qt Widgets pages, the native part of Date & Time or a C++ change, rebuild the module by ID. The helper uses the matching package source and a private build directory. Package-specific build dependencies may be needed. It never runs an install step.

```bash
./kcm-sources/build-module kcm_netpref
./kcm-sources/preview --no-kirigami-backgrounds
./kcm-sources/build-module --disable kcm_netpref
```

Relaunch the local window after a build or after disabling a module. The local stack and the opted-in classic preview add the local plugin directory to their search paths. Shared libraries and helper programs still come from the installed desktop.

## Starting point

[Module paths](modules.tsv), [29 package versions](packages.tsv) and [four framework versions](shared.tsv) describe the source snapshot. The full snapshot includes the original KDE archives in `baseline/archives/` for offline use. Their SHA-256 digests were checked against KDE. The working sources include the [Oxygen Labs icon configuration patch](baseline/oxygen-icons.patch) adapted to Plasma Workspace 6.8.2 and the [local KWin X11 compatibility patch](baseline/kwin-x11-plasma6.8-globalshortcuts.patch). All [320 embedded module assets](baseline/installed-assets.tsv) matched the installed plugins at setup. Other native sources can differ from distribution builds.

In the extracted source snapshot, run the following from this folder to compare existing files with the starting point. Newly created files are outside the checksum list.

```bash
sha256sum --quiet --check baseline/files.sha256
```

Git tracks the editable layouts, module entry points, shared components,
tests, templates and the changed native sources. Unrelated upstream files
in `src/` and `shared/` are ignored. When adding a new layout there, use
`git add -f` with the exact file path. Build products live under
`.preview/kcm-local/`.
