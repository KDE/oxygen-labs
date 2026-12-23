# Build System Settings (Oxygen Prototype)

**For experimentation and feasibility testing only.** This working prototype
includes code generated with OpenAI Codex. Some features are incomplete or
nonfunctional. These instructions let you reproduce the
[design experiment](README.md#what-this-prototype-explores) and test its
behaviour on a Plasma desktop.

Use a disposable test session or virtual machine. The standalone app has
its own launcher and layout preferences, but it uses the real Plasma
settings modules. Some controls take effect before you press **Apply**.

## Rebuild the Oxygen prototype

From `experimental/systemsettings-classic-layouts/`, run the following
commands after installing the [dependencies](#dependencies).

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
./build/bin/oxygen-systemsettings-prototype
```

Pass a module ID such as `kcm_colors` to open a page or use `--list` to
inspect the available modules. To inspect the full installation in a
temporary prefix, run these commands.

```bash
prefix=$(mktemp -d)
cmake --install build --prefix "$prefix"
"$prefix/bin/oxygen-systemsettings-prototype" --list
```

For a per-user installation use `./prototype install`. It builds the same
target in `.preview/standalone/`, then installs a private copy and a menu
entry. `./prototype run` runs the assembled app without installing it.
`./prototype package` creates a binary archive and checksum in `dist/`.

The default build includes the editable KCM forms in a private
`layouts.rcc`. Configure a separate build with `-DOXYGEN_LOCAL_FORMS=OFF`
to use only the installed forms. CMake tracks edits to the resource
files. Reconfigure after adding or removing files from a module.

### Native Backups and Wallpaper plugins

The launcher can also bundle locally built modules. This requires
`patchelf`, the full source trees of Kup and Plasma Workspace under
`kcm-sources/src/` and their development dependencies. The optional
[source snapshot](dist/oxygen-systemsettings-prototype-6.8.2-source.tar.zst)
and its [checksum](dist/oxygen-systemsettings-prototype-6.8.2-source.tar.zst.sha256)
include those projects and the standalone app. Extract the archive and
run these commands from its top-level directory.

```bash
./kcm-sources/build-module kcm_kup
./kcm-sources/build-module kcm_wallpaper
./prototype install
```

The app falls back to the installed plugins for modules you skip. The
private copies stay inside the app's installation.

## Build and run the development preview

```bash
./preview --build-only
./preview
```

To try the regular sidebar without changing the saved classic layout,
run `./preview --normal`. It follows your desktop theme. With Oxygen active
on X11, use `./preview --normal kcm_kwintouchscreen_x11` to check the
Touchscreen Gestures header. On other setups, use
`./preview --normal kcm_spellchecking`. Look for **System Settings Preview**
in the window title. Close and reopen an older preview to load the new code.

Running `./preview` alone also builds before launching. The executable is
`.preview/standalone/bin/oxygen-systemsettings-prototype`. The launcher
selects the preview identity at startup. The build uses CMake, Ninja, Release
mode and four parallel jobs by default. To use fewer jobs, run
`CMAKE_BUILD_PARALLEL_LEVEL=2 ./preview --build-only`.

The separate KCM Stack experiment builds with `./preview --stack --build-only`
from `src/stack/` into `.preview/stack/`. It uses the installed Qt and KF6
libraries and has an independent build. Run
`./preview --stack --help` for capture options. Export uses a separate
process for each KCM and marks any unavailable module in place. A partial
capture returns status 1. A file or argument error returns status 2.

## Dependencies

Use a Plasma 6 desktop with its settings modules. The source requires
a C++20 compiler, CMake 3.19 or later, Qt 6.11
or later, KDE Frameworks and Extra CMake Modules 6.30 or later, and Plasma
Activities 6.8 or later. The standard build uses Python 3, Ninja and
gettext. The preview launcher uses Bash. Install Sonnet and NetworkManagerQt development
files to include spelling and networking controls in the group overviews.
The full settings pages also work without these optional build dependencies.

On Manjaro or Arch Linux, the following command checks the package names
used for this build. Install missing packages with your package manager.

```bash
pacman -Q bash coreutils python gettext gcc cmake ninja \
  extra-cmake-modules qt6-base qt6-declarative plasma-activities \
  kauth kcrash kitemviews kitemmodels kcmutils ki18n kio kservice \
  kiconthemes kwidgetsaddons kwindowsystem kxmlgui kdbusaddons kconfig \
  kguiaddons kirigami kjobwidgets kcolorscheme \
  qqc2-desktop-style oxygen
```

The `oxygen` package provides the Oxygen widget style and colour scheme.
Run `SYSTEMSETTINGS_PREVIEW_ICONS=1 ./preview --system-style` to open
Icon View once without changing the saved layout.
The preview uses your active Plasma icon theme in every layout. To use
your desktop's widget style and colours too, run `./preview --system-style`.

This project was built on Manjaro with GCC 16.2, Qt 6.12, KDE Frameworks 6.31
and Plasma 6.8.2. The test desktop also has the Oxygen Labs window styling
patches for Oxygen, Kirigami and QQC2 Desktop Style. The preview lets styled
windows draw behind Qt Widgets headers. The installed styles determine how Qt Quick
pages draw the gradient. The launcher leaves those system packages untouched.

## Source and offline builds

The application sources derive from
[KDE System Settings 6.8.2](https://invent.kde.org/plasma/systemsettings/-/tree/f2858453a9b7fa402fba81d3cce528dba0349fc2).
Upstream authorship notices and [licenses](LICENSES/) are included.
The [CMake project](CMakeLists.txt) uses the local [sources](src/),
[categories](categories/) and [forms](kcm-sources/). A clean checkout
builds offline with the dependencies installed. No previous build cache
is required. Edit the sources directly.

The two optional upstream experiments below are independent of this
application. Their standalone instructions use additional build tools.

## Optional Backups module

The installed Backups module can block the GUI thread while it checks
for backup tools and scans folders. To test the responsive version, build
the [Kup patch](kup-6.8.2.patch) against Plasma 6.8.2. This also requires
the Kup build dependencies, including libgit2, Plasma, Solid and KIdleTime.
The following commands build only the settings module in the preview
cache. They leave the backup daemon and installed plugins untouched.

```bash
mkdir -p .preview
kup=$(mktemp -d .preview/kup.XXXXXXXX)
curl -fL https://download.kde.org/stable/plasma/6.8.2/kup-6.8.2.tar.xz -o "$kup/kup.tar.xz"
echo "413d5edebd5590d47a274f26d8a5e92bb17808263e25e78fd6fe0b28ca0923f2  $kup/kup.tar.xz" | sha256sum -c - &&
    tar -xf "$kup/kup.tar.xz" -C "$kup" --strip-components=1 &&
    patch -d "$kup" -p1 < kup-6.8.2.patch &&
    cmake -S "$kup" -B "$kup/build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr &&
    cmake --build "$kup/build" --target kcm_kup --parallel 4
QT_PLUGIN_PATH="$PWD/$kup/build/bin${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH}" SYSTEMSETTINGS_PREVIEW_ICONS=1 ./preview kcm_kup
```

The plugin search path applies to that launch only. Use **All Settings**
to return to the grid and open **Backups** again to check the animation.

## Build only the Oxygen fix

For regular KDE System Settings with the original sidebar, you can build the
Oxygen patch independently. From the project directory,
run the following commands.

```bash
work=$(mktemp -d)
git clone --depth 1 --branch v6.8.2 https://invent.kde.org/plasma/systemsettings.git "$work/source"
patch -d "$work/source" -p1 < systemsettings-oxygen-6.8.2.patch
cmake -S "$work/source" -B "$work/build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build "$work/build" --target systemsettings --parallel 4
"$work/build/bin/systemsettings" kcm_spellchecking
```

This version uses KDE's normal application ID, settings and single-instance
behaviour. Close regular System Settings before launching it, otherwise KDE
may bring the existing window forward. The commands leave the installed
binary and desktop launcher untouched.

## Verify the result

- In Sidebar View, compare the main list at 1056 × 750 and 930 × 650 with the
  standard desktop font. All 14 rows should fit under three headings. Select
  **Appearance & Login**, then **Colors**, and widen the window until both
  lists show. Both columns should share a search field and row spacing.
  Check for **Wallpaper** under **Desktop Style** and **Font Management**
  under **Text & Fonts**. Under **Startup & Login**, the available pages
  should follow the boot, login and desktop splash sequence. Select each
  heading with the mouse and keyboard. Only the selected subgroup's
  controls or shortcuts should appear. Click **Text & Fonts**, then
  **Add or remove fonts** and check that **Font Management** opens. Open
  `./preview kcm_sddm` with SDDM installed and check that **Login Screen
  (SDDM)** is selected. Select **Appearance & Login** above the sections
  to return to the overview.
- In Icon View, check that the five sections still include **Colors & Themes**,
  **Text & Fonts** and **Wallpaper** separately. Open **Colors & Themes**,
  switch to Sidebar View and check that the **Appearance & Login** overview opens.
  Both views should show the same full-width action bar on **Colors**.
- Select **Devices & Network** and **System** by mouse and keyboard. Each
  heading should open its own overview with only the main list visible.
  Use the keyboard layout button to open **Keyboard** under **Input Devices**.
  In **System**, change the logout confirmation, select **Devices & Network**
  and cancel the prompt. Verify the pending edit stays on **System**, then
  choose **Reset**.
- Open **Accessibility** in Sidebar View. Select **Vision**, press **Down**
  and **Enter** to open **Zoom & Magnifier**, then **Up** and **Enter**
  to return to **Vision**. Select **Keyboard**, toggle Sticky Keys, open
  **Modifier Keys** and check the same pending value. Return via the
  **Accessibility** title and use **Reset**. Try `./preview kcm_access`
  directly and check that there is only one list of child pages.
  **Shake Pointer** should appear only on Wayland.
- Open **Software Update**, **Proxy** and the **Text & Fonts** overview.
  Resize the window vertically. In the area between the title and action
  bar, the top gap should be about half the bottom gap. Try a tall form
  such as **Animations** in a short window and scroll to its last control.
  List pages like **Font Management** should still fill the available space.
- With a group open, widen the window from 1056 to 1380 pixels, first
  with the child list visible and again after pressing **Back**. The
  other list should slide into view without compressing the labels.
  With desktop animations disabled the change should be immediate.
- With Sidebar View selected, run `./preview kcm_keyboard`. In the **Input
  Devices** list, only **Keyboard** should be highlighted.
- Run `./preview kcm_spellchecking` and `./preview kcm_fonts` in turn.
  The window gradient should continue behind both titles. Lists and text
  fields keep their own backgrounds.
- With Oxygen active, run `./preview --normal kcm_spellchecking` and
  `./preview --normal kcm_fonts`. The top of the sidebar and the page title
  should share a gradient and their lower dividers should line up.
- Narrow the window until the sidebar shows one column. Open **Input Devices**,
  select **Keyboard**, then select **Back** and the **Common Settings** heading.
  Check that **Quick Settings** opens and the heading is selected. There
  should be no separate Quick Settings row. Search for **Quick Settings**
  and confirm that the page still appears in the results.
  Search and Back should slide over a stationary gradient. Widen the window
  to show both columns and check that the glow stays centred on the window.
- Switch layouts using the menu next to Search in all three views.
  In Classic Tree View, check that Search sits above the tree on the
  same row as the page title. Press Ctrl+F, type a page name and press
  Enter to open the first match. Restart the preview to check that it
  remembers your layout.
- In Icon View, open Animations, Spell Check and Screen Edges. Check that
  **All Settings**, the menu and the module title share a single row. Resize
  the window and switch to Sidebar View to check the title position.
- In Icon View, press **Ctrl+F** and search for Keyboard. Check that results
  appear beside Input Devices without adding a row. Press **Enter** to open
  Keyboard, then **Alt+Home** to return to the overview.
- Select **Input Devices** in Icon View. If a mouse or touchpad is available,
  check the common settings, change a value and use **Reset**. Select
  **Touchpad**, then **Mouse**. Only the settings beside the list should
  change. Select the **Input Devices** title to return to common settings.
  Check that the **All Settings** arrow takes you straight to the landing
  page from both the group overview and an individual settings page.
- In **Text & Fonts**, check that the group opens with three font choices.
  Open **Fonts**, then **Font Management**. The old page should slide up
  when moving down the list. Select **Fonts** or the group title to see
  the reverse motion. The sidebar and full-width action bar should stay
  still. With Oxygen, switch between **Fonts** and the group title in both
  directions. The window gradient beside the controls should stay fixed
  without a moving edge or a flash of solid color. Returning to **All
  Settings** should still slide horizontally.
- Check a fast page and a slow page in **Colors & Themes**. The outgoing
  page should slide away over an empty pane. At the end of the slide, a
  ready page should appear directly. Only a pending page should show
  Kirigami’s loading message. Loads under a second should skip the fade.
  Longer loads should crossfade from the message. Select another
  row or **All Settings** during loading and check for a stale overlay.
- With Oxygen, open **Software Update** through search. The window
  gradient should flow from the title through the form and action bar
  before and after a resize. Repeat with `QT_QUICK_BACKEND=software`.
  On a threaded Qt Quick renderer the slide should finish even when
  constructing the module blocks the GUI thread. A single-threaded
  renderer completes the slide before constructing the module.
- With the optional Backups module built, open **Backups** from All
  Settings and again from search. Check that
  the same one-second rule applies to the plan list or missing-tools
  message. Return to All Settings while it loads. The grid should stay
  visible. With a saved plan, also return from **Configure → Sources**
  during a folder scan and check that navigation responds immediately.
- In **Date & Time**, choose fixed times, then use **Reset**. Check that
  the time fields follow the selected mode. Open the **Date & Time** icon
  and check that the full editor opens even though its title matches the group.
- Repeat at a narrow width, with animations disabled and with a pending
  edit. Cancelling a page change should retain both the edit and selection.
- In **Colors & Themes**, check that **Global Theme**, **Colors** and
  **Application Style** line up as siblings under the group title. The
  sidebar divider should reach the toolbar. Shrink the window and scroll
  the list. The title should stay in place above the rows. Select a row
  and check that it stays visible and highlighted. Click the title to
  reopen the common settings. Only the title should be selected. Click
  it again to check that the group stays open. Repeat with a dark color
  scheme using `./preview --system-style`.
- With the pointer outside the grid, check the status dots under Bluetooth,
  Wi-Fi & Internet, Sound and Thunderbolt. Hover over each icon and move
  down to its switch. Move away to restore the dot. Search for Keyboard,
  resize the window and clear the search. Check that the dots follow the
  icons and that faded icons have no active switch. Clicking a switch affects
  live settings immediately. The network switch controls wired and Wi-Fi
  networking. The switches use BluezQt, Plasma Network Management, Plasma
  volume and Plasma D-Bus QML modules.

The layout is stored in `~/.config/systemsettings-classic-layoutsrc`, or
under `$XDG_CONFIG_HOME` if set. The launcher does not replace the installed
System Settings executable.

## Clean rebuild

Configure a fresh build directory to verify that the application builds
without any files from previous previews.

```bash
fresh=$(mktemp -d)
cmake -S . -B "$fresh" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$fresh" --parallel 4
"$fresh/bin/oxygen-systemsettings-prototype" --list
```
