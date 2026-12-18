# KCM layout files

The 118 modules appear in their original source groups. See the [form template review](FORM-REVIEW.md) for the current preview order. Open a file to edit the layout or follow the module ID to its folder. Screen Edges and Touchscreen Gestures share a folder within each KWin version.

## Compact forms

| Page | Layout files | Main component | Module folder |
| --- | --- | --- | --- |
| Software Update | [main.qml](src/discover/kcm/ui/main.qml) | SimpleKCM | [kcm_updates](src/discover/kcm) |
| KRunner Settings | [main.qml](src/plasma-desktop/kcms/runners/krunner/ui/main.qml) | SimpleKCM | [kcm_krunnersettings](src/plasma-desktop/kcms/runners/krunner) |
| Screen Locking | [main.qml](src/kscreenlocker/kcm/ui/main.qml) | SimpleKCM | [kcm_screenlocker](src/kscreenlocker/kcm) |
| Touchscreen | [main.qml](src/plasma-desktop/kcms/touchscreen/ui/main.qml) | SimpleKCM | [kcm_touchscreen](src/plasma-desktop/kcms/touchscreen) |
| Desktop Session | [main.qml](src/plasma-desktop/kcms/ksmserver/ui/main.qml) | SimpleKCM | [kcm_smserver](src/plasma-desktop/kcms/ksmserver) |
| Connection Preferences | [netpref.cpp](src/kio-extras/kcms/netpref/netpref.cpp) | Qt Widgets | [kcm_netpref](src/kio-extras/kcms/netpref) |
| Plasma Renderer | [kcmqtquicksettingswidget.ui](src/plasma-desktop/kcms/qtquicksettings/kcmqtquicksettingswidget.ui), [kcmqtquicksettings.cpp](src/plasma-desktop/kcms/qtquicksettings/kcmqtquicksettings.cpp) | Qt Widgets | [kcm_qtquicksettings](src/plasma-desktop/kcms/qtquicksettings) |
| Proxy | [kproxydlg.ui](src/kio-extras/kcms/proxy/kproxydlg.ui), [kproxydlg.cpp](src/kio-extras/kcms/proxy/kproxydlg.cpp) | Qt Widgets | [kcm_proxy](src/kio-extras/kcms/proxy) |

## Sectioned forms

| Page | Layout files | Main component | Module folder |
| --- | --- | --- | --- |
| Mouse | [main.qml](src/plasma-desktop/kcms/mouse/ui/main.qml) | SimpleKCM | [kcm_mouse](src/plasma-desktop/kcms/mouse) |
| Touchpad | [main.qml](src/plasma-desktop/kcms/touchpad/ui/main.qml) | SimpleKCM | [kcm_touchpad](src/plasma-desktop/kcms/touchpad) |
| General Behavior | [main.qml](src/plasma-desktop/kcms/workspaceoptions/ui/main.qml) | SimpleKCM | [kcm_workspace](src/plasma-desktop/kcms/workspaceoptions) |
| Notifications | [main.qml](src/plasma-workspace/kcms/notifications/ui/main.qml) | SimpleKCM | [kcm_notifications](src/plasma-workspace/kcms/notifications) |
| Animations | [main.qml](src/kwin/src/kcms/animations/ui/main.qml) | SimpleKCM | [kcm_animations](src/kwin/src/kcms/animations) |
| Animations (X11) | [main.qml](src/kwin-x11/src/kcms/animations/ui/main.qml) | SimpleKCM | [kcm_animations_x11](src/kwin-x11/src/kcms/animations) |
| Legacy X11 App Support | [main.qml](src/kwin/src/kcms/xwayland/ui/main.qml) | SimpleKCM | [kcm_kwinxwayland](src/kwin/src/kcms/xwayland) |
| User Feedback | [main.qml](src/plasma-workspace/kcms/feedback/ui/main.qml) | SimpleKCM | [kcm_feedback](src/plasma-workspace/kcms/feedback) |
| KDE Wallet | [walletconfigwidget.ui](src/kwalletmanager/src/konfigurator/walletconfigwidget.ui), [konfigurator.cpp](src/kwalletmanager/src/konfigurator/konfigurator.cpp) | Qt Widgets | [kcm_kwallet5](src/kwalletmanager/src/konfigurator) |

## Repeated fields

| Page | Layout files | Main component | Module folder |
| --- | --- | --- | --- |
| Locations | [main.qml](src/plasma-desktop/kcms/desktoppaths/ui/main.qml) | SimpleKCM | [kcm_desktoppaths](src/plasma-desktop/kcms/desktoppaths) |
| Fonts | [main.qml](src/plasma-workspace/kcms/fonts/ui/main.qml) | SimpleKCM | [kcm_fonts](src/plasma-workspace/kcms/fonts) |
| Default Applications | [main.qml](src/plasma-workspace/kcms/componentchooser/ui/main.qml) | SimpleKCM | [kcm_componentchooser](src/plasma-workspace/kcms/componentchooser) |

## Tabbed forms

| Page | Layout files | Main component | Module folder |
| --- | --- | --- | --- |
| Window Behavior | [main.qml](src/kwin/src/kcms/options/ui/main.qml) | SimpleKCM | [kcm_kwinoptions](src/kwin/src/kcms/options) |
| Window Behavior (X11) | [focus.ui](src/kwin-x11/src/kcms/options/focus.ui), [mouse.ui](src/kwin-x11/src/kcms/options/mouse.ui), [moving.ui](src/kwin-x11/src/kcms/options/moving.ui), [actions.ui](src/kwin-x11/src/kcms/options/actions.ui), [advanced.ui](src/kwin-x11/src/kcms/options/advanced.ui) | Qt Widgets | [kcm_kwinoptions_x11](src/kwin-x11/src/kcms/options) |
| Power Management | [main.qml](src/powerdevil/kcm/ui/main.qml) | AbstractKCM | [kcm_powerdevilprofilesconfig](src/powerdevil/kcm) |
| Task Switcher | [main.ui](src/kwin/src/kcms/tabbox/main.ui), [main.cpp](src/kwin/src/kcms/tabbox/main.cpp) | Qt Widgets | [kcm_kwintabbox](src/kwin/src/kcms/tabbox) |
| Task Switcher (X11) | [main.ui](src/kwin-x11/src/kcms/tabbox/main.ui), [main.cpp](src/kwin-x11/src/kcms/tabbox/main.cpp) | Qt Widgets | [kcm_kwintabbox_x11](src/kwin-x11/src/kcms/tabbox) |
| Audio CDs | [audiocdconfig.ui](src/audiocd-kio/kcmaudiocd/audiocdconfig.ui), [kcmaudiocd.cpp](src/audiocd-kio/kcmaudiocd/kcmaudiocd.cpp) | Qt Widgets | [kcm_audiocd](src/audiocd-kio/kcmaudiocd) |
| CDDB Retrieval | [cddbconfigwidget.ui](src/libkcddb/kcmcddb/cddbconfigwidget.ui), [kcmcddb.cpp](src/libkcddb/kcmcddb/kcmcddb.cpp) | Qt Widgets | [kcm_cddb](src/libkcddb/kcmcddb) |
| Date & Time | [dateandtime.ui](src/plasma-desktop/kcms/dateandtime/dateandtime.ui), [main.qml](src/plasma-desktop/kcms/dateandtime/ui/main.qml), [dtime.cpp](src/plasma-desktop/kcms/dateandtime/dtime.cpp) | Qt Widgets + QML | [kcm_clock](src/plasma-desktop/kcms/dateandtime) |

## Visual controls

| Page | Layout files | Main component | Module folder |
| --- | --- | --- | --- |
| Touchscreen Gestures | [touch.ui](src/kwin/src/kcms/screenedges/touch.ui), [touch.cpp](src/kwin/src/kcms/screenedges/touch.cpp) | Qt Widgets | [kcm_kwintouchscreen](src/kwin/src/kcms/screenedges) |
| Touchscreen Gestures (X11) | [touch.ui](src/kwin-x11/src/kcms/screenedges/touch.ui), [touch.cpp](src/kwin-x11/src/kcms/screenedges/touch.cpp) | Qt Widgets | [kcm_kwintouchscreen_x11](src/kwin-x11/src/kcms/screenedges) |
| Screen Edges | [main.ui](src/kwin/src/kcms/screenedges/main.ui), [main.cpp](src/kwin/src/kcms/screenedges/main.cpp) | Qt Widgets | [kcm_kwinscreenedges](src/kwin/src/kcms/screenedges) |
| Screen Edges (X11) | [main.ui](src/kwin-x11/src/kcms/screenedges/main.ui), [main.cpp](src/kwin-x11/src/kcms/screenedges/main.cpp) | Qt Widgets | [kcm_kwinscreenedges_x11](src/kwin-x11/src/kcms/screenedges) |
| Display Configuration | [main.qml](src/kscreen/kcm/ui/main.qml) | AbstractKCM | [kcm_kscreen](src/kscreen/kcm) |
| Gamma | [kgamma.cpp](src/kgamma/kcmkgamma/kgamma.cpp) | Qt Widgets | [kcm_kgamma](src/kgamma/kcmkgamma) |
| Night Light | [main.qml](src/plasma-workspace/kcms/nightlight/ui/main.qml) | SimpleKCM | [kcm_nightlight](src/plasma-workspace/kcms/nightlight) |
| Day-Night Cycle | [main.qml](src/plasma-workspace/kcms/nighttime/ui/main.qml) | SimpleKCM | [kcm_nighttime](src/plasma-workspace/kcms/nighttime) |
| Quick Settings | [main.qml](src/plasma-desktop/kcms/landingpage/ui/main.qml) | SimpleKCM | [kcm_landingpage](src/plasma-desktop/kcms/landingpage) |

## Forms with lists

| Page | Layout files | Main component | Module folder |
| --- | --- | --- | --- |
| Keyboard | [main.qml](src/plasma-desktop/kcms/keyboard/ui/main.qml) | ScrollViewKCM | [kcm_keyboard](src/plasma-desktop/kcms/keyboard) |
| Push Services | [main.qml](src/kunifiedpush/src/kcm/ui/main.qml) | ScrollViewKCM | [kcm_push_notifications](src/kunifiedpush/src/kcm) |
| Virtual Desktops | [main.qml](src/kwin/src/kcms/desktop/ui/main.qml) | ScrollViewKCM | [kcm_kwin_virtualdesktops](src/kwin/src/kcms/desktop) |
| Virtual Desktops (X11) | [main.qml](src/kwin-x11/src/kcms/desktop/ui/main.qml) | ScrollViewKCM | [kcm_kwin_virtualdesktops_x11](src/kwin-x11/src/kcms/desktop) |
| File Search | [main.qml](src/plasma-desktop/kcms/baloo/ui/main.qml) | ScrollViewKCM | [kcm_baloofile](src/plasma-desktop/kcms/baloo) |
| Recent Files | [kcm_recentFiles.cpp](src/plasma-desktop/kcms/recentFiles/kcm_recentFiles.cpp) | Qt Widgets | [kcm_recentFiles](src/plasma-desktop/kcms/recentFiles) |
| Spell Check | [configui.ui](shared/sonnet/src/ui/configui.ui), [spellchecking.cpp](src/plasma-desktop/kcms/spellchecking/spellchecking.cpp) | Qt Widgets | [kcm_spellchecking](src/plasma-desktop/kcms/spellchecking) |

## Item lists

| Page | Layout files | Main component | Module folder |
| --- | --- | --- | --- |
| Online Accounts | [main.qml](src/kaccounts-integration/src/kcm/ui/main.qml) | ScrollViewKCM | [kcm_kaccounts](src/kaccounts-integration/src/kcm) |
| Activities | [main.qml](src/plasma-desktop/kcms/activities/ui/main.qml) | ScrollViewKCM | [kcm_activities](src/plasma-desktop/kcms/activities) |
| Bluetooth | [main.qml](src/bluedevil/src/kcm/ui/main.qml) | ScrollViewKCM | [kcm_bluetooth](src/bluedevil/src/kcm) |
| Thunderbolt | [main.qml](src/plasma-thunderbolt/src/kcm/ui/main.qml) | ScrollViewKCM | [kcm_bolt](src/plasma-thunderbolt/src/kcm) |
| Printers | [main.qml](src/print-manager/src/kcm/ui/main.qml) | ScrollViewKCM | [kcm_printer_manager](src/print-manager/src/kcm) |
| Digital Camera | [kamera.cpp](src/kamera/kcontrol/kamera.cpp) | Qt Widgets | [kcm_kamera](src/kamera/kcontrol) |
| Window Rules | [main.qml](src/kwin/src/kcms/rules/ui/main.qml) | ScrollViewKCM | [kcm_kwinrules](src/kwin/src/kcms/rules) |
| Window Rules (X11) | [main.qml](src/kwin-x11/src/kcms/rules/ui/main.qml) | ScrollViewKCM | [kcm_kwinrules_x11](src/kwin-x11/src/kcms/rules) |
| Autostart | [main.qml](src/plasma-workspace/kcms/autostart/ui/main.qml) | ScrollViewKCM | [kcm_autostart](src/plasma-workspace/kcms/autostart) |

## Settings lists

| Page | Layout files | Main component | Module folder |
| --- | --- | --- | --- |
| KWin Scripts | [main.qml](src/kwin/src/kcms/scripts/ui/main.qml) | ScrollViewKCM | [kcm_kwin_scripts](src/kwin/src/kcms/scripts) |
| KWin Scripts (X11) | [main.qml](src/kwin-x11/src/kcms/scripts/ui/main.qml) | ScrollViewKCM | [kcm_kwin_scripts_x11](src/kwin-x11/src/kcms/scripts) |
| Desktop Effects | [main.qml](src/kwin/src/kcms/effects/ui/main.qml) | ScrollViewKCM | [kcm_kwin_effects](src/kwin/src/kcms/effects) |
| Desktop Effects (X11) | [main.qml](src/kwin-x11/src/kcms/effects/ui/main.qml) | ScrollViewKCM | [kcm_kwin_effects_x11](src/kwin-x11/src/kcms/effects) |
| Plasma Search | [main.qml](src/plasma-desktop/kcms/runners/plasmasearch/ui/main.qml) | ScrollViewKCM | [kcm_plasmasearch](src/plasma-desktop/kcms/runners/plasmasearch) |
| Background Services | [main.qml](src/plasma-desktop/kcms/kded/ui/main.qml) | ScrollViewKCM | [kcm_kded](src/plasma-desktop/kcms/kded) |
| Sound | [main.qml](src/plasma-pa/src/kcm/ui/main.qml) | ScrollViewKCM | [kcm_pulseaudio](src/plasma-pa/src/kcm) |
| Region & Language | [main.qml](src/plasma-workspace/kcms/region_language/ui/main.qml) | ScrollViewKCM | [kcm_regionandlang](src/plasma-workspace/kcms/region_language) |

## Cards and rows

| Page | Layout files | Main component | Module folder |
| --- | --- | --- | --- |
| Wired Network | [main.qml](src/plasma-nm/kcms/kcm_wired_mobile/ui/main.qml) | SimpleKCM | [kcm_mobile_wired](src/plasma-nm/kcms/kcm_wired_mobile) |
| Wi-Fi | [main.qml](src/plasma-nm/kcms/kcm_wifi_mobile/ui/main.qml) | SimpleKCM | [kcm_mobile_wifi](src/plasma-nm/kcms/kcm_wifi_mobile) |
| Hotspot | [main.qml](src/plasma-nm/kcms/kcm_hotspot/ui/main.qml) | SimpleKCM | [kcm_mobile_hotspot](src/plasma-nm/kcms/kcm_hotspot) |
| Energy | [main.qml](src/powerdevil/kcm_mobile/ui/main.qml) | SimpleKCM | [kcm_mobile_power](src/powerdevil/kcm_mobile) |
| Backups | [kupkcm.cpp](src/kup/kcm/kupkcm.cpp) | Qt Widgets | [kcm_kup](src/kup/kcm) |

## Preview grids

| Page | Layout files | Main component | Module folder |
| --- | --- | --- | --- |
| Virtual Keyboard | [main.qml](src/kwin/src/kcms/virtualkeyboard/ui/main.qml) | GridViewKCM | [kcm_virtualkeyboard](src/kwin/src/kcms/virtualkeyboard) |
| Icons | [main.qml](src/plasma-workspace/kcms/icons/ui/main.qml) | GridViewKCM | [kcm_icons](src/plasma-workspace/kcms/icons) |
| Pointers | [main.qml](src/plasma-workspace/kcms/cursortheme/ui/main.qml) | GridViewKCM | [kcm_cursortheme](src/plasma-workspace/kcms/cursortheme) |
| System Sounds | [main.qml](src/plasma-workspace/kcms/soundtheme/ui/main.qml) | GridViewKCM | [kcm_soundtheme](src/plasma-workspace/kcms/soundtheme) |
| Plasma Style | [main.qml](src/plasma-workspace/kcms/desktoptheme/ui/main.qml) | GridViewKCM | [kcm_desktoptheme](src/plasma-workspace/kcms/desktoptheme) |
| Global Theme | [main.qml](src/plasma-workspace/kcms/lookandfeel/ui/main.qml) | AbstractKCM | [kcm_lookandfeel](src/plasma-workspace/kcms/lookandfeel) |
| Colors | [main.qml](src/plasma-workspace/kcms/colors/ui/main.qml) | GridViewKCM | [kcm_colors](src/plasma-workspace/kcms/colors) |
| Application Style | [main.qml](src/plasma-workspace/kcms/style/ui/main.qml) | GridViewKCM | [kcm_style](src/plasma-workspace/kcms/style) |
| Window Decorations | [main.qml](src/kwin/src/kcms/decoration/ui/main.qml) | AbstractKCM | [kcm_kwindecoration](src/kwin/src/kcms/decoration) |
| Window Decorations (X11) | [main.qml](src/kwin-x11/src/kcms/decoration/ui/main.qml) | AbstractKCM | [kcm_kwindecoration_x11](src/kwin-x11/src/kcms/decoration) |
| Splash Screen | [main.qml](src/plasma-desktop/kcms/ksplash/ui/main.qml) | GridViewKCM | [kcm_splashscreen](src/plasma-desktop/kcms/ksplash) |
| Login Screen (SDDM) | [main.qml](src/sddm-kcm/src/ui/main.qml) | GridViewKCM | [kcm_sddm](src/sddm-kcm/src) |
| Boot Splash Screen | [main.qml](src/plymouth-kcm/src/ui/main.qml) | GridViewKCM | [kcm_plymouth](src/plymouth-kcm/src) |
| Wallpaper | [main.qml](src/plasma-workspace/kcms/wallpaper/ui/main.qml) | ScrollablePage | [kcm_wallpaper](src/plasma-workspace/kcms/wallpaper) |

## Split views

| Page | Layout files | Main component | Module folder |
| --- | --- | --- | --- |
| Accessibility | [main.qml](src/plasma-desktop/kcms/access/ui/main.qml) | AbstractKCM | [kcm_access](src/plasma-desktop/kcms/access) |
| Users | [main.qml](src/plasma-workspace/kcms/users/src/ui/main.qml) | ScrollViewKCM | [kcm_users](src/plasma-workspace/kcms/users/src) |
| Shortcuts | [main.qml](src/plasma-desktop/kcms/keys/ui/main.qml) | AbstractKCM | [kcm_keys](src/plasma-desktop/kcms/keys) |
| Wi-Fi & Networking | [kcm.ui](src/plasma-nm/kcms/kcm_connections/kcm.ui), [kcm.cpp](src/plasma-nm/kcms/kcm_connections/kcm.cpp) | Qt Widgets | [kcm_networkmanagement](src/plasma-nm/kcms/kcm_connections) |
| File Associations | [filetypesview.cpp](src/kde-cli-tools/keditfiletype/filetypesview.cpp) | Qt Widgets | [kcm_filetypes](src/kde-cli-tools/keditfiletype) |
| Font Management | [KCmFontInst.cpp](src/plasma-workspace/kcms/kfontinst/kcmfontinst/KCmFontInst.cpp) | Qt Widgets | [kcm_fontinst](src/plasma-workspace/kcms/kfontinst/kcmfontinst) |
| USB Devices | [kcmusb.cpp](src/kinfocenter/kcms/usbview/kcmusb.cpp) | Qt Widgets | [kcm_usb](src/kinfocenter/kcms/usbview) |
| Samba Status | [main.qml](src/kinfocenter/kcms/samba/ui/main.qml) | AbstractKCM | [kcm_samba](src/kinfocenter/kcms/samba) |

## Tables and trees

| Page | Layout files | Main component | Module folder |
| --- | --- | --- | --- |
| Storage Devices | [kdfwidget.cpp](src/kdf/src/kdfwidget.cpp), [kcmdf.cpp](src/kdf/src/kcmdf.cpp) | Qt Widgets | [kcm_kdf](src/kdf/src) |
| Device Auto-Mount | [DeviceAutomounterKCM.ui](src/plasma-desktop/solid-device-automounter/kcm/DeviceAutomounterKCM.ui), [DeviceAutomounterKCM.cpp](src/plasma-desktop/solid-device-automounter/kcm/DeviceAutomounterKCM.cpp) | Qt Widgets | [kcm_device_automounter](src/plasma-desktop/solid-device-automounter/kcm) |
| Device Actions | [SolidActions.ui](src/plasma-desktop/kcms/solid_actions/SolidActions.ui), [SolidActions.cpp](src/plasma-desktop/kcms/solid_actions/SolidActions.cpp) | Qt Widgets | [kcm_solid_actions](src/plasma-desktop/kcms/solid_actions) |
| Color Management | [main.qml](src/colord-kde/colord-kcm/ui/main.qml) | AbstractKCM | [kcm_colord](src/colord-kde/colord-kcm) |
| Web Search Keywords | [ikwsopts_ui.ui](src/kio-extras/kcms/webshortcuts/ikwsopts_ui.ui), [ikwsopts.cpp](src/kio-extras/kcms/webshortcuts/ikwsopts.cpp) | Qt Widgets | [kcm_webshortcuts](src/kio-extras/kcms/webshortcuts) |
| Task Scheduler | [main.qml](src/kcron/src/ui/main.qml) | AbstractKCM | [kcm_cron](src/kcron/src) |

## Status and charts

| Page | Layout files | Main component | Module folder |
| --- | --- | --- | --- |
| About this System | [main.qml](src/kinfocenter/kcms/about-distro/src/ui/main.qml) | SimpleKCM | [kcm_about-distro](src/kinfocenter/kcms/about-distro/src) |
| Memory | [main.qml](src/kinfocenter/kcms/memory/ui/main.qml) | SimpleKCM | [kcm_memory](src/kinfocenter/kcms/memory) |
| Energy | [main.qml](src/kinfocenter/kcms/energy/ui/main.qml) | SimpleKCM | [kcm_energyinfo](src/kinfocenter/kcms/energy) |

## Text reports

| Page | Layout files | Main component | Module folder |
| --- | --- | --- | --- |
| CPU | [main.qml](src/kinfocenter/kcms/cpu/ui/main.qml) | CommandOutputKCM | [kcm_cpu](src/kinfocenter/kcms/cpu) |
| Block Devices | [main.qml](src/kinfocenter/kcms/block_devices/ui/main.qml) | CommandOutputKCM | [kcm_block_devices](src/kinfocenter/kcms/block_devices) |
| Audio | [main.qml](src/kinfocenter/kcms/audio_information/ui/main.qml) | CommandOutputKCM | [kcm_audio_information](src/kinfocenter/kcms/audio_information) |
| Network Interfaces | [main.qml](src/kinfocenter/kcms/network/ui/main.qml) | CommandOutputKCM | [kcm_network](src/kinfocenter/kcms/network) |
| PCI | [main.qml](src/kinfocenter/kcms/pci/ui/main.qml) | CommandOutputKCM | [kcm_pci](src/kinfocenter/kcms/pci) |
| Interrupts | [main.qml](src/kinfocenter/kcms/interrupts/ui/main.qml) | CommandOutputKCM | [kcm_interrupts](src/kinfocenter/kcms/interrupts) |
| Sensors | [main.qml](src/kinfocenter/kcms/sensors/ui/main.qml) | CommandOutputKCM | [kcm_sensors](src/kinfocenter/kcms/sensors) |
| Firmware Security | [main.qml](src/kinfocenter/kcms/firmware_security/ui/main.qml) | CommandOutputKCM | [kcm_firmware_security](src/kinfocenter/kcms/firmware_security) |
| EDID | [main.qml](src/kinfocenter/kcms/edid/ui/main.qml) | CommandOutputKCM | [kcm_edid](src/kinfocenter/kcms/edid) |
| OpenGL (EGL) | [main.qml](src/kinfocenter/kcms/egl/ui/main.qml) | CommandOutputKCM | [kcm_egl](src/kinfocenter/kcms/egl) |
| OpenGL (GLX) | [main.qml](src/kinfocenter/kcms/glx/ui/main.qml) | CommandOutputKCM | [kcm_glx](src/kinfocenter/kcms/glx) |
| Video Acceleration (VA-API) | [main.qml](src/kinfocenter/kcms/vaapi/ui/main.qml) | CommandOutputKCM | [kcm_vaapi](src/kinfocenter/kcms/vaapi) |
| Vulkan | [main.qml](src/kinfocenter/kcms/vulkan/ui/main.qml) | CommandOutputKCM | [kcm_vulkan](src/kinfocenter/kcms/vulkan) |
| OpenCL | [main.qml](src/kinfocenter/kcms/opencl/ui/main.qml) | CommandOutputKCM | [kcm_opencl](src/kinfocenter/kcms/opencl) |
| Window Manager | [main.qml](src/kinfocenter/kcms/kwinsupportinfo/ui/main.qml) | CommandOutputKCM | [kcm_kwinsupportinfo](src/kinfocenter/kcms/kwinsupportinfo) |
| Wayland | [main.qml](src/kinfocenter/kcms/wayland/ui/main.qml) | CommandOutputKCM | [kcm_wayland](src/kinfocenter/kcms/wayland) |
| X-Server | [main.qml](src/kinfocenter/kcms/xserver/ui/main.qml) | CommandOutputKCM | [kcm_xserver](src/kinfocenter/kcms/xserver) |

## Empty states

| Page | Layout files | Main component | Module folder |
| --- | --- | --- | --- |
| Game Controller | [main.qml](src/plasma-desktop/kcms/gamecontroller/ui/main.qml) | SimpleKCM | [kcm_gamecontroller](src/plasma-desktop/kcms/gamecontroller) |
| Drawing Tablet | [main.qml](src/plasma-desktop/kcms/tablet/ui/main.qml) | SimpleKCM | [kcm_tablet](src/plasma-desktop/kcms/tablet) |
| Cellular Network | [main.qml](src/plasma-nm/kcms/kcm_cellularnetwork/ui/main.qml) | SimpleKCM | [kcm_cellular_network](src/plasma-nm/kcms/kcm_cellularnetwork) |
| Compositor | [compositing.ui](src/kwin-x11/src/kcms/compositing/compositing.ui), [main.cpp](src/kwin-x11/src/kcms/compositing/main.cpp) | Qt Widgets | [kwincompositing](src/kwin-x11/src/kcms/compositing) |
