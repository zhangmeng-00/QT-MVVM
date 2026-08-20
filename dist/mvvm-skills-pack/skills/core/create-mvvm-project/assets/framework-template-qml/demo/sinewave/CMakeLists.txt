# demo/sinewave - Sine Wave Demo（QML 变体）
# Dependencies: MediatorCore + MediatorRuntime + MediatorQml + Qt5::Qml/Quick + Qt5::Charts
#
# 与 Widgets 模板 demo 的差异：
#   - 移除 C++ View（SineView.cpp/.h），改为声明式 SineView.qml（qml.qrc 别名 qrc:/main.qml）。
#   - 移除 MediatorBinding / MediatorLogging / Qt5::Widgets 链接（QML 声明式绑定取代）。
#   - 新增 MediatorQml（ext/qml）+ Qt5::Qml / Qt5::Quick 链接。
#   - SineViewEventIds（C++ 常量单源）与 SineViewEventIdsQml（QML 单例）随 demo 一起构建。

find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Charts)

add_executable(SinewaveDemo
    SineModel.h
    SineModel.cpp
    SineViewModel.h
    SineViewModel.cpp
    SineViewEventIds.h
    SineViewEventIdsQml.h
    SineViewEventIdsQml.cpp
    SineQmlRegistration.h
    SineQmlRegistration.cpp
    SineView.qml
    qml.qrc
    main.cpp
)

target_include_directories(SinewaveDemo
    PRIVATE
        ${CMAKE_SOURCE_DIR}/core
        ${CMAKE_SOURCE_DIR}/core/actor
        ${CMAKE_SOURCE_DIR}/core/mediator
        ${CMAKE_SOURCE_DIR}/core/model
        ${CMAKE_SOURCE_DIR}/core/policy
        ${CMAKE_SOURCE_DIR}/core/viewmodel
        ${CMAKE_SOURCE_DIR}/app
        ${CMAKE_SOURCE_DIR}/app/log
        ${CMAKE_SOURCE_DIR}/ext/qml
)

target_link_libraries(SinewaveDemo
    PRIVATE
        MediatorCore
        MediatorRuntime
        MediatorQml
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Qml
        Qt${QT_VERSION_MAJOR}::Quick
        Qt${QT_VERSION_MAJOR}::Charts
)

target_compile_features(SinewaveDemo PRIVATE cxx_std_17)
