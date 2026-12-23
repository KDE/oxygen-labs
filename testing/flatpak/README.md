# Flatpak Manifests for Oxygen

Flatpak packaging manifests for the Oxygen KStyle, as an extension to the
[Flatpak KDE Runtime](https://invent.kde.org/packaging/flatpak-kde-runtime).

## Usage

### Prerequisites
- **Oxygen:** Must be installed system wide using your package manager or by
  building from [source](https://invent.kde.org/plasma/oxygen). If you want to
  apply the Oxygen style to Qt5 apps, the Qt5 version must also be installed.
  For system installation of the Qt6 version, run the following commands as root
  or with a privilege escalation tool (like su, sudo, doas, run0, pkexec, etc):
  - KDE Linux: Build from source using [systemd-sysext](https://linux.kde.org/docs/kde-dev-host/)
  - Ubuntu/Debian/Devuan/MX Linux based distros: `# apt install oxygen`
  - Fedora/CentOS/AlmaLinux/RHEL and its clones: `# dnf install plasma-oxygen`
  - OpenSUSE (Tumbleweed, SlowRoll, Leap, MicroOS), SUSE Linux and derivatives:
    `# zypper install oxygen`
  - Mageia: `# urpmi oxygen` or `# dnf install oxygen`
  - ALT Linux: `# epm -i flatpak builder` or `# apt-get install oxygen`
  - Solus: `# eopkg install oxygen`
  - AerynOS: `# moss install oxygen`
  - Void linux: `# xbps-install -S oxygen`
  - Gentoo: `# emerge --ask kde-plasma/oxygen`
  - Alpine/Chimera Linux: `# apk add oxygen`
  - Arch Linux/Artix Linux/Manjaro/CachyOS/Omarchy and derivatives:
    `# pacman -Syu oxygen`
- **Flatpak:** Must be [installed](https://flathub.org/setup) in the system and 
  the flathub repository must be set up
- **Flatpak Builder:** Must be installed on the system, preferably using the
  system package manager or flatpak (`flatpak install flathub org.flatpak.Builder`).
  For system installation, run the following commands as root or with a privilege
  escalation tool (like su, sudo, doas, run0, pkexec, etc):
  - Ubuntu/Debian/Devuan/MX Linux based distros: `# apt install flatpak-builder`
  - Fedora/CentOS/AlmaLinux/RHEL and its clones: `# dnf install flatpak-builder`
  - OpenSUSE (Tumbleweed, SlowRoll, Leap, MicroOS), SUSE Linux and derivatives:
    `# zypper install flatpak-builder`
  - Mageia: `# urpmi flatpak-builder` or `# dnf install flatpak-builder`
  - ALT Linux: `# epm -i flatpak builder` or `# apt-get install flatpak-builder`
  - Solus: `# eopkg install flatpak-builder`
  - AerynOS: `# moss install flatpak-builder`
  - Void linux: `# xbps-install -S flatpak-builder`
  - Gentoo: `# emerge --ask dev-util/flatpak-builder`
  - Alpine/Chimera Linux: `# apk add flatpak-builder`
  - Arch Linux/Artix Linux/Manjaro/CachyOS/Omarchy and derivatives:
    `# pacman -Syu flatpak-builder`
- **Runtimes and SDKs:** The following runtimes and SDKs must be installed:

    ```
    org.kde.Platform/$arch/$version
    org.kde.Sdk/$arch/$version
    ```
  - Substitute `$arch` with `x86_64` or `aarch64`, depending on the architecture
    of your processor, which can be checked by `uname -m`. As long as flathub
    doesn't add support for other architectures, only these 2 architectures are
    supported.
  - Substitute `$version` with the version of the runtime you want to build Oxygen
    against. Currently the manifest is written for 6.11 (as it is the minimum
    supported version for Oxygen 6.8) and 5.15-25.08 (for Qt5)

### Building

In the directory with the manifest files, run

```
flatpak-builder flatpak-build --force-clean --repo=local org.kde.KStyle.Oxygen6.json
flatpak build-bundle local/ org.kde.KStyle.Oxygen6.flatpak runtime/org.kde.KStyle.Oxygen/$arch/$version
```

#### Hints
- As previously mentioned,
    - Substitute `$arch` with `x86_64` or `aarch64`, depending on the
      architecture of your processor, which can be checked by `uname -m`. As
      long as flathub doesn't add support for other architectures, only these 2
      architectures are supported.
    - Substitute $version with the version of the runtime you want to build
      Oxygen against. Currently the manifest is written for 6.11 (as it is the
      minimum supported version for Oxygen 6.8) and 5.15-25.08 (for Qt5)
- You can add `--ccache` if you have it installed. This will speed up the build.
- Replace 6 with 5 in the commands to build and install the runtime for Qt5

### Installation

In the directory where the flatpak has been built, run

```
flatpak install ./org.kde.KStyle.Oxygen6.flatpak
```

to install the Qt6 version and replace 6 with 5 in the command for the Qt5
version.

### Post-installation
- Set Oxygen as the default style
  - KDE: `System Settings > Application Styles > Oxygen`. If System Settings is
    not installed, try running `kcmshell6 kcm_style` to launch the KCM and
    select `Oxygen`.
  - Qt{5,6}ct: Select `Oxygen` from the drop-down list
  - LXQt: Select `Oxygen` in LXQt appearance settings
  - Other Environments: Set the environment variables `QT_QPA_PLATFORMTHEME=kde`
    and `QT_STYLE_OVERRIDE=Oxygen` both in the system and for flatpak
- By default, the Oxygen flatpak is unable to access its own system wide
  configuration. Therefore, an override to access `xdg-config/oxygenrc:ro` is
  necessary. To apply this override system wide, run 
  `flatpak override --filesystem=xdg-config/oxygenrc:ro`.
- Install a flatpak, such as `flatpak install flathub org.kde.kcalc` and test it

## Caveats
- After most appearance settings (like oxygen-settings, color schemes, etc) are
  changed, apps need to be restarted to use the changed settings. This is
  **NOT** a KDE issue. This is a flatpak issue that is by design and will never
  be fixed. Please do not abuse KDE contributors over this issue and do not
  [request](https://bugs.kde.org/show_bug.cgi?id=519870)
  [any senior](https://pointieststick.com/2026/07/19/whos-responsible-for-bug-reports-on-old-software-versions/) [developer](https://discuss.kde.org/t/who-s-responsible-for-bug-reports-on-old-software-versions/48793/).
- The flatpak needs to be rebuilt against **EVERY SINGLE** org.kde.Platform in
  your system to apply the theme to all your apps. If you have 6.8, 6.9, 6.10,
  6.11, 6.12, 5.15-22.08, 5.15-23.08, 5.15-24.08, 5.15-25.08 and 5.15-26.08
  runtimes concurrently installed in your system, you need to build the flatpak
  10 times, once against each runtime, after making appropriate changes to the
  manifest file.
- Beware that different versions of Oxygen (and every single component of KDE)
  require [different versions](https://community.kde.org/Schedules/Plasma_6) of
  Qt and KDE Frameworks. This must be taken care of adapting the manifest of the
  extension against each runtime.
- Ideally, Oxygen should be part of the KDE Runtime. However, that would only
  add Oxygen to future runtime versions and existing runtimes won't be affected.
  Hence the need for this extension.
  
## Known Issues
[Let us know if you find anything else](https://bugs.kde.org/buglist.cgi?component=style&product=Oxygen)
