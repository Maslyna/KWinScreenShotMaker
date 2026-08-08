cmake_minimum_required(VERSION 3.21)

project(QScreenShotMaker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets DBus Multimedia)
find_package(PkgConfig REQUIRED)

pkg_check_modules(PIPEWIRE REQUIRED libpipewire-0.3)

qt_standard_project_setup()

qt_add_executable(QScreenShotMaker
    main.cpp
    AScreenShotBackend.h
    KWinScreenShot2Backend.h KWinScreenShot2Backend.cpp
    QtScreenCaptureBackend.h QtScreenCaptureBackend.cpp
)

target_include_directories(QScreenShotMaker PRIVATE
    ${PIPEWIRE_INCLUDE_DIRS}
)

target_link_libraries(QScreenShotMaker PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::DBus
    Qt6::Multimedia
    ${PIPEWIRE_LIBRARIES}
)