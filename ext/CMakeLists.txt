# ext/ - MediatorMVAQt optional extension libraries
if(MEDIATOR_BINDING_EFFECTIVE)
    add_subdirectory(binding)
endif()
if(MEDIATOR_LOGGING_CORE_EFFECTIVE)
    add_subdirectory(logging-core)
endif()
if(MEDIATOR_ENABLE_LOGGING_UI)
    add_subdirectory(logging)
endif()

# QML 模块为可选：仅当 MEDIATOR_ENABLE_QML=ON 时才引入 Qt5::Qml/Quick 依赖并构建，
# 默认 OFF 时与纯 Widgets 构建完全一致（零额外依赖）。
if(MEDIATOR_ENABLE_QML)
    # CMake 3.24+ 默认 find_package 的 imported target 为"调用目录作用域"；
    # 此处 find_package 位于子目录 ext/，若不设 GLOBAL，兄弟目录 tests/ 将
    # 无法解析 Qt5::Qml（QmlMediatorBridgeTests 链接 MediatorQml 的 PUBLIC 传递依赖）。
    set(CMAKE_FIND_PACKAGE_TARGETS_GLOBAL ON)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Qml Quick)
    add_subdirectory(qml)
endif()
