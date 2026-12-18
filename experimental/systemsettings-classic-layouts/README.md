# Classic System Settings for Plasma 6

This is an **Oxygen Labs experiment** to bring back the old KDE System
Settings layouts. It explores how the grouped icons and category tree from
earlier KDE releases could work with today's Plasma 6 settings pages.

The preview builds a separate copy of KDE System Settings 6.8.2. It starts
in **Icon View**, with the Oxygen widget style and colours. The five
groups follow the [KDE 4.5 overview](https://kde.org/announcements/4/4.5.0/plasma-systemsettings.png).
Choose **Classic Tree View** to keep categories visible as you browse, or
**Sidebar View** to compare the same pages in Plasma 6's current layout.

All three layouts use your desktop's current icon theme. The grid and tree
use the same icon names as the installed Plasma 6 settings pages.

Your installed System Settings stays in place. The preview loads your real
settings modules, so **applying changes affects your desktop**.

See [BUILD.md](BUILD.md) for the build commands, Manjaro dependencies,
offline archive instructions and verification steps.

![Earlier Icon View with the original toolbar and five groups of settings](oxygen-overview.png)

All three screenshots use the **Oxygen icon theme** and KWin's **Oxygen
window decoration**, with round buttons and the soft shadow Oxygen uses for
inactive windows.

## Run the preview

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

Use the menu beside Search in Icon View or Sidebar View to switch layouts.
On an open Icon View page, the menu stays beside **All Settings** and the
module title shares the same row. Classic Tree View keeps **Configure**.
The preview remembers the choice in `[Main] ActiveView` in
`$XDG_CONFIG_HOME/systemsettings-classic-layoutsrc`, normally under `~/.config`.

- Icon View shows up to seven icons per section on the landing page.
  Every group opens its own compact overview beside a list of settings. For
  example, **Text & Fonts** lets you change general, fixed-width and menu
  fonts. **Default Applications** lets you choose a browser, email client,
  file manager and PDF reader. Tasks that need a full editor open the
  corresponding page. Available controls depend on installed modules and
  hardware.
  The list uses Sidebar View's rows under Icon View's small group title.
  Select a row to open its page. Select the group title to return to its
  common settings. The title stays visible when the list scrolls.
  The previous page slides away to reveal an empty pane while the next
  setting loads. When the slide ends, the pane shows the controls if they
  are ready, or Kirigami’s loading message if they need more time.
  Only loads of a second or more crossfade from the message to the controls.
  Styles with no visible progress track use a spinner.
  The same timing applies when opening a page from the grid or search.
  The [optional Backups module](BUILD.md#optional-backups-module)
  checks for bup and rsync in parallel.
  It only scans a plan’s folders while **Sources** is open. Returning to
  **All Settings** does not wait for a disk or network read to finish.
  The action bar spans the full window width below the list and the page.
  The **All Settings** back button and **Alt+Home** return directly to the
  landing page from any group or individual setting.
- With up to 12 matching pages, smaller icons slide out from their parent.
  Neighboring icons move aside to keep the matches on one row. Unrelated
  icons fade and give up space as needed. If a row fills up, the parent
  still opens its full group. Broader searches leave the grid unchanged.
- A dot below **Bluetooth**, **Wi-Fi & Internet**, **Sound** or **Thunderbolt**
  uses the accent color when active and gray when off or unavailable.
  Hover over the icon or label to reveal the switch. Clicking it immediately
  changes Bluetooth power, networking, default output mute or Thunderbolt
  authorization. Switching off networking disconnects both wired and Wi-Fi
  connections. Click the icon or label to open its settings.
- In Classic Tree View, expand a branch to select a page while keeping the tree open.
- In either classic layout, **Ctrl+F** focuses Search. Press **Enter** to open the
  matching page. In Icon View, an exact page name takes priority over a
  keyword match. Search includes the keywords supplied by each module.

![Classic Tree View with Text & Fonts expanded and the Fonts page open](oxygen-tree.png)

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

![Sidebar View with the Oxygen gradient across the title bar, Search and Touchscreen Gestures](oxygen-sidebar.png)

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
