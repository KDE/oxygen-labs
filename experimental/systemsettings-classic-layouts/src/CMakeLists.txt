# SPDX-License-Identifier: GPL-2.0-or-later
add_executable(${PROJECT_NAME})
ecm_add_qml_module(${PROJECT_NAME} URI org.kde.oxygen.systemsettings GENERATE_PLUGIN_SOURCE)
ecm_qt_declare_logging_category(${PROJECT_NAME}
    HEADER systemsettings_app_debug.h
    IDENTIFIER SYSTEMSETTINGS_APP_LOG
    CATEGORY_NAME org.kde.oxygen.systemsettings
)
ki18n_wrap_ui(${PROJECT_NAME} externalModule.ui)
kconfig_target_kcfg_file(${PROJECT_NAME} FILE systemsettings-config.kcfg CLASS_NAME Settings MUTATORS)
target_sources(${PROJECT_NAME} PRIVATE
    main.cpp
    ClassicNavigation.cpp ClassicNavigation.h
    GroupSettings.cpp GroupSettings.h
    SettingsBase.cpp SettingsBase.h
    SidebarMode.cpp SidebarMode.h
    ExternalAppModule.cpp ExternalAppModule.h
    MenuItem.cpp MenuItem.h
    MenuModel.cpp MenuModel.h
    MenuProxyModel.cpp MenuProxyModel.h
    ModuleView.cpp ModuleView.h
    kcmmetadatahelpers.h
    stack/widgetform.cpp stack/widgetform.h stack/audioform.cpp stack/panelform.cpp
)
ecm_target_qml_sources(${PROJECT_NAME} SOURCES
    CategoriesPage.qml CategoryItem.qml HamburgerMenuButton.qml
    IconHeader.qml IconGrid.qml GroupSidebar.qml QuickSwitch.qml BluetoothSwitch.qml
    NetworkSwitch.qml SoundSwitch.qml ThunderboltSwitch.qml
    IntroPage.qml Main.qml SideBarItem.qml SidebarHeading.qml SubCategoryPage.qml
    RESOURCES images/plasma-logo.svg
)
ecm_finalize_qml_module(${PROJECT_NAME})

# Group overviews are part of the shell even when installed KCM forms are used.
set(forms "${CMAKE_CURRENT_SOURCE_DIR}/../kcm-sources/templates")
qt_add_resources(${PROJECT_NAME} group-overviews
    PREFIX "/oxygen/group" BASE "${forms}"
    FILES "${forms}/GroupOverview.qml" "${forms}/FormMetrics.qml" "${forms}/FormArtwork.qml"
          "${forms}/FormHeading.qml" "${forms}/EtchedSeparator.qml"
)

set(nighttime "${CMAKE_CURRENT_SOURCE_DIR}/../kcm-sources/src/plasma-workspace/kcms/nighttime/ui")
qt_add_resources(${PROJECT_NAME} group-time-field
    PREFIX "/oxygen/group" BASE "${nighttime}" FILES "${nighttime}/TimeField.qml"
)

file(RELATIVE_PATH data_from_bin "${KDE_INSTALL_FULL_BINDIR}" "${KDE_INSTALL_FULL_DATADIR}/${PROJECT_NAME}")
target_compile_definitions(${PROJECT_NAME} PRIVATE
    PROJECT_VERSION="${PROJECT_VERSION}"
    OXYGEN_DATA_PATH="${data_from_bin}"
    QT_NO_URL_CAST_FROM_STRING QT_USE_QSTRINGBUILDER QT_NO_CAST_FROM_ASCII QT_NO_CAST_TO_ASCII
    $<$<BOOL:${OXYGEN_LOCAL_FORMS}>:OXYGEN_LOCAL_FORMS>
    $<$<TARGET_EXISTS:KF6::SonnetCore>:HAVE_SONNET>
    $<$<TARGET_EXISTS:KF6::NetworkManagerQt>:HAVE_NETWORKMANAGER>
)
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Widgets Qt6::QuickWidgets Qt6::Qml Qt6::Quick Plasma::Activities
    KF6::Crash KF6::ItemViews KF6::ItemModels KF6::KCMUtils KF6::KCMUtilsQuick
    KF6::I18n KF6::IconThemes KF6::KIOWidgets KF6::Service KF6::WindowSystem
    KF6::XmlGui KF6::DBusAddons KF6::ConfigGui KF6::GuiAddons KF6::AuthCore
    KF6::I18nQml KF6::ColorScheme
    $<TARGET_NAME_IF_EXISTS:KF6::SonnetCore>
    $<TARGET_NAME_IF_EXISTS:KF6::NetworkManagerQt>
)
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION ${KDE_INSTALL_BINDIR})
