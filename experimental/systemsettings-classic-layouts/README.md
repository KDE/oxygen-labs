# System Settings (Oxygen Prototype)

This optional KDE application brings **Icon View** and **Classic Tree View**
to Plasma 6. It opens in Icon View the first time. Switch to **Sidebar View**
to compare the same settings in Plasma's current layout. The five sections
of the icon grid follow the [KDE 4.5 overview](https://kde.org/announcements/4/4.5.0/plasma-systemsettings.png).

The prototype runs alongside KDE System Settings and keeps its own layout
and window preferences. **Both applications control the same desktop.**
Some actions, including the network switch, take effect immediately.

![All Settings in Icon View with five groups and quick switch indicators](oxygen-overview.png)

## What this prototype explores

Can people find a common setting without knowing which KDE module owns it?
Open **Colors & Themes** to change the colour scheme, then
select **Colors** in the side list for the full editor. The group title
returns to the quick controls. The grid, tree and sidebar all open the
same real KDE modules (KCMs).

The second experiment is visual consistency. Open **KCM Stack** with
`./kcm-sources/preview --forms`, then resize the window. Across
[43 adapted modules](kcm-sources/FORM-REVIEW.md), compare how labels wrap,
how fields line up and where narrow forms switch to a single column.
The [shared templates](kcm-sources/README.md) cover Qt Quick and Qt Widgets.
The stack is a separate design tool. It stays out of the installed app.

## Install the optional app

For a compatible Plasma 6.8.2 desktop, get the
[x86-64 app](dist/oxygen-systemsettings-prototype-6.8.2-linux-x86_64.tar.gz)
and [checksum](dist/oxygen-systemsettings-prototype-6.8.2-linux-x86_64.tar.gz.sha256).
Follow [Run a packaged copy](#run-a-packaged-copy) to try it or install it.
This build includes the adjusted forms, Backups and Wallpaper.

To build from a Git checkout with the same forms, run these commands
from this directory as your desktop user. The two native plugins are
optional and have [separate build steps](BUILD.md#rebuild-the-oxygen-prototype).

```bash
mkdir -p .preview
touch .preview/use-local-kcms
./prototype install
```

Open **System Settings (Oxygen Prototype)** in the KDE application launcher
or run `~/.local/bin/oxygen-systemsettings-prototype`. The prototype follows
your desktop theme. For an Oxygen preview, close the prototype and start it
with `OXYGEN_PROTOTYPE_STYLE=1 ~/.local/bin/oxygen-systemsettings-prototype`.
Icons and window decorations follow the desktop in either case.

| Command | Effect |
| --- | --- |
| `./prototype run` | Try the app without installing it |
| `./prototype run kcm_updates` | Open Software Update directly |
| `./prototype install` | Install or update this user's copy and menu entry |
| `./prototype package` | Create a binary archive and SHA-256 checksum in `dist/` |
| `./prototype uninstall` | Remove the application, command and launcher, keeping preferences |

The first build from source needs Python 3 and the [build dependencies](BUILD.md#dependencies).
The installer copies the app to `~/.local/lib/oxygen-systemsettings-prototype/`
and adds its launcher under `$XDG_DATA_HOME/applications` (normally
`~/.local/share/applications`). The saved layout lives in
`~/.config/oxygen-systemsettings-prototyperc` by default. You can also remove
the app using `~/.local/lib/oxygen-systemsettings-prototype/prototype uninstall`.

The `.preview/use-local-kcms` marker enables the shared forms for the
prototype and the development preview. The prototype bundles
the current templates and any locally enabled plugins, such as Backups and
Wallpaper. Bundling native modules requires `patchelf`. Reinstall the app to
pick up later edits. Omit the marker in a fresh checkout to use the
installed KDE settings pages.

### Run a packaged copy

The binary archive targets a compatible Linux desktop with the same CPU
architecture, Qt, KDE Frameworks, Plasma and settings modules. It runs
without the source checkout or a compiler. For the x86-64 build, place
the archive and its checksum in the same directory and run the following.

```bash
sha256sum -c oxygen-systemsettings-prototype-6.8.2-linux-x86_64.tar.gz.sha256
tar -xzf oxygen-systemsettings-prototype-6.8.2-linux-x86_64.tar.gz
cd oxygen-systemsettings-prototype-6.8.2-linux-x86_64
./prototype run
```

Run `./prototype install` there to keep a copy in the application launcher.
The [full source archive](dist/oxygen-systemsettings-prototype-6.8.2-source.tar.zst)
and its [checksum](dist/oxygen-systemsettings-prototype-6.8.2-source.tar.zst.sha256)
include the KDE sources used for this build. See the [rebuild instructions](BUILD.md#rebuild-the-oxygen-prototype).
Git LFS stores both archives. If your checkout contains small pointer
files, run `git lfs pull` with the Oxygen Labs remote, or download the
archives from the links above.

## Explore the layouts

These screenshots show the installed prototype with the Oxygen style,
colours, icons and window decoration.

Use the menu beside Search in Icon View or Sidebar View to switch layouts.
On an open Icon View page, the menu stays beside **All Settings** and the
module title shares the same row. Classic Tree View keeps **Configure**.

### Icon View

Each section holds up to seven icons. Open a group to see frequently used
controls. **Text & Fonts** lets you change general, fixed-width and menu
fonts. **Default Applications** lets you choose a browser, email client,
file manager and PDF reader. Available controls depend on installed modules
and hardware.

Choose a row in the side list to open the full settings page. The group
title stays visible as you scroll. Select it to return to the group's
common settings. **All Settings** or **Alt+Home** returns to the grid.

| Group overview | Individual settings page |
| --- | --- |
| [![Colors & Themes overview](oxygen-group.png)](oxygen-group.png) | [![Colors with the same side list and full-width action bar](oxygen-colors.png)](oxygen-colors.png) |

When you change pages, the current page slides away immediately. The next
page appears as soon as the slide ends if the controls are ready. Slower
pages show a Kirigami loading message with a spinner on styles without a
visible progress track. Only loads of a second or more use a crossfade.

The [optional Backups module](BUILD.md#optional-backups-module) checks
for bup and rsync in parallel. It scans a plan's folders only while
**Sources** is open. Returning to **All Settings** leaves any pending disk
or network reads in the background.

### Search and quick switches

Press **Ctrl+F** to search and **Enter** to open a matching page in either
classic layout. Icon View prioritises exact page names over keywords.
With up to 12 matching pages, smaller icons slide out beside their parent.
Other icons fade and move aside so the row keeps its height. If a row
fills up, the parent still opens its full group. Broader searches leave
the grid unchanged.

![Searching for font reveals Fonts and Font Management beside Text & Fonts](oxygen-search.png)

The dots under **Bluetooth**, **Wi-Fi & Internet**, **Sound** and
**Thunderbolt** use the accent colour when active and grey when off or
unavailable. Hover over the icon or label to reveal a switch. Click the
icon or label to open its settings. The switches immediately change
Bluetooth power, networking, default output mute or Thunderbolt
authorisation. **Switching off networking disconnects both wired and Wi-Fi
connections.**

### Classic Tree View

Expand a branch to select a page while keeping the tree open.

![Classic Tree View with Text & Fonts expanded and the Fonts page open](oxygen-tree.png)

### Sidebar View

Plasma's sidebar uses the same settings modules. Here the Animations page
uses the shared form layout, with space reserved for the configuration
buttons beside the selectors.

![Sidebar View with the Animations page and aligned controls](oxygen-sidebar.png)

## Run the development preview

From this directory, run `./preview`. It builds a separate executable in
`.preview/`. Look for **System Settings Preview** in its window title.
The preview has its own application ID and can run alongside the installed
System Settings. Starting it does not install files or change the desktop theme.

| Command | Effect |
| --- | --- |
| `./preview` | Start with Oxygen and the last selected layout |
| `./preview --normal` | Use KDE's regular sidebar and desktop theme with the header fix for this run |
| `./preview --system-style` | Use the desktop's current theme for this run |
| `./preview kcm_spellchecking` | Check the Oxygen gradient behind a Qt Widgets page title |
| `./preview kcm_fonts` | Go directly to the Fonts page |
| `./preview --build-only` | Prepare the local build without launching it |

The development preview stores its layout in `[Main] ActiveView` in
`$XDG_CONFIG_HOME/systemsettings-classic-layoutsrc`, normally under `~/.config`.
See [BUILD.md](BUILD.md) for Manjaro dependencies, offline builds and tests.

## KCM Stack

Run `./kcm-sources/preview --forms` to see the adapted forms, or
`./kcm-sources/preview` to include all groups. In a separate window,
run `./preview --stack` to compare the installed Plasma settings and Info
Center modules in one vertical column. The app loads visible modules first
and preloads up to ten more in each direction.

**Interact** enables tabs, menus, typing and other controls. It starts on
in the local sources preview and off in the installed layout comparison.
The wheel scrolls the stack. Hold **Alt** while scrolling to send the
wheel to the control under the pointer. Turn **Interact** off to edit
guides or inspect layouts without clicking controls.

**These are real KDE modules.** Some actions take effect immediately.
There is no stack-wide Apply button. A theme change or scrolling far
enough to unload a module can discard pending edits and reset its tab.

The stack starts with the modules adapted in the local form preview,
followed by **Page candidates**, **Detail candidates** and **Other modules**.
A page candidate has a form on its main page or a settings panel. A detail
candidate has suitable fields in a secondary view or dialog. The installed
and local previews use the same order so you can compare them directly.

Click a sidebar heading to jump to its first visible module. Use **All layouts**
to isolate a group or a specific layout for comparison and export. Use
`--forms` for the adapted set, `--candidates` for both candidate groups or
combine them to see all three groups. **Ctrl+F** searches within that choice
by name, module ID, layout or original settings category. **F9** hides the sidebar.

With **Fit width** enabled, drag the divider beside the module list or
resize the window to see the layouts reflow. Enter an exact pixel width
to lock it. Group membership stays fixed while pages load and resize.
[The ordering](src/stack/layouts.cpp) accounts for controls that appear
only with hardware connected. Unlisted modules appear under **Other layouts**.
Saved captures retain their original order.

**Min height** sets a floor of 120 to 1,200 px, with 320 px as the default.
Taller modules use their measured content height. **Max height** starts
at **No limit**. Set it to constrain tall panels, or move its slider fully
right to remove the limit. Both controls also accept exact pixel values.
Type 0 in the maximum field to return to **No limit**.

**Separators** shows faint page names, a heading at the start of each
layout group and a fine line between pages. Turn it off to remove all
three and reclaim their space, or launch with `--no-separators`.
The sidebar and controls inside each page stay available. Earlier PNGs
with names embedded in the page image retain those names.

Turn on **Guides** to compare alignment. With **Interact** on, the guides stay visible and let clicks through. The initial guides mark the centre
and 18 px margins. Drag a guide to move it, or drag it out of the preview
to remove it. Double-click an empty spot for a vertical guide or hold
**Shift** and double-click for a horizontal guide. Right-click a line to
position it precisely or remove it. The arrow beside **Guides** also
offers add, reset and clear commands. Horizontal guides stay in place as
you scroll. The alternating blue and white strokes stay visible over
light and dark pages. Guide positions last for the current session.

Use **Preview theme** at the bottom of the module list to try a Qt widget
style and a KDE color scheme. These changes apply only to this preview.
With **Kirigami backgrounds** on, lists, grids and headers can use a
separate background. Turn it off to see the window through those areas.
The margins, Qt Widgets pages and standard forms share the same window
in both modes. Oxygen's gradient stays in place as you scroll. Controls
and swatches keep their own fills.

**Export PNG** uses the current width, height limits and appearance for
all matching modules. The PNG keeps the current **Separators** setting.
Headings and lines sit outside the module height limits. One window background spans
the whole stack. It leaves out the sidebar and guides. Tabs, dialogs
and scrolling lists stay in their initial state.

The live window shows real settings. Use **Export PNG** for privacy masking.
The status bar says **Masked on export** for pages that could show account
details, devices, networks, paths, custom content or system information.
For these pages the exporter draws a neutral outline of the layout from
control positions and labels the page **Personal details hidden**. Unknown
modules are masked by default. Only the generic pages listed in
`src/stack/privacy.cpp` retain their pixels. Review the result before sharing
as those pages still show preference choices and installed components.

Older PNGs remain private. To produce a masked copy, combine `--open` with
`--export` and choose a different output path. Imported images lack control
geometry, so masked pages keep only their titles, privacy labels and heights.
Keep captures in the ignored `.preview/` directory.

```bash
./preview --stack --list
./preview --stack --widget-style Breeze --color-scheme BreezeDark --no-kirigami-backgrounds
./preview --stack --open .preview/previous.png --export .preview/masked.png
./preview --stack --width 880 --min-height 320 --max-height 0 --export .preview/KCM-Stack.png
./preview --stack --open .preview/KCM-Stack.png
```

The PNG contains a module index. Use `--open` to browse the saved pixels
even when an image viewer cannot handle the full height. Saved PNGs keep
their original order. In this mode you can also search for the underlying
page type, such as `Form`, `List` or `Grid`. Run
`./preview --stack` again to test live width changes.

## Build and scope

The launcher verifies the pinned KDE source, using the copy in the portable
archive or fetching it on the first build from Git. Missing Oxygen components
fall back to desktop defaults.

Edit [the navigation code](src/ClassicNavigation.cpp) and
[the integration patch](systemsettings-6.8.2.patch) here. The launcher
assembles a disposable source tree and rebuilds changed files.
The build uses installed category metadata. The mapping to five historic
sections is an approximation for today's modules, with unknown groups placed
in System Administration. If additional modules would exceed seven icons in
a section, the last icon groups the remaining pages under **More Settings**.
A page may use its own Qt Quick styling or icons.
Window borders and title bars remain under the control of the window manager.

## Oxygen in regular System Settings

The [Oxygen patch](systemsettings-oxygen-6.8.2.patch) also works on its own
with KDE System Settings 6.8.2. It lets a styled window paint behind the
Qt Widgets title and keeps the thin separator. Search and Back slide over
one fixed sidebar header, so the Oxygen glow stays centred on the window
during navigation. The intro page is transparent. Lists and text fields
retain their own backgrounds.

Run `./preview --normal kcm_spellchecking` to check the regular sidebar.
This skips the classic controls and preserves your saved layout. See
[BUILD.md](BUILD.md#build-only-the-oxygen-fix) to build the unmodified KDE
navigation with just the Oxygen patch. Restart any open preview after
rebuilding. The installed System Settings keeps using its packaged code.

## Upstream history

Plasma 5.27 offered [Switch to Icon View and Switch to Sidebar View](https://invent.kde.org/plasma/systemsettings/-/blob/v5.27.12/app/SettingsBase.cpp#L150-164).
KDE [removed the icon view and the view plugin loader](https://invent.kde.org/plasma/systemsettings/-/commit/bb728c6dd9d1748177b83650ad95b2b134a5452e)
during Plasma 6 development. The [older tree view](https://invent.kde.org/plasma/systemsettings/-/commit/03892b3b0dc7b956cfc766f8d8091f0385a79d90)
had depended on KHTML. This preview uses Qt 6 widgets for both classic
layouts and shares Plasma's existing module loader and unsaved-change dialog.

The shaded section headers adapt Rafael Fernández López's
[original category drawer](https://invent.kde.org/plasma/systemsettings/-/blob/4aa040fa80b3835be2aeddf3de6320b8b63dcc67/icons/CategoryDrawer.cpp).
The new code is licensed under GPL-2.0-or-later. Upstream files retain their
own notices. Icon artwork comes from the active desktop theme.
