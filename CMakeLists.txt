cmake_minimum_required(VERSION 3.16)
project(SysPulse VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ---------------------------------------------------------------------------
# Qt6
# ---------------------------------------------------------------------------
find_package(Qt6 REQUIRED COMPONENTS Widgets Core Gui)

# ---------------------------------------------------------------------------
# Sources
# ---------------------------------------------------------------------------
set(CORE_SOURCES
    src/core/SystemInfo.cpp
    src/core/CpuMonitor.cpp
    src/core/MemoryMonitor.cpp
    src/core/DiskMonitor.cpp
    src/core/ProcessManager.cpp
    src/core/Logger.cpp
    src/core/ConfigManager.cpp
    src/core/AlertManager.cpp
    src/core/ReportGenerator.cpp
    src/core/MonitorWorker.cpp
)

set(GUI_SOURCES
    src/gui/MainWindow.cpp
    src/gui/DashboardWidget.cpp
    src/gui/UsageGraphWidget.cpp
    src/gui/ProcessTableWidget.cpp
    src/gui/LogsReportsWidget.cpp
    src/gui/SettingsWidget.cpp
)

add_executable(SysPulse
    src/main.cpp
    ${CORE_SOURCES}
    ${GUI_SOURCES}
)

target_include_directories(SysPulse PRIVATE
    src
    src/core
    src/gui
)

target_link_libraries(SysPulse PRIVATE
    Qt6::Widgets
    Qt6::Core
    Qt6::Gui
)

# ---------------------------------------------------------------------------
# Platform-specific system libraries
# ---------------------------------------------------------------------------
if(WIN32)
    target_link_libraries(SysPulse PRIVATE pdh psapi)
    target_compile_definitions(SysPulse PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

if(UNIX AND NOT APPLE)
    # /proc based monitoring needs no extra libs, but pthread is used by Qt threading
    find_package(Threads REQUIRED)
    target_link_libraries(SysPulse PRIVATE Threads::Threads)
endif()

# ---------------------------------------------------------------------------
# Copy default config next to the executable
# ---------------------------------------------------------------------------
add_custom_command(TARGET SysPulse POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/config/config.json
        $<TARGET_FILE_DIR:SysPulse>/config.json
)

add_custom_command(TARGET SysPulse POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:SysPulse>/logs
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:SysPulse>/reports
)
