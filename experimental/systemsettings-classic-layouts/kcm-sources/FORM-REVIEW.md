# Form template review

This is the live [stack order](../src/stack/layouts.cpp) for the 118 local modules. Select a group in **All layouts** to compare it or export only those pages. Click a heading in the sidebar to jump to its first visible entry. Page links below open a representative source file.

| Position | Group | Modules | Scope |
| --- | --- | ---: | --- |
| 1–43 | Adapted forms | 43 | Already using the shared columns in the local preview |
| 44–57 | Page candidates | 14 | A main page, tab or settings panel has a group of labelled fields |
| 58–79 | Detail candidates | 22 | A secondary editor, dialog or details view has suitable rows |
| 80–118 | Other modules | 39 | Primarily lists, galleries, tables, diagrams and reports |

The review covers the local QML and Qt Widgets sources, including pages that require hardware, services or a particular session. A candidate may open on a list or an empty state. A search box, toolbar switch or isolated field alone does not qualify.

Compare **Keyboard** and **Recent Files** to see how QML and Qt Widgets share the same columns around a list. **Screen Edges** keeps its interactive monitor above the form. **Bluetooth** and **Thunderbolt** use full-width device rows with inset content and aligned details.

## Adapted forms

| Layout | Modules |
| --- | --- |
| Compact forms | [Software Update](src/discover/kcm/ui/main.qml), [KRunner Settings](src/plasma-desktop/kcms/runners/krunner/ui/main.qml), [Screen Locking](src/kscreenlocker/kcm/ui/main.qml), [Touchscreen](src/plasma-desktop/kcms/touchscreen/ui/main.qml), [Desktop Session](src/plasma-desktop/kcms/ksmserver/ui/main.qml), [Connection Preferences](src/kio-extras/kcms/netpref/netpref.cpp), [Plasma Renderer](src/plasma-desktop/kcms/qtquicksettings/kcmqtquicksettingswidget.ui), [Proxy](src/kio-extras/kcms/proxy/kproxydlg.ui) |
| Sectioned forms | [Mouse](src/plasma-desktop/kcms/mouse/ui/main.qml), [Touchpad](src/plasma-desktop/kcms/touchpad/ui/main.qml), [General Behavior](src/plasma-desktop/kcms/workspaceoptions/ui/main.qml), [Notifications](src/plasma-workspace/kcms/notifications/ui/main.qml), [Animations](src/kwin/src/kcms/animations/ui/main.qml), [Animations (X11)](src/kwin-x11/src/kcms/animations/ui/main.qml), [Legacy X11 App Support](src/kwin/src/kcms/xwayland/ui/main.qml), [User Feedback](src/plasma-workspace/kcms/feedback/ui/main.qml), [KDE Wallet](src/kwalletmanager/src/konfigurator/walletconfigwidget.ui) |
| Repeated fields | [Locations](src/plasma-desktop/kcms/desktoppaths/ui/main.qml), [Fonts](src/plasma-workspace/kcms/fonts/ui/main.qml), [Default Applications](src/plasma-workspace/kcms/componentchooser/ui/main.qml) |
| Tabbed forms | [Window Behavior](src/kwin/src/kcms/options/ui/main.qml), [Window Behavior (X11)](src/kwin-x11/src/kcms/options/focus.ui), [Power Management](src/powerdevil/kcm/ui/main.qml), [Audio CDs](src/audiocd-kio/kcmaudiocd/audiocdconfig.ui), [CDDB Retrieval](src/libkcddb/kcmcddb/cddbconfigwidget.ui) |
| Display controls | [Display Configuration](src/kscreen/kcm/ui/main.qml), [Gamma](src/kgamma/kcmkgamma/kgamma.cpp), [Night Light](src/plasma-workspace/kcms/nightlight/ui/main.qml), [Day-Night Cycle](src/plasma-workspace/kcms/nighttime/ui/main.qml), [Screen Edges](src/kwin/src/kcms/screenedges/main.ui), [Screen Edges (X11)](src/kwin-x11/src/kcms/screenedges/main.ui) |
| Forms with lists | [Keyboard](src/plasma-desktop/kcms/keyboard/ui/main.qml), [Push Services](src/kunifiedpush/src/kcm/ui/main.qml), [Virtual Desktops](src/kwin/src/kcms/desktop/ui/main.qml), [Virtual Desktops (X11)](src/kwin-x11/src/kcms/desktop/ui/main.qml), [File Search](src/plasma-desktop/kcms/baloo/ui/main.qml), [Recent Files](src/plasma-desktop/kcms/recentFiles/ui/RecentFiles.ui), [Spell Check](src/plasma-desktop/kcms/spellchecking/spellchecking.cpp) |
| System information | [About this System](src/kinfocenter/kcms/about-distro/src/ui/main.qml), [Energy](src/kinfocenter/kcms/energy/ui/main.qml), [Game Controller](src/plasma-desktop/kcms/gamecontroller/ui/main.qml) |
| Device lists | [Bluetooth](src/bluedevil/src/kcm/ui/main.qml), [Thunderbolt](src/plasma-thunderbolt/src/kcm/ui/main.qml) |

## Page candidates

### Standard controls

| Module | Where to use the template |
| --- | --- |
| [Task Switcher](src/kwin/src/kcms/tabbox/main.ui) and [Task Switcher (X11)](src/kwin-x11/src/kcms/tabbox/main.ui) | Use repeated rows for switching order and window filters. Keep the shortcut grid intact. |
| [Compositor](src/kwin-x11/src/kcms/compositing/compositing.ui) | Align startup, speed and thumbnail controls on X11. The page can be empty on Wayland. |
| [Hotspot](src/plasma-nm/kcms/kcm_hotspot/ui/main.qml) | Align the switch and network details. Reuse the columns for the name and password editor. |
| [Energy](src/powerdevil/kcm_mobile/ui/main.qml) | Group the mobile dimming, screen-off and suspend selectors by power state. |

### Visual settings

| Module | Where to use the template |
| --- | --- |
| [Quick Settings](src/plasma-desktop/kcms/landingpage/ui/main.qml) | Align the theme, animation speed and click behaviour groups. Give previews their own row. |
| [Date & Time](src/plasma-desktop/kcms/dateandtime/dateandtime.ui) | Group automatic time and time entry. Leave the calendar, clock and zone map at their natural sizes. |
| [Wallpaper](src/plasma-workspace/kcms/wallpaper/ui/main.qml) | Align the wallpaper type and compatible plugin options. Keep the image chooser wide. |

### Search providers

| Module | Where to use the template |
| --- | --- |
| [Web Search Keywords](src/kio-extras/kcms/webshortcuts/ikwsopts_ui.ui) | Align enable options, default provider and delimiter around the provider tree. |

### Settings panels

| Module | Where to use the template |
| --- | --- |
| [Accessibility](src/plasma-desktop/kcms/access/ui/MouseNavigation.qml) | Use the same columns across the ten settings pages, including bell, mouse navigation and zoom. Keep navigation on the left. |
| [Drawing Tablet](src/plasma-desktop/kcms/tablet/ui/StylusTab.qml) | Group display, stylus and pad options when a tablet is connected. Keep mapping, pressure curves and testing independent. |
| [Users](src/plasma-workspace/kcms/users/src/ui/UserDetailsPage.qml) | Align account details and creation fields beside the user list. |
| [Wi-Fi & Networking](src/plasma-nm/kcms/kcm_connections/qml/ConfigurationDialog.qml) | Share columns across the connection editor tabs and hotspot options. Keep the connections list intact. |

### Read-only fields

| Module | Where to use the template |
| --- | --- |
| [Color Management](src/colord-kde/colord-kcm/ui/ProfileMetaDataView.qml) | Align device ID, scope and mode, plus profile information such as version and colour space. Keep the device tree and metadata list intact. |

## Detail candidates

### Device editors

| Module | Where to use the template |
| --- | --- |
| [Printers](src/print-manager/src/kcm/ui/PrinterSettings.qml) | Group name, location, address and driver settings inside printer setup. |
| [Digital Camera](src/kamera/kcontrol/kameraconfigdialog.cpp) | Align the selectors and checkboxes created from each camera’s configuration. |
| [Wired Network](src/plasma-nm/kcms/kcm_wired_mobile/ui/NetworkSettings.qml) | Align IP address, gateway and DNS rows in the connection editor. |
| [Wi-Fi](src/plasma-nm/kcms/kcm_wifi_mobile/ui/NetworkSettings.qml) | Reuse the wired connection layout for the Wi-Fi network editor. |
| [Cellular Network](src/plasma-nm/kcms/kcm_cellularnetwork/ui/EditProfilePage.qml) | Group profile name, access point and credentials in the cellular profile editor. |

### Rules and tasks

| Module | Where to use the template |
| --- | --- |
| [Window Rules](src/kwin/src/kcms/rules/ui/ValueEditor.qml) and [Window Rules (X11)](src/kwin-x11/src/kcms/rules/ui/ValueEditor.qml) | Use repeated rows for property, policy and value inside a rule. Preserve the rule list and property picker. |
| [Shortcuts](src/plasma-desktop/kcms/keys/ui/main.qml) | Align command and name in Add Command. The shortcut browser has its own layout. |
| [Device Actions](src/plasma-desktop/kcms/solid_actions/ActionEditor.ui) | Align action type, parameter and value in the editor. |
| [Task Scheduler](src/kcron/src/ui/TaskPage.qml) | Group command, timing and environment variable fields in the two editors. Keep task tables separate. |
| [Backups](src/kup/kcm/backupplanwidget.cpp) | Align destination, schedule and interval options in each backup plan. Preserve the source tree. |

### System details

| Module | Where to use the template |
| --- | --- |
| [Activities](src/plasma-desktop/kcms/activities/ui/ActivityEditor.qml) | Use a compact form for name, description and privacy in the activity editor. |
| [Autostart](src/plasma-workspace/kcms/autostart/ui/entry.qml) | Align unit, status and timing details above the log. |
| [File Associations](src/kde-cli-tools/keditfiletype/filetypedetails.cpp) | Align description and filename pattern controls next to the MIME tree. Keep application priority as a list. |
| [Storage Devices](src/kdf/src/kdfconfig.ui) | Group refresh interval and mount preferences in the settings dialog. |
| [Sound](src/plasma-pa/src/kcm/ui/VolumeControlsConfig.qml) | Align volume step and feedback options in the volume controls dialog. Preserve the mixer. |

### Appearance options

| Module | Where to use the template |
| --- | --- |
| [Pointers](src/plasma-workspace/kcms/cursortheme/ui/LaunchFeedbackDialog.qml) | Use a compact form for launch feedback and timeout. |
| [Global Theme](src/plasma-workspace/kcms/lookandfeel/ui/DayNightLookAndFeel.qml) | Group day and night options and the idle delay. Keep the theme gallery and preview. |
| [Application Style](src/plasma-workspace/kcms/style/ui/EffectSettingsPopup.qml) | Align the effects popup and GTK style selector independently of the style gallery. |
| [Window Decorations](src/kwin/src/kcms/decoration/ui/ConfigureTitlebar.qml) and [Window Decorations (X11)](src/kwin-x11/src/kcms/decoration/ui/ConfigureTitlebar.qml) | Group titlebar options. Keep the button placement editor draggable. |
| [Login Screen (SDDM)](src/sddm-kcm/src/ui/Advanced.qml) | Align the automatic login, user and session options on the advanced page. |

## Other modules

| Layout | Modules | Reason |
| --- | --- | --- |
| Gestures | [Touchscreen Gestures](src/kwin/src/kcms/screenedges/touch.ui), [Touchscreen Gestures (X11)](src/kwin-x11/src/kcms/screenedges/touch.ui) | The monitor diagram is the control. There are no timing or tiling rows here. |
| Item lists | [Online Accounts](src/kaccounts-integration/src/kcm/ui/main.qml), [Region & Language](src/plasma-workspace/kcms/region_language/ui/main.qml) | These are navigation and selection lists. A single rename field does not need a form. |
| Settings lists | [KWin Scripts](src/kwin/src/kcms/scripts/ui/main.qml), [KWin Scripts (X11)](src/kwin-x11/src/kcms/scripts/ui/main.qml), [Desktop Effects](src/kwin/src/kcms/effects/ui/main.qml), [Desktop Effects (X11)](src/kwin-x11/src/kcms/effects/ui/main.qml), [Plasma Search](src/plasma-desktop/kcms/runners/plasmasearch/ui/main.qml), [Background Services](src/plasma-desktop/kcms/kded/ui/main.qml) | Controls belong to individual list items. Preserve the connection between each item and its toggle. |
| Preview grids | [Virtual Keyboard](src/kwin/src/kcms/virtualkeyboard/ui/main.qml), [Icons](src/plasma-workspace/kcms/icons/ui/main.qml), [System Sounds](src/plasma-workspace/kcms/soundtheme/ui/main.qml), [Plasma Style](src/plasma-workspace/kcms/desktoptheme/ui/main.qml), [Colors](src/plasma-workspace/kcms/colors/ui/main.qml), [Splash Screen](src/plasma-desktop/kcms/ksplash/ui/main.qml), [Boot Splash Screen](src/plymouth-kcm/src/ui/main.qml) | Keep the gallery and its filters, swatches or single switch. The colour scheme editor runs in a separate program. |
| Split views | [Font Management](src/plasma-workspace/kcms/kfontinst/kcmfontinst/KCmFontInst.cpp), [USB Devices](src/kinfocenter/kcms/usbview/kcmusb.cpp), [Samba Status](src/kinfocenter/kcms/samba/ui/main.qml) | These compare selections with a preview, a generated HTML report or another list. |
| Device policies | [Device Auto-Mount](src/plasma-desktop/solid-device-automounter/kcm/DeviceAutomounterKCM.ui) | The policy checkboxes must line up with table columns for each device. |
| Text reports | [Memory](src/kinfocenter/kcms/memory/ui/main.qml), [CPU](src/kinfocenter/kcms/cpu/ui/main.qml), [Block Devices](src/kinfocenter/kcms/block_devices/ui/main.qml), [Audio](src/kinfocenter/kcms/audio_information/ui/main.qml), [Network Interfaces](src/kinfocenter/kcms/network/ui/main.qml), [PCI](src/kinfocenter/kcms/pci/ui/main.qml), [Interrupts](src/kinfocenter/kcms/interrupts/ui/main.qml), [Sensors](src/kinfocenter/kcms/sensors/ui/main.qml), [Firmware Security](src/kinfocenter/kcms/firmware_security/ui/main.qml), [EDID](src/kinfocenter/kcms/edid/ui/main.qml), [OpenGL (EGL)](src/kinfocenter/kcms/egl/ui/main.qml), [OpenGL (GLX)](src/kinfocenter/kcms/glx/ui/main.qml), [Video Acceleration (VA-API)](src/kinfocenter/kcms/vaapi/ui/main.qml), [Vulkan](src/kinfocenter/kcms/vulkan/ui/main.qml), [OpenCL](src/kinfocenter/kcms/opencl/ui/main.qml), [Window Manager](src/kinfocenter/kcms/kwinsupportinfo/ui/main.qml), [Wayland](src/kinfocenter/kcms/wayland/ui/main.qml), [X-Server](src/kinfocenter/kcms/xserver/ui/main.qml) | Memory uses a selectable report. The remaining pages render command output. |
