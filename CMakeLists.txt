cmake_minimum_required(VERSION 3.21)
project(catpet VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 6.6 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)
find_package(LayerShellQt REQUIRED)

qt_add_executable(catpet-overlay
    src/main.cpp
    src/shell/OverlayWindow.h
    src/shell/OverlayWindow.cpp
    src/shell/Bridge.h
    src/shell/Bridge.cpp
    resources.qrc
)

target_include_directories(catpet-overlay PRIVATE src)
target_link_libraries(catpet-overlay PRIVATE
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2
    LayerShellQt::Interface
    catpet_core
)

add_library(catpet_core STATIC
    src/core/Config.h
    src/core/Config.cpp
    src/core/Dialogue.h
    src/core/Dialogue.cpp
    src/core/PetEngine.h
    src/core/PetEngine.cpp
    src/species/CatRig.h
    src/species/CatRig.cpp
    src/species/CatRigBody.cpp
    src/species/CatRigFace.cpp
    src/species/CatRigFx.cpp
)
target_include_directories(catpet_core PUBLIC src)
target_link_libraries(catpet_core PUBLIC Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick)
target_compile_options(catpet_core PRIVATE -Wall -Wextra -Wno-unused-parameter)

# Offscreen contact-sheet renderer. Not installed; built with the project.
option(CATPET_BUILD_CAPTURE "Build the offscreen contact-sheet capture tool" ON)
if(CATPET_BUILD_CAPTURE)
    qt_add_executable(catpet-capture
        tools/capture/main.cpp
        src/shell/Bridge.h
        src/shell/Bridge.cpp
        src/shell/OverlayWindow.h
        src/shell/OverlayWindow.cpp
        resources.qrc
        capture.qrc
    )
    target_include_directories(catpet-capture PRIVATE src)
    target_link_libraries(catpet-capture PRIVATE
        Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2
        LayerShellQt::Interface
        catpet_core
    )
endif()

install(TARGETS catpet-overlay RUNTIME DESTINATION bin)
install(PROGRAMS bin/catpet DESTINATION bin)
install(FILES config/modes.json DESTINATION share/catpet)
