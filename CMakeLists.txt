cmake_minimum_required(VERSION 3.21)

project(ProcPilot VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

# ---------------------------------------------------------------- core library
add_library(procpilot_core STATIC
    src/core/ProcessInfo.h
    src/core/ProcessBackend.h
    src/core/ProcessBackend.cpp
    src/core/ProcessBackendWindows.cpp
    src/core/ProcessBackendLinux.cpp
    src/core/ProcessBackendDemo.cpp
    src/core/ProcessTableModel.h
    src/core/ProcessTableModel.cpp
    src/core/ProcessFilterProxyModel.h
    src/core/ProcessFilterProxyModel.cpp
    src/core/Exporter.h
    src/core/Exporter.cpp
    src/core/Format.h
    src/core/Format.cpp
)

target_include_directories(procpilot_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/core)
target_link_libraries(procpilot_core PUBLIC Qt6::Core Qt6::Gui)

if(WIN32)
    target_link_libraries(procpilot_core PRIVATE psapi)
endif()

if(MSVC)
    target_compile_options(procpilot_core PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(procpilot_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# -------------------------------------------------------------- main executable
qt_add_executable(procpilot
    src/main.cpp
    src/ui/Theme.h
    src/ui/Theme.cpp
    src/ui/UsageBarDelegate.h
    src/ui/UsageBarDelegate.cpp
    src/ui/ProcessDetailsPanel.h
    src/ui/ProcessDetailsPanel.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
)

target_link_libraries(procpilot PRIVATE procpilot_core Qt6::Widgets)
target_include_directories(procpilot PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(WIN32)
    set_target_properties(procpilot PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

if(MSVC)
    target_compile_options(procpilot PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(procpilot PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------- tests
include(CTest)
if(BUILD_TESTING)
    add_executable(procpilot_core_tests tests/core_tests.cpp)
    target_link_libraries(procpilot_core_tests PRIVATE procpilot_core Qt6::Core Qt6::Gui)
    add_test(NAME procpilot_core_tests COMMAND procpilot_core_tests)
endif()

install(TARGETS procpilot RUNTIME DESTINATION bin)
