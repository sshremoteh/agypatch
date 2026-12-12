cmake_minimum_required(VERSION 3.21)
project(agypatch LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2 DBus Test)

# Everything but main.cpp, shared by the app and the tests, so each source
# compiles once and a new file in src/ needs no line here.
file(GLOB agypatch_sources CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM agypatch_sources ${CMAKE_SOURCE_DIR}/src/main.cpp)
add_library(agypatch_core STATIC ${agypatch_sources})
target_include_directories(agypatch_core PUBLIC src)
target_link_libraries(agypatch_core PUBLIC
  Qt6::Core Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::DBus)
if(MSVC)
  target_compile_options(agypatch_core PUBLIC /W3)
else()
  target_compile_options(agypatch_core PUBLIC -Wall -Wextra)
endif()

add_executable(agypatch WIN32 src/main.cpp src/resources.qrc)
target_link_libraries(agypatch PRIVATE agypatch_core)

# The tests load the real Main.qml, so they carry the resources too.
enable_testing()
add_executable(agypatch_tests tests/agypatch_tests.cpp src/resources.qrc)
target_link_libraries(agypatch_tests PRIVATE agypatch_core Qt6::Test)
add_test(NAME agypatch_tests COMMAND agypatch_tests)
set_tests_properties(agypatch_tests PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

# `cmake --install build --prefix ~/.local` puts the app in the launcher
# before it is packaged; a package installs the same files under /usr.
include(GNUInstallDirs)
install(TARGETS agypatch RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES share/agypatch.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES share/agypatch.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES manager.py DESTINATION ${CMAKE_INSTALL_DATADIR}/agypatch)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/agypatch)
