# Build Classic System Settings

The preview runs alongside KDE System Settings. It uses the installed Plasma
settings modules and category files. Build as your normal user. No install step
is needed. **Applying changes in the preview affects your desktop.**

## Rebuild the Oxygen prototype

For a ready-to-run copy, see [Install the optional app](README.md#install-the-optional-app).
A Git checkout includes the editable layouts and the KCM Stack. The
[full snapshot](dist/oxygen-systemsettings-prototype-6.8.2-source.tar.zst)
adds the complete KDE sources for native plugin builds, the original
source archives and the pinned System Settings checkout. Place its
[checksum](dist/oxygen-systemsettings-prototype-6.8.2-source.tar.zst.sha256)
beside it. From `dist/` or your download directory, verify and extract it
into a fresh directory.

```bash
sha256sum -c oxygen-systemsettings-prototype-6.8.2-source.tar.zst.sha256
tar --zstd -xf oxygen-systemsettings-prototype-6.8.2-source.tar.zst
cd oxygen-systemsettings-prototype-6.8.2-source
```

To reproduce the two private plugins, install the development dependencies
for Kup and Plasma Workspace, plus Python 3 and `patchelf`. The two module
builds below are optional. Skipping one uses the corresponding system
plugin. Neither command installs a plugin into Plasma.

```bash
./kcm-sources/build-module kcm_kup
./kcm-sources/build-module kcm_wallpaper
./prototype run
```

The prototype uses `.preview/prototype/` for its build and applies
[its application patch](prototype.patch) after the layout patches.
The source snapshot includes `.preview/use-local-kcms` to enable the form
workspace. Keep the hidden `.preview/` directory when moving the sources.
Run `./prototype install` for a per-user installation or `./prototype package`
for a binary archive. Both commands assemble the current forms and plugins.

## Build and run the development preview

From the Oxygen Labs repository root, enter the project directory.

```bash
cd experimental/systemsettings-classic-layouts
```

If you have the portable archive instead, extract it into a fresh directory
and enter the extracted project.

```bash
tar -xzf systemsettings-classic-layouts-6.8.2.tar.gz
cd systemsettings-classic-layouts-6.8.2
```

Run the following commands from either project directory.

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
`.preview/build/bin/systemsettings`. The build uses CMake, Ninja, Release
mode and four parallel jobs by default. To use fewer jobs, run
`CMAKE_BUILD_PARALLEL_LEVEL=2 ./preview --build-only`.

The separate KCM Stack experiment builds with `./preview --stack --build-only`
from `src/stack/` into `.preview/stack/`. It uses the installed Qt and KF6
libraries and skips the System Settings checkout and patches. Run
`./preview --stack --help` for capture options. Export uses a separate
process for each KCM and marks any unavailable module in place. A partial
capture returns status 1. A file or argument error returns status 2.

## Dependencies

Use a Plasma 6 desktop with the System Settings runtime and its settings
modules. The source requires a C++20 compiler, CMake 3.16 or later, Qt 6.11
or later, KDE Frameworks and Extra CMake Modules 6.30 or later, and Plasma
Activities 6.8 or later. You also need Bash, Git, Ninja, GNU tar, patch,
gettext, sha256sum and cmp. Install Sonnet and NetworkManagerQt development
files to include spelling and networking controls in the group overviews.
The full settings pages also work without these optional build dependencies.

On Manjaro or Arch Linux, the following command checks the package names
used for this build. Install missing packages with your package manager.

```bash
pacman -Q bash coreutils diffutils git tar patch gettext gcc cmake ninja \
  extra-cmake-modules qt6-base qt6-declarative plasma-activities \
  kauth kcrash kitemviews kitemmodels kcmutils ki18n kio kservice \
  kiconthemes kwidgetsaddons kwindowsystem kxmlgui kdbusaddons kconfig \
  kguiaddons kirigami kjobwidgets krunner kcolorscheme \
  systemsettings qqc2-desktop-style oxygen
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

The launcher checks [KDE System Settings v6.8.2](https://invent.kde.org/plasma/systemsettings/-/tree/v6.8.2)
against commit `f2858453a9b7fa402fba81d3cce528dba0349fc2`.
A fresh Git checkout fetches that tag from KDE on the first build.
The portable archive includes a shallow copy in `.preview/upstream.git`,
so it can build offline with the dependencies installed. Preserve that hidden
directory when copying the project between machines.

The launcher extracts the upstream source into `.preview/source`, applies
[the Oxygen patch](systemsettings-oxygen-6.8.2.patch) followed by
[the layout patch](systemsettings-6.8.2.patch), copies the files from
[src](src/) into the application and builds only the `systemsettings` target.
Make edits in `src/` and the patch. Changes in `.preview/source` can be
overwritten when rebuilding.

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
Oxygen patch independently. Use the cached repository from the archive or
run `./preview --build-only` first to fetch it. From the project directory,
run the following commands.

```bash
work=$(mktemp -d .preview/normal.XXXXXXXX)
mkdir "$work/source"
git --git-dir=.preview/upstream.git archive v6.8.2 | tar -xf - -C "$work/source"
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

- Compare the icons for Colors & Themes, Touchscreen and Disks & Cameras
  in the overview and Classic Tree View with those in the regular sidebar.
  They should follow your current Plasma icon theme.
- Run `./preview kcm_spellchecking` and `./preview kcm_fonts` in turn.
  The window gradient should continue behind both titles. Lists and text
  fields keep their own backgrounds.
- With Oxygen active, run `./preview --normal kcm_spellchecking` and
  `./preview --normal kcm_fonts`. The top of the sidebar and the page title
  should share a gradient and their lower dividers should line up.
- Narrow the window until the sidebar shows one column. Open **Keyboard**
  or another category with subpages, then select **Back** and **Quick Settings**.
  Search and Back should slide over a stationary gradient. Widen the window
  to show both columns and check that the glow stays centred on the window.
- Switch layouts using the menu next to Search in Icon View and Sidebar
  View, or **Configure** in Classic Tree View. Restart the preview to
  check that it remembers your choice.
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
  Open **Fonts**, then **Font Management**. The second page should slide
  in from the right and **Fonts** should return from the left. Check that
  the sidebar stays put and the action row spans the bottom of the window.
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

Close the preview. From the project directory, move the generated files
aside and rebuild. This keeps the cached KDE source available offline.

```bash
backup=$(mktemp -d .preview/previous.XXXXXXXX)
mv .preview/source .preview/build "$backup/"
./preview --build-only
```

If the tag verification fails, check `git --git-dir=.preview/upstream.git
rev-parse 'v6.8.2^{commit}'` against the commit above. Restore the cached
repository from the archive or move it aside and rerun the build with
network access.
