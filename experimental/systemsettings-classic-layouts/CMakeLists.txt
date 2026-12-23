# SPDX-License-Identifier: GPL-2.0-or-later
cmake_minimum_required(VERSION 3.19)
project(oxygen-systemsettings-prototype VERSION 6.8.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(KDE_COMPILERSETTINGS_LEVEL "5.82")
find_package(ECM 6.30 REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(ECMQmlModule)
include(ECMQtDeclareLoggingCategory)
include(ECMDeprecationSettings)
ecm_set_disabled_deprecation_versions(QT 6.11.0 KF 6.27.0)

find_package(Qt6 6.11 REQUIRED COMPONENTS Widgets Quick Qml QuickWidgets)
find_package(KF6 6.30 REQUIRED COMPONENTS
    Auth Crash ItemViews ItemModels KCMUtils I18n KIO Service IconThemes
    WidgetsAddons WindowSystem XmlGui DBusAddons Config GuiAddons Kirigami
    JobWidgets ColorScheme
)
find_package(KF6Sonnet QUIET)
find_package(KF6NetworkManagerQt QUIET)
find_package(PlasmaActivities 6.8 REQUIRED)

option(OXYGEN_LOCAL_FORMS "Build the private KCM layout resources" ON)
add_subdirectory(src)

# Keep the application's menu metadata private. The desktop can supply
# extra categories for distribution-specific modules.
set(app_data "${KDE_INSTALL_DATADIR}/${PROJECT_NAME}")
set(data_dir "${CMAKE_CURRENT_BINARY_DIR}/${app_data}")
file(GLOB categories CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" "categories/*.desktop")
foreach(category IN LISTS categories)
    configure_file("${category}" "${data_dir}/${category}" COPYONLY)
endforeach()
install(FILES ${categories} DESTINATION "${app_data}/categories")

if(OXYGEN_LOCAL_FORMS)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    # Keep the edited KCM forms in a private, relocatable resource file.
    set(layouts "${data_dir}/layouts.rcc")
    set(qrc "${CMAKE_CURRENT_BINARY_DIR}/layouts.qrc")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        kcm-sources/layouts.py kcm-sources/modules.tsv kcm-sources/baseline/shared-layouts.tsv)
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/kcm-sources/layouts.py" "${qrc}" --watch
                    OUTPUT_VARIABLE layout_patterns OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
    # Regenerate the resource manifest when files are added or removed.
    file(GLOB layout_files CONFIGURE_DEPENDS ${layout_patterns})
    qt_add_binary_resources(oxygen-layouts "${qrc}" DESTINATION "${layouts}")
    add_dependencies(${PROJECT_NAME} oxygen-layouts)
    install(FILES "${layouts}" DESTINATION "${app_data}")
endif()

# The checkout launcher uses %k to locate the source tree. Packages and CMake installs
# start the binary directly, with no dependency on the source directory.
set(desktop "${PROJECT_NAME}.desktop")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${desktop}")
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/${desktop}" entry)
string(REGEX REPLACE "Exec=[^\n]*" "Exec=${PROJECT_NAME}" entry "${entry}")
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${desktop}" CONTENT "@entry@" @ONLY)
install(PROGRAMS "${CMAKE_CURRENT_BINARY_DIR}/${desktop}" DESTINATION ${KDE_INSTALL_APPDIR})
install(DIRECTORY LICENSES DESTINATION "${app_data}")
