# Oxygen-Labs

![Oxygen Labs logo](oxygen-labs.png)

Oxygen-Labs is an umbrella project for experimental Oxygen-related desktop
work. 
A place were serious experimentation on all things UI will occur, nothing is to silly 
to not be seriously experimented. in here...  

## Maturity tiers

The directories tell you what to expect before trying something, not just how
long it has been around:

- **experimental/**: things that are almost guaranteed to break something.
  This is where we try ideas, throw away approaches and find out what is
  possible. Expect unfinished code, changing interfaces and broken workflows.
  Use a disposable test environment, not a desktop you depend on.
- **testing/**: things that kind of work. The main idea is implemented and
  useful enough to try, but rough edges, regressions and missing cases are
  still expected. This is where we need testing and feedback. Keep backups
  and a way to undo the installation.
- **ready/**: things we think are ready to leave the lab. The intended
  behaviour is documented, relevant checks pass and known limitations are
  stated. The work should be ready for upstream review or integration, but
  it is not a promise of perfection or a substitute for KDE review.

Components move forward when the evidence supports it, and can move back if
new problems turn up. These are Oxygen-Labs development stages, not KDE
approval or release status. Moving a component between tiers does not enable
it automatically; installation remains an explicit choice.

## Current components

[Oxygen Materials](experimental/oxygen-materials/) is a Qt Quick experiment
in window surfaces and button motion. Press a button near either end
to see how the surface bends, or drag the mother-of-pearl panel over
another window to see how its reflections and blurred cutout change.
[Compare the screenshots](experimental/oxygen-materials/README.md#screenshots),
[try the scene](experimental/oxygen-materials/README.md#run-the-scene)
or [follow the rendering code](experimental/oxygen-materials/HOW_IT_WORKS.md).

**Nuno Pinheiro** designed and developed Oxygen Materials. He wrote the
[mother-of-pearl fragment shader](experimental/oxygen-materials/motherofpearl.frag)
with some help from AI.

[oxygen-weather](experimental/oxygen-weather/) is in **experimental/**:
a separate weather applet based on KDE Weather Report and its original
authors' work, with an experimental Oxygen-oriented layout. Enable it explicitly
with `-DBUILD_OXYGEN_WEATHER=ON`; it does not replace the upstream applet.

[plasma-icon-configuration](experimental/plasma-icon-configuration/) is in
**experimental/**: Plasma Workspace **v6.7.4** KCM integration, opt-in CMake
build/installer and rollback instructions. The implementation currently lives
in a patch against the pinned Workspace source, not a standalone replacement
KCM. Oxygen artwork and theme metadata remain in the separate
[Oxygen Icons project](https://invent.kde.org/frameworks/oxygen-icons).

[ksvg-gradientBanding](experimental/ksvg-gradientBanding/) is in
**experimental/**: patches and visual comparisons for KSVG gradient banding improvements.

[oxygen-gradientBanding](experimental/oxygen-gradientBanding/) is in
**experimental/**: patches and visual comparisons for liboxygen window gradient banding improvements.

[Oxygen switches](experimental/oxygen-switch/) is in **experimental/**.
It includes the Oxygen and QQC2 Desktop Style switch patch and a Qt Quick
preview for switches and switch delegates.

[Kirigami inline notifications](experimental/kirigami-notifications/) is in
**experimental/**. Its KDE patches give Kirigami messages and native
KMessageWidget notifications a shared Oxygen frame. The component includes
an interactive preview and the SVG design reference.

[System Settings (Oxygen Prototype)](experimental/systemsettings-classic-layouts/)
is a working Plasma 6 design experiment. **The prototype includes AI-generated
code** and is shared solely to test whether the navigation and layout ideas
work in practice. Parts of the implementation are unfinished. The app can
change real desktop settings. [Compare the screenshots](experimental/systemsettings-classic-layouts/#explore-the-layouts)
or [try the prototype in a test session](experimental/systemsettings-classic-layouts/#install-the-optional-app).

### [Oxygen for Flatpak](testing/flatpak/) (Testing)

**Testing** is one maturity tier above **Experimental** in Oxygen Labs.
The core functionality works, and we welcome feedback on compatibility
across applications and runtime versions.

The project packages the Oxygen widget style as an extension to the
[KDE Flatpak runtime](https://invent.kde.org/packaging/flatpak-kde-runtime).
This lets Qt Widgets applications such as KCalc use the same Oxygen style
as the rest of your Plasma desktop.

The project includes [Qt 5](testing/flatpak/org.kde.KStyle.Oxygen5.json)
and [Qt 6](testing/flatpak/org.kde.KStyle.Oxygen6.json) manifests. Each
runtime branch needs its own build. Check your application's runtime with
`flatpak info --show-runtime APP_ID` before following the
[build and installation instructions](testing/flatpak/README.md#usage).
Applications that bundle their own Qt libraries may need separate integration.

**Packaging note**

In local tests, the [build patch](testing/flatpak/flatpak_fixes.patch)
installed the style plugin outside the extension. Using `DESTINATION styles/`
relative to the install prefix put the plugin in the package. With that
change, KCalc loaded Oxygen automatically on KDE runtime 6.11.

## Building the umbrella project

The default build downloads nothing and installs nothing. Enable the icon
configuration component explicitly:

```bash
cmake -S /path/to/Oxygen-Labs -B build -G Ninja \
    -DINSTALL_PATCHED_ICON_SETTINGS=ON -DBUILD_TESTING=ON \
    -DCMAKE_INSTALL_PREFIX=/path/to/test-prefix
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build -R themeconfigtest --output-on-failure
cmake --install build --component IconConfiguration
```

The component can also be configured directly from its own directory. Read its
dependency, installation-path and rollback instructions before installing.
Oxygen artwork is maintained separately and is not installed by this project.

The Plasma patch is based on commit
`fd05f4c88ab093aee23ce137bf6f2412437c9bba`. Read the
[build and installation instructions](experimental/plasma-icon-configuration/README.md)
before enabling `INSTALL_PATCHED_ICON_SETTINGS`.
Installing the Oxygen theme alone does not add configuration to stock Plasma.
Unpatched desktops ignore the extra metadata and continue using Oxygen normally.

Save preserves the theme's identity and applies settings immediately through a
same-ID user override. System artwork is not modified. Theme data cannot execute
scripts, load configuration plugins, choose arbitrary destinations or request
administrator access.

This is a prototype, not an upstream-approved Plasma feature or a prebuilt
distribution package. Installation paths and binary compatibility must match
your distribution. The opt-in installer backs up replaced Plasma components
and provides a checksum-checked rollback command.
## Licensing

Oxygen-Labs uses the GNU General Public License, version 2 or later
([COPYING](COPYING)), except where individual files specify another license.
Existing upstream copyright and license notices remain authoritative.
SPDX license texts are provided in [LICENSES/](LICENSES/), including the
LGPL-2.0-or-later and BSD-3-Clause licenses used by some weather applet files.

## Documentation credit

The Oxygen Materials Markdown documentation was generated with AI.
