# SPDX-License-Identifier: GPL-2.0-or-later
cmake_minimum_required(VERSION 3.16)
project(KCMStack VERSION 1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
find_package(Qt6 REQUIRED COMPONENTS Widgets QuickWidgets)
find_package(KF6KCMUtils REQUIRED)
find_package(KF6CoreAddons REQUIRED)
find_package(KF6I18n REQUIRED)
find_package(KF6ColorScheme REQUIRED)
find_package(KF6Config REQUIRED)

add_executable(kcm-stack main.cpp layouts.cpp capture.cpp stack.cpp privacy.cpp viewer.cpp guides.cpp widgetform.cpp audioform.cpp panelform.cpp)
target_link_libraries(kcm-stack PRIVATE Qt6::Widgets Qt6::QuickWidgets KF6::KCMUtils
    KF6::CoreAddons KF6::I18n KF6::I18nQml KF6::ColorScheme KF6::ConfigCore)
