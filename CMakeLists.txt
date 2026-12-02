cmake_minimum_required(VERSION 3.16)

project(MediatorMVAQt LANGUAGES CXX)

# Use the selected generator platform when ARCH is omitted.
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(_default_arch x64)
else()
    set(_default_arch x86)
endif()
set(ARCH "${_default_arch}" CACHE STRING "Target architecture: x64 or x86")
set_property(CACHE ARCH PROPERTY STRINGS "x64" "x86")

if(MSVC)
    if(NOT ARCH STREQUAL "x86" AND NOT ARCH STREQUAL "x64")
        message(FATAL_ERROR "ARCH must be x86 or x64, got '${ARCH}'")
    endif()

    if((ARCH STREQUAL "x86" AND CMAKE_SIZEOF_VOID_P EQUAL 8) OR
       (ARCH STREQUAL "x64" AND CMAKE_SIZEOF_VOID_P EQUAL 4))
        message(FATAL_ERROR
            "ARCH='${ARCH}' does not match the generated platform '${CMAKE_VS_PLATFORM_NAME}'. "
            "Reconfigure with the matching CMake preset.")
    endif()

endif()

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(QT_VERSION_MAJOR 5)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core)

if(MSVC)
    # Link a real Qt symbol so a mismatched Qt import library fails at configure time.
    include(CheckCXXSourceCompiles)
    include(CMakePushCheckState)
    cmake_push_check_state(RESET)
    set(CMAKE_REQUIRED_LIBRARIES Qt5::Core)
    unset(MEDIATOR_QT_LINKS CACHE)
    check_cxx_source_compiles("#include <QtCore/qglobal.h>
int main() { return qVersion()[0]; }" MEDIATOR_QT_LINKS)
    cmake_pop_check_state()
    if(NOT MEDIATOR_QT_LINKS)
        message(FATAL_ERROR "Qt5::Core cannot link for ${ARCH}. Check Qt5_DIR and the generator platform.")
    endif()
    add_compile_options(/utf-8)
endif()

option(MEDIATOR_BUILD_TESTS "Build Mediator tests" OFF)

# QML 支持门控：默认 OFF，保证现有 Widgets 构建零依赖 Qml/Quick。
# 开启后才会 find_package(Qt5::Qml/Quick) 并构建 core/qml 模块。
option(MEDIATOR_ENABLE_QML "Enable QML support (Qt Quick bindings)" OFF)
option(MEDIATOR_ENABLE_BINDING "Enable Qt Widgets property binding" ON)
option(MEDIATOR_ENABLE_LOGGING_CORE "Enable structured logging service" OFF)
option(MEDIATOR_ENABLE_LOGGING_UI "Enable SQLite and Widgets logging UI" OFF)
set(MEDIATOR_LOGGING_CORE_EFFECTIVE ${MEDIATOR_ENABLE_LOGGING_CORE})
if(MEDIATOR_ENABLE_LOGGING_UI)
    set(MEDIATOR_LOGGING_CORE_EFFECTIVE ON)
endif()

# Demo 程序门控：默认 ON 保持既有行为。关闭可跳过 demo（其依赖 Qt5::Charts），
# 供未安装 Qt Charts 模块的环境使用纯库构建。
option(MEDIATOR_BUILD_DEMOS "Build demo programs" ON)

set(MEDIATOR_BINDING_EFFECTIVE ${MEDIATOR_ENABLE_BINDING})
if(MEDIATOR_BUILD_DEMOS OR MEDIATOR_ENABLE_LOGGING_UI)
    set(MEDIATOR_BINDING_EFFECTIVE ON)
endif()
if(MEDIATOR_BINDING_EFFECTIVE)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
endif()
if(MEDIATOR_ENABLE_LOGGING_UI)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Sql)
endif()

# ============================================================
# Framework libraries
# ============================================================

add_subdirectory(core)       # MediatorCore - pure message framework
add_subdirectory(app)        # MediatorRuntime - application runtime
if(MEDIATOR_BINDING_EFFECTIVE)
    add_subdirectory(core/binding)
endif()
if(MEDIATOR_LOGGING_CORE_EFFECTIVE)
    add_subdirectory(core/logging)
endif()
if(MEDIATOR_ENABLE_LOGGING_UI)
    add_subdirectory(core/logging-ui)
endif()
if(MEDIATOR_ENABLE_QML)
    # Keep Qt imported targets visible to sibling demo/test directories.
    set(CMAKE_FIND_PACKAGE_TARGETS_GLOBAL ON)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Qml Quick)
    add_subdirectory(core/qml)
endif()
if(MEDIATOR_BUILD_DEMOS)
    add_subdirectory(demo)   # Demo programs（依赖 Qt5::Charts）
endif()

# ============================================================
# Tests
# ============================================================

if(MEDIATOR_BUILD_TESTS)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Test)
    enable_testing()
    add_subdirectory(tests)
endif()

