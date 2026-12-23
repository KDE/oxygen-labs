// SPDX-License-Identifier: GPL-2.0-or-later
#include "capture.h"
#include <QMap>

using namespace Qt::StringLiterals;

namespace
{
struct LayoutGroup {
    FormFit fit;
    QString name;
    QStringList ids;
};

// Order by where the shared form can be used, then by layout. Include
// controls hidden behind device checks, tabs and secondary editors.
const QList<LayoutGroup> groups {
    { FormFit::Adapted, u"Compact forms"_s, {
        u"kcm_updates"_s, u"kcm_krunnersettings"_s, u"kcm_screenlocker"_s, u"kcm_touchscreen"_s, u"kcm_smserver"_s,
        u"kcm_netpref"_s, u"kcm_qtquicksettings"_s, u"kcm_proxy"_s
    } },
    { FormFit::Adapted, u"Sectioned forms"_s, {
        u"kcm_mouse"_s, u"kcm_touchpad"_s, u"kcm_workspace"_s, u"kcm_notifications"_s, u"kcm_animations"_s,
        u"kcm_animations_x11"_s, u"kcm_kwinxwayland"_s, u"kcm_feedback"_s, u"kcm_landingpage"_s, u"kcm_kwallet"_s, u"kcm_kwallet5"_s
    } },
    { FormFit::Adapted, u"Repeated fields"_s, {
        u"kcm_desktoppaths"_s, u"kcm_fonts"_s, u"kcm_componentchooser"_s
    } },
    { FormFit::Adapted, u"Tabbed forms"_s, {
        u"kcm_kwinoptions"_s, u"kcm_kwinoptions_x11"_s, u"kcm_powerdevilprofilesconfig"_s, u"kcm_audiocd"_s, u"kcm_cddb"_s
    } },
    { FormFit::Adapted, u"Display controls"_s, {
        u"kcm_kscreen"_s, u"kcm_kgamma"_s, u"kcm_nightlight"_s, u"kcm_nighttime"_s,
        u"kcm_kwinscreenedges"_s, u"kcm_kwinscreenedges_x11"_s
    } },
    { FormFit::Adapted, u"Forms with lists"_s, {
        u"kcm_keyboard"_s, u"kcm_push_notifications"_s, u"kcm_kwin_virtualdesktops"_s,
        u"kcm_kwin_virtualdesktops_x11"_s, u"kcm_baloofile"_s, u"kcm_recentFiles"_s, u"kcm_spellchecking"_s
    } },
    { FormFit::Adapted, u"System information"_s, {
        u"kcm_about-distro"_s, u"kcm_energyinfo"_s, u"kcm_gamecontroller"_s
    } },
    { FormFit::Adapted, u"Device lists"_s, {
        u"kcm_bluetooth"_s, u"kcm_bolt"_s
    } },

    { FormFit::Page, u"Standard controls"_s, {
        u"kcm_kwintabbox"_s, u"kcm_kwintabbox_x11"_s, u"kwincompositing"_s, u"kcm_mobile_hotspot"_s, u"kcm_mobile_power"_s
    } },
    { FormFit::Page, u"Visual settings"_s, {
        u"kcm_clock"_s, u"kcm_wallpaper"_s
    } },
    { FormFit::Page, u"Search providers"_s, {
        u"kcm_webshortcuts"_s
    } },
    { FormFit::Page, u"Settings panels"_s, {
        u"kcm_access"_s, u"kcm_tablet"_s, u"kcm_users"_s, u"kcm_networkmanagement"_s
    } },
    { FormFit::Page, u"Read-only fields"_s, {
        u"kcm_colord"_s
    } },

    { FormFit::Detail, u"Device editors"_s, {
        u"kcm_printer_manager"_s, u"kcm_kamera"_s, u"kcm_mobile_wired"_s, u"kcm_mobile_wifi"_s, u"kcm_cellular_network"_s
    } },
    { FormFit::Detail, u"Rules and tasks"_s, {
        u"kcm_kwinrules"_s, u"kcm_kwinrules_x11"_s, u"kcm_keys"_s, u"kcm_solid_actions"_s, u"kcm_cron"_s,
        u"kcm_kup"_s
    } },
    { FormFit::Detail, u"System details"_s, {
        u"kcm_activities"_s, u"kcm_autostart"_s, u"kcm_filetypes"_s, u"kcm_kdf"_s, u"kcm_pulseaudio"_s
    } },
    { FormFit::Detail, u"Appearance options"_s, {
        u"kcm_cursortheme"_s, u"kcm_lookandfeel"_s, u"kcm_style"_s, u"kcm_kwindecoration"_s,
        u"kcm_kwindecoration_x11"_s, u"kcm_sddm"_s
    } },

    { FormFit::Other, u"Gestures"_s, {
        u"kcm_kwintouchscreen"_s, u"kcm_kwintouchscreen_x11"_s
    } },
    { FormFit::Other, u"Item lists"_s, {
        u"kcm_kaccounts"_s, u"kcm_regionandlang"_s
    } },
    { FormFit::Other, u"Settings lists"_s, {
        u"kcm_kwin_scripts"_s, u"kcm_kwin_scripts_x11"_s, u"kcm_kwin_effects"_s, u"kcm_kwin_effects_x11"_s,
        u"kcm_plasmasearch"_s, u"kcm_kded"_s
    } },
    { FormFit::Other, u"Preview grids"_s, {
        u"kcm_virtualkeyboard"_s, u"kcm_icons"_s, u"kcm_soundtheme"_s, u"kcm_desktoptheme"_s, u"kcm_colors"_s,
        u"kcm_splashscreen"_s, u"kcm_plymouth"_s
    } },
    { FormFit::Other, u"Split views"_s, {
        u"kcm_fontinst"_s, u"kcm_usb"_s, u"kcm_samba"_s
    } },
    { FormFit::Other, u"Device policies"_s, {
        u"kcm_device_automounter"_s
    } },
    { FormFit::Other, u"Text reports"_s, {
        u"kcm_memory"_s, u"kcm_cpu"_s, u"kcm_block_devices"_s, u"kcm_audio_information"_s, u"kcm_network"_s,
        u"kcm_pci"_s, u"kcm_interrupts"_s, u"kcm_sensors"_s, u"kcm_firmware_security"_s, u"kcm_edid"_s,
        u"kcm_egl"_s, u"kcm_glx"_s, u"kcm_vaapi"_s, u"kcm_vulkan"_s, u"kcm_opencl"_s, u"kcm_kwinsupportinfo"_s,
        u"kcm_wayland"_s, u"kcm_xserver"_s
    } },
};
}

FormFit Panel::formFit() const
{
    // Older captures keep their original order and section names.
    for (const auto &group : groups)
        if (group.ids.contains(id))
            return group.fit;
    return FormFit::Other;
}

QList<Panel> byLayout(QMap<QString, Panel> modules)
{
    QList<Panel> result;
    result.reserve(modules.size());
    for (const auto &group : groups) {
        for (const auto &id : group.ids) {
            if (!modules.contains(id))
                continue;
            auto panel = modules.take(id);
            panel.section = group.name;
            result.append(std::move(panel));
        }
    }

    // Keep new or third-party modules visible in a stable order.
    for (auto &panel : modules) {
        panel.section = u"Other layouts"_s;
        result.append(std::move(panel));
    }
    return result;
}
