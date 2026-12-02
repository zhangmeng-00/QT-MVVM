# Qt Charts 的 QML 插件需要 QApplication 和 Widgets。
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Charts)

add_executable(SinewaveDemo
    Bootstrap.h
    Bootstrap.cpp
    SineModel.h
    SineModel.cpp
    SineViewModel.h
    SineViewModel.cpp
    SineViewEventIds.h
    SineViewEventIdsQml.h
    SineViewEventIdsQml.cpp
    SineQmlRegistration.h
    SineQmlRegistration.cpp
    Main.qml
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
        ${CMAKE_SOURCE_DIR}/core/qml
)

target_link_libraries(SinewaveDemo
    PRIVATE
        MediatorCore
        MediatorRuntime
        MediatorQml
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Qml
        Qt${QT_VERSION_MAJOR}::Quick
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Charts
)

target_compile_features(SinewaveDemo PRIVATE cxx_std_17)
