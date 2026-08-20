# demo/sinewave - Sine Wave Demo
# Dependencies: MediatorCore + MediatorBinding + MediatorLogging + MediatorRuntime + Qt5::Charts

find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Charts)

add_executable(SinewaveDemo
    SineModel.h
    SineModel.cpp
    SineViewModel.h
    SineViewModel.cpp
    SineViewEventIds.h
    SineView.h
    SineView.cpp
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
        ${CMAKE_SOURCE_DIR}/ext/binding
        ${CMAKE_SOURCE_DIR}/ext/logging
        ${CMAKE_SOURCE_DIR}/app
        ${CMAKE_SOURCE_DIR}/app/log
)

target_link_libraries(SinewaveDemo
    PRIVATE
        MediatorCore
        MediatorBinding
        MediatorLogging
        MediatorRuntime
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Charts
        Qt${QT_VERSION_MAJOR}::Sql
)

target_compile_features(SinewaveDemo PRIVATE cxx_std_17)

# ============================================================
# QML 版 Sine Wave Demo（可选目标）
# 由顶层 MEDIATOR_ENABLE_QML 门控（默认 OFF），不影响现有 Widgets demo。
# 依赖：Qt5::Qml/Quick + QtCharts QML 模块（qtchartsqml2）。
# 说明：Qt5Charts C++ 模块已在文件头部无条件 find_package；
#       此处仅补充 Qml/Quick 组件（ext/qml 已门控内引入，可传递拿到）。
# ============================================================
if(MEDIATOR_ENABLE_QML)
    add_executable(SinewaveQmlDemo
        SineModel.h
        SineModel.cpp
        SineViewModel.h
        SineViewModel.cpp
        SineViewEventIds.h
        SineViewEventIdsQml.h
        SineViewEventIdsQml.cpp
        SineQmlRegistration.h
        SineQmlRegistration.cpp
        qml/main_qml.cpp
        qml/qml.qrc
    )

    target_include_directories(SinewaveQmlDemo
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}          # SineModel.h / SineViewModel.h（qml/ 子目录源文件引用）
            ${CMAKE_SOURCE_DIR}/core
            ${CMAKE_SOURCE_DIR}/core/actor
            ${CMAKE_SOURCE_DIR}/core/mediator
            ${CMAKE_SOURCE_DIR}/core/model
            ${CMAKE_SOURCE_DIR}/core/policy
            ${CMAKE_SOURCE_DIR}/core/viewmodel
            ${CMAKE_SOURCE_DIR}/ext/qml
            ${CMAKE_SOURCE_DIR}/app
            ${CMAKE_SOURCE_DIR}/app/log          # Logger.h（SineModel.cpp 引用）
    )

    target_link_libraries(SinewaveQmlDemo
        PRIVATE
            MediatorCore
            MediatorRuntime
            MediatorQml
            Qt${QT_VERSION_MAJOR}::Core
            Qt${QT_VERSION_MAJOR}::Widgets
            Qt${QT_VERSION_MAJOR}::Charts
            Qt${QT_VERSION_MAJOR}::Qml
            Qt${QT_VERSION_MAJOR}::Quick
    )

    target_compile_features(SinewaveQmlDemo PRIVATE cxx_std_17)

    # ============================================================
    # 双视图 Sine Wave Demo（同一 VM 服务两种 View）
    # 同一个 SineViewModel 实例同时驱动 Widgets SineView 与 QML SineView.qml，
    # 验证 MVVM 解耦。依赖 Qt5::QuickWidgets（QQuickWidget 所在模块）。
    # 门控与 SinewaveQmlDemo 相同（MEDIATOR_ENABLE_QML=ON），
    # 不影响现有 Widgets demo（SinewaveDemo）。
    # ============================================================
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS QuickWidgets)

    add_executable(SinewaveDualDemo
        SineModel.h
        SineModel.cpp
        SineViewModel.h
        SineViewModel.cpp
        SineViewEventIds.h
        SineViewEventIdsQml.h
        SineViewEventIdsQml.cpp
        SineQmlRegistration.h
        SineQmlRegistration.cpp
        SineView.h
        SineView.cpp
        main_dual.cpp
        qml/qml.qrc
    )

    target_include_directories(SinewaveDualDemo
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}
            ${CMAKE_SOURCE_DIR}/core
            ${CMAKE_SOURCE_DIR}/core/actor
            ${CMAKE_SOURCE_DIR}/core/mediator
            ${CMAKE_SOURCE_DIR}/core/model
            ${CMAKE_SOURCE_DIR}/core/policy
            ${CMAKE_SOURCE_DIR}/core/viewmodel
            ${CMAKE_SOURCE_DIR}/ext/binding
            ${CMAKE_SOURCE_DIR}/ext/logging
            ${CMAKE_SOURCE_DIR}/ext/qml
            ${CMAKE_SOURCE_DIR}/app
            ${CMAKE_SOURCE_DIR}/app/log
    )

    target_link_libraries(SinewaveDualDemo
        PRIVATE
            MediatorCore
            MediatorBinding
            MediatorLogging
            MediatorRuntime
            MediatorQml
            Qt${QT_VERSION_MAJOR}::Core
            Qt${QT_VERSION_MAJOR}::Widgets
            Qt${QT_VERSION_MAJOR}::Charts
            Qt${QT_VERSION_MAJOR}::Sql
            Qt${QT_VERSION_MAJOR}::Qml
            Qt${QT_VERSION_MAJOR}::Quick
            Qt${QT_VERSION_MAJOR}::QuickWidgets
    )

    target_compile_features(SinewaveDualDemo PRIVATE cxx_std_17)
endif()
