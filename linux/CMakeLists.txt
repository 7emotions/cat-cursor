cmake_minimum_required(VERSION 3.22)
project(catcursor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Gui OpenGL Widgets Multimedia)
find_package(X11 REQUIRED)

set(CORE_SOURCES
    src/lang.cpp
    src/style.cpp
    src/toys.cpp
    src/pose.cpp
    src/rig.cpp
    src/follower.cpp
    src/toydraw.cpp
    src/effects.cpp
    src/renderer.cpp
    src/still.cpp
    src/sounds.cpp
)

add_library(catcore STATIC ${CORE_SOURCES})
target_include_directories(catcore PUBLIC src)
target_link_libraries(catcore PUBLIC Qt6::Gui Qt6::OpenGL Qt6::Multimedia)

add_executable(catcursor
    src/model.cpp
    src/volume.cpp
    src/pointer.cpp
    src/yarn.cpp
    src/x11.cpp
    src/overlay.cpp
    src/session.cpp
    src/studio.cpp
    src/app.cpp
    src/main.cpp
    lang.qrc
)
target_include_directories(catcursor PRIVATE src ${X11_INCLUDE_DIR})
target_link_libraries(catcursor PRIVATE catcore Qt6::Gui Qt6::OpenGL Qt6::Widgets Qt6::Multimedia X11 Xfixes Xext Xss Xi)
set_target_properties(catcursor PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(render_test tests/render_main.cpp lang.qrc)
target_link_libraries(render_test PRIVATE catcore Qt6::Gui Qt6::OpenGL)
set_target_properties(render_test PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

include(GNUInstallDirs)
configure_file(catcursor.desktop.in catcursor.desktop @ONLY)
install(TARGETS catcursor DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/catcursor.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
