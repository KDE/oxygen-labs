# System Settings (Oxygen Prototype)

> **Design experiment and feasibility testing only. This prototype includes AI-generated code.**
>
> We used OpenAI Codex to write and modify parts of this working prototype,
> building on KDE System Settings 6.8.2. The implementation is experimental.
> Some features are incomplete or nonfunctional. We are not proposing this
> code for inclusion in KDE System Settings.

The aim is to find out whether people can locate and change settings more
easily with different navigation and form layouts. You can
[compare the screenshots](#explore-the-layouts) without running any code.

**The controls are live.** This standalone app runs alongside Plasma 6
System Settings and keeps its own window and layout preferences. Both
apps change the same desktop settings. Some switches take effect immediately.
Use a disposable test session or a virtual machine for hands-on testing.

![All Settings in Icon View with five groups and quick switch indicators](oxygen-overview.png)

## What this prototype explores

The app opens in **Icon View**, inspired by the
[KDE 4.5 overview](https://kde.org/announcements/4/4.5.0/plasma-systemsettings.png).
It also offers **Classic Tree View** and **Sidebar View**. All three load
real KDE settings modules (KCMs), so you can test the same task in each.

Try finding the colour scheme, opening its full editor and returning to the
overview. In Icon View, start with **Colors & Themes**. In Sidebar View,
start with **Appearance & Login**. Try the same task in a narrow window. Useful
feedback includes where you expected to find the setting, which labels
were confusing and when you lost your place.

The second experiment is visual consistency. Open **KCM Stack** with
`./kcm-sources/preview --forms`, then resize the window. Across
[44 adapted modules](kcm-sources/FORM-REVIEW.md), compare how labels wrap,
how fields line up and where narrow forms switch to a single column.
The [shared templates](kcm-sources/README.md) cover Qt Quick and Qt Widgets.
In the app, short forms leave about twice as much space below the
controls as above. Shrinking the window reduces the gaps before the form
starts scrolling. The stack is a separate design tool and keeps its
compact spacing.

## Install the optional app

From this directory, build and install the app for your account.

```bash
./prototype install
```

The [CMake project](CMakeLists.txt) builds the application directly from
[src](src/). With the [dependencies](BUILD.md#dependencies) installed,
the build works offline. It includes the shared forms, its own category
files and the KDE launcher. The optional native Backups and Wallpaper plugins
have [separate build steps](BUILD.md#rebuild-the-oxygen-prototype).

Open **System Settings (Oxygen Prototype)** in the KDE application launcher
or run `~/.local/bin/oxygen-systemsettings-prototype`. The prototype follows
your desktop theme. For an Oxygen preview, close the prototype and start it
with `OXYGEN_PROTOTYPE_STYLE=1 ~/.local/bin/oxygen-systemsettings-prototype`.
Icons and window decorations follow the desktop in either case.

| Command | Effect |
| --- | --- |
| `./prototype build` | Build the standalone executable and forms |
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

The app and development preview share one executable and keep separate
preferences. Use `./preview --installed` for a comparison with the desktop's
installed forms. Reinstall after editing sources to update the launcher copy.
Bundling locally built native plugins requires `patchelf`.

### Run a packaged copy

The [x86-64 prototype](dist/oxygen-systemsettings-prototype-6.8.2-linux-x86_64.tar.gz)
and its [checksum](dist/oxygen-systemsettings-prototype-6.8.2-linux-x86_64.tar.gz.sha256)
let you try the standalone app, including selectable headings in both
sidebar columns. The archive includes the experimental Backups and Wallpaper plugins.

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
cover the standalone app, KCM Stack, shared forms and the complete module
source trees for [native builds](BUILD.md#native-backups-and-wallpaper-plugins).
Git LFS stores both archives. If your checkout contains small pointer
files, run `git lfs pull` with the Oxygen Labs remote, or download the
archives from the links above.

## Explore the layouts

These screenshots show the standalone prototype with the Oxygen style,
colours, icons and window decoration.

Use the menu beside Search to switch layouts in all three views.
On an open Icon View page, the menu stays beside **All Settings** and the
module title shares the same row. In Classic Tree View, Search stays above
the tree alongside the current page title.

### Icon View

Each section shows up to seven 48×48 icons. Rows wrap in narrower
windows. Open a group to see frequently used controls. **Text & Fonts** lets you change general, fixed-width and menu
fonts. **Default Applications** lets you choose a browser, email client,
file manager and PDF reader. Available controls depend on installed modules
and hardware.

Choose a row in the side list to open the full settings page. The group
icon and title stay visible as you scroll. Select the title to return to the group's
common settings. **All Settings** or **Alt+Home** returns to the grid.

| Group overview | Individual settings page |
| --- | --- |
| [![Colors & Themes overview](oxygen-group.png)](oxygen-group.png) | [![Colors with the same side list and full-width action bar](oxygen-colors.png)](oxygen-colors.png) |

Opening a group from **All Settings** and going back use a horizontal
slide. Within a group, the movement follows the list. Choose a lower row
and the current page slides up. Choose a higher row or the group title
and it slides down. The side list, action bar and window gradient stay
in place.

The next page appears as soon as the slide ends if the controls are ready. Slower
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

Select any of the three section headings to open its overview. **Common
Settings** opens Plasma's **Quick Settings**. Icon View keeps a separate
Quick Settings icon.

| Devices & Network | System |
| --- | --- |
| [![Devices and Network overview](oxygen-sidebar-devices.png)](oxygen-sidebar-devices.png) | [![System overview](oxygen-sidebar-system.png)](oxygen-sidebar-system.png) |
| Change networking, Wi-Fi, Bluetooth and Night Light. Open the full keyboard, display or sound editor from the same page. | Adjust screen locking, session restore and automatic updates. Open account, power and backup settings from the same page. |

These overviews show controls for the modules and hardware available on
your system. Use **Apply** to save changes or **Reset** to undo pending edits.
Applying a change that turns off networking disconnects wired and wireless
connections.

The main list has 14 groups. In the second list, headings work the same
way as in the first. Click a heading or use the arrow keys and press
**Enter** to open its overview. The pinned heading keeps the group icon and returns you to the group overview.

Open **Appearance & Login** and try its three headings. **Desktop Style**
offers theme, colour and wallpaper controls. **Text & Fonts** has the
most common font choices and a shortcut to font management. The
**Startup & Login** heading links to the boot splash, SDDM login screen and Plasma splash
in the order they appear when you start the computer.

**Display & Sound** includes audio and colour management. **Maintenance & Info**
contains system information, updates and backups. Select a group title
to return to its common controls, or search for any page by name.

In shorter windows both lists reduce the padding around each row. Icons
and text keep their normal sizes. The lists still scroll when extra
modules, larger text or a smaller screen need more room.

Widen the window to see the second list slide into view. Both columns
keep their normal width and share a single search field. In narrow
windows, **Back** returns to the main list. The action bar spans the
entire window beneath both lists and the open settings page.

![Sidebar View with Appearance & Login selected and the Colors editor open](oxygen-sidebar.png)

### Accessibility

In Sidebar View, **Accessibility** opens with common controls for zoom,
inverted colours, the screen reader, Sticky Keys, pointer movement and
visual alerts. The second list groups the full pages under **Vision**,
**Keyboard**, **Pointer** and **Alerts**. **Shake Pointer** is available
on Wayland. The screen reader needs Orca.

Select **Keyboard** for a short form with Sticky Keys, Slow Keys and
Bounce Keys. Try changing Sticky Keys, then open **Modifier Keys**. The checkbox there
reflects the pending change. Select the **Accessibility** title to return
to the overview. **Apply** and **Reset** work across all these pages
because they share one settings module.

![Keyboard controls selected under Accessibility in Sidebar View](oxygen-sidebar-accessibility.png)

## Run the development preview

Run `./preview` from this directory. The launcher builds the same standalone
executable and starts it under the **System Settings Preview** identity.
The preview has its own application ID and can run alongside the installed
System Settings. Starting it does not install files or change the desktop theme.

| Command | Effect |
| --- | --- |
| `./preview` | Start with Oxygen and the last selected layout |
| `./preview --installed` | Use the desktop’s installed settings forms for this run |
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

The project includes its own [application entry point](src/main.cpp),
[settings window](src/SettingsBase.cpp), [navigation](src/ClassicNavigation.cpp),
[page layout](src/ModuleView.cpp) and [category definitions](categories/).

The prototype is useful for testing complete interactions, but its behaviour
can differ from the installed settings pages. For example, the
[Day-Night Cycle preview](kcm-sources/README.md#display-controls) uses sample
coordinates for automatic location. It cannot verify location detection.
A working screen demonstrates the interaction on the test machine.
It does not establish reliability across Plasma versions or hardware.

It loads the Plasma modules available on the current desktop and picks up
extra categories provided by the distribution. Icon View approximates the
five historical sections and places unknown groups in System Administration.
If additional modules would exceed seven icons in
a section, the last icon groups the remaining pages under **More Settings**.
A page may use its own Qt Quick styling or icons.
Window borders and title bars remain under the control of the window manager.

## Oxygen in regular System Settings

The separate [Oxygen patch](systemsettings-oxygen-6.8.2.patch) is for use
with KDE System Settings 6.8.2. It lets a styled window paint behind the
Qt Widgets title and keeps the thin separator. Search and Back slide over
one fixed sidebar header, so the Oxygen glow stays centred on the window
during navigation. The intro page is transparent. Lists and text fields
retain their own backgrounds.

The standalone build skips this patch. Run `./preview --normal kcm_spellchecking`
to check the regular sidebar in the development preview.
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
