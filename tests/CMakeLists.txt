add_executable(TopicPolicyTests
    TopicPolicyTests.cpp
)

target_link_libraries(TopicPolicyTests
    PRIVATE
        MediatorCore
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Test
)

set(_test_qt_core_dir "${Qt${QT_VERSION_MAJOR}Core_DIR}")
get_filename_component(_test_qt_cmake_dir "${_test_qt_core_dir}" DIRECTORY)
get_filename_component(_test_qt_lib_dir "${_test_qt_cmake_dir}" DIRECTORY)
get_filename_component(_test_qt_root_dir "${_test_qt_lib_dir}" DIRECTORY)
set(_test_qt_bin_dir "${_test_qt_root_dir}/bin")
set(_test_qt_plugin_dir "${_test_qt_root_dir}/plugins")
if(WIN32)
    set(_test_path "${_test_qt_bin_dir};$ENV{PATH}")
else()
    set(_test_path "${_test_qt_bin_dir}:$ENV{PATH}")
endif()

add_test(
    NAME TopicPolicyTests
    COMMAND ${CMAKE_COMMAND} -E env
        "PATH=${_test_path}"
        "QT_PLUGIN_PATH=${_test_qt_plugin_dir}"
        $<TARGET_FILE:TopicPolicyTests>
)
set_tests_properties(TopicPolicyTests PROPERTIES LABELS functional)

add_executable(BaseViewModelTests
    BaseViewModelTests.cpp
    ${CMAKE_SOURCE_DIR}/demo/sinewave/SineViewModel.h
    ${CMAKE_SOURCE_DIR}/demo/sinewave/SineViewModel.cpp
)

target_include_directories(BaseViewModelTests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/demo/sinewave
)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Gui)

target_link_libraries(BaseViewModelTests
    PRIVATE
        MediatorCore
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Gui
        Qt${QT_VERSION_MAJOR}::Test
)

add_test(
    NAME BaseViewModelTests
    COMMAND ${CMAKE_COMMAND} -E env
        "PATH=${_test_path}"
        "QT_PLUGIN_PATH=${_test_qt_plugin_dir}"
        $<TARGET_FILE:BaseViewModelTests>
)
set_tests_properties(BaseViewModelTests PROPERTIES LABELS functional)

add_executable(BootstrapTests
    BootstrapTests.cpp
    ${CMAKE_SOURCE_DIR}/demo/sinewave/Bootstrap.h
    ${CMAKE_SOURCE_DIR}/demo/sinewave/Bootstrap.cpp
    ${CMAKE_SOURCE_DIR}/demo/sinewave/SineModel.h
    ${CMAKE_SOURCE_DIR}/demo/sinewave/SineModel.cpp
)

target_include_directories(BootstrapTests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/demo/sinewave
)

target_link_libraries(BootstrapTests
    PRIVATE
        MediatorRuntime
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Test
)

if(TARGET MediatorLoggingUi)
    target_link_libraries(BootstrapTests PRIVATE MediatorLoggingUi Qt5::Sql)
    target_compile_definitions(BootstrapTests PRIVATE TEST_LOG_MODEL)
endif()

add_test(
    NAME BootstrapTests
    COMMAND ${CMAKE_COMMAND} -E env
        "PATH=${_test_path}"
        "QT_PLUGIN_PATH=${_test_qt_plugin_dir}"
        $<TARGET_FILE:BootstrapTests>
)
set_tests_properties(BootstrapTests PROPERTIES LABELS functional)

add_executable(MediatorBenchmark
    MediatorBenchmark.cpp
)

target_link_libraries(MediatorBenchmark
    PRIVATE
        MediatorCore
        Qt${QT_VERSION_MAJOR}::Core
)

add_test(
    NAME MediatorBenchmark
    COMMAND ${CMAKE_COMMAND} -E env
        "PATH=${_test_path}"
        "QT_PLUGIN_PATH=${_test_qt_plugin_dir}"
        $<TARGET_FILE:MediatorBenchmark>
)
set_tests_properties(MediatorBenchmark PROPERTIES LABELS benchmark)

if(WIN32 AND TARGET MediatorBenchmark)
    find_program(QT_DEPLOY_TOOLS
        NAMES windeployqt windeployqt.exe
        HINTS "${_test_qt_bin_dir}"
        PATHS ENV PATH
    )
    if(QT_DEPLOY_TOOLS)
        add_custom_command(TARGET MediatorBenchmark POST_BUILD
            COMMAND "${QT_DEPLOY_TOOLS}" "$<TARGET_FILE:MediatorBenchmark>"
                --dir "$<TARGET_FILE_DIR:MediatorBenchmark>"
                --no-translations --no-compiler-runtime --no-angle --no-opengl-sw
                $<$<CONFIG:Debug>:--debug>
                $<$<NOT:$<CONFIG:Debug>>:--release>
            COMMENT "Deploying Qt dependencies for MediatorBenchmark..."
        )
    endif()
endif()

add_executable(SinewaveDemoTests
    SinewaveDemoTests.cpp
    ${CMAKE_SOURCE_DIR}/demo/sinewave/SineModel.cpp
)

target_include_directories(SinewaveDemoTests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/demo/sinewave
)

target_link_libraries(SinewaveDemoTests
    PRIVATE
        MediatorRuntime
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Test
)
add_test(
    NAME SinewaveDemoTests
    COMMAND ${CMAKE_COMMAND} -E env
        "PATH=${_test_path}"
        "QT_PLUGIN_PATH=${_test_qt_plugin_dir}"
        $<TARGET_FILE:SinewaveDemoTests>
)
set_tests_properties(SinewaveDemoTests PROPERTIES LABELS functional)

if(MEDIATOR_ENABLE_LOGGING_UI)
    add_executable(LogListViewModelTests LogListViewModelTests.cpp)
    target_link_libraries(LogListViewModelTests PRIVATE MediatorLoggingUi Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Test)
    add_test(
        NAME LogListViewModelTests
        COMMAND ${CMAKE_COMMAND} -E env
            "PATH=${_test_path}"
            "QT_PLUGIN_PATH=${_test_qt_plugin_dir}"
            $<TARGET_FILE:LogListViewModelTests>
    )
    set_tests_properties(LogListViewModelTests PROPERTIES LABELS functional)
endif()

# QmlMediatorBridgeTests 依赖 QML 门控：仅在 MEDIATOR_ENABLE_QML=ON 时构建，
# 保证默认（纯 Widgets）构建零 Qml 依赖、零额外测试目标。
if(MEDIATOR_ENABLE_QML)
    add_executable(QmlMediatorBridgeTests
        QmlMediatorBridgeTests.cpp
    )

    target_link_libraries(QmlMediatorBridgeTests
        PRIVATE
            MediatorQml
            Qt${QT_VERSION_MAJOR}::Core
            Qt${QT_VERSION_MAJOR}::Qml
            Qt${QT_VERSION_MAJOR}::Test
    )

    add_test(
        NAME QmlMediatorBridgeTests
        COMMAND ${CMAKE_COMMAND} -E env
            "PATH=${_test_path}"
            "QT_PLUGIN_PATH=${_test_qt_plugin_dir}"
            $<TARGET_FILE:QmlMediatorBridgeTests>
    )
    set_tests_properties(QmlMediatorBridgeTests PROPERTIES LABELS functional)

    if(TARGET MediatorBinding)
        # QmlPerfBenchmark：QML 性能基准（独立可执行 bench，非断言型测试）
        # 对比 Widgets Binding / QML 声明式绑定 / QmlMediatorBridge 三通道。
        # 依赖 MediatorQml + MediatorBinding；100000 档最长可能数分钟，
        # 因此 ctest 超时给到 900s（正常完成通常在 1 分钟内）。
        add_executable(QmlPerfBenchmark
            QmlPerfBenchmark.cpp
        )

        target_link_libraries(QmlPerfBenchmark
            PRIVATE
                MediatorQml
                MediatorBinding
                Qt${QT_VERSION_MAJOR}::Core
                Qt${QT_VERSION_MAJOR}::Gui
                Qt${QT_VERSION_MAJOR}::Widgets
                Qt${QT_VERSION_MAJOR}::Qml
        )

        add_test(
            NAME QmlPerfBenchmark
            COMMAND ${CMAKE_COMMAND} -E env
                "PATH=${_test_path}"
                "QT_PLUGIN_PATH=${_test_qt_plugin_dir}"
                $<TARGET_FILE:QmlPerfBenchmark>
        )
        set_tests_properties(QmlPerfBenchmark PROPERTIES TIMEOUT 900 LABELS benchmark)
    endif()

    # SineViewEventIdsQmlTests：验证 QML 桥接单例（SineViewEventIds）的每个
    # 只读属性与 C++ SineViewEventIds 常量单源一致（防双源漂移）。
    # 依赖 Qt5::Qml（qmlRegisterSingletonType + QQmlEngine 端到端验证）。
    add_executable(SineViewEventIdsQmlTests
        SineViewEventIdsQmlTests.cpp
        ${CMAKE_SOURCE_DIR}/demo/sinewave/SineViewEventIds.h
        ${CMAKE_SOURCE_DIR}/demo/sinewave/SineViewEventIdsQml.h
        ${CMAKE_SOURCE_DIR}/demo/sinewave/SineViewEventIdsQml.cpp
        ${CMAKE_SOURCE_DIR}/demo/sinewave/SineQmlRegistration.h
        ${CMAKE_SOURCE_DIR}/demo/sinewave/SineQmlRegistration.cpp
        ${CMAKE_SOURCE_DIR}/demo/sinewave/SineViewModel.h
        ${CMAKE_SOURCE_DIR}/demo/sinewave/SineViewModel.cpp
    )

    target_include_directories(SineViewEventIdsQmlTests
        PRIVATE
            ${CMAKE_SOURCE_DIR}/demo/sinewave
            ${CMAKE_SOURCE_DIR}/core
            ${CMAKE_SOURCE_DIR}/core/actor
            ${CMAKE_SOURCE_DIR}/core/mediator
            ${CMAKE_SOURCE_DIR}/core/policy
            ${CMAKE_SOURCE_DIR}/core/viewmodel
            ${CMAKE_SOURCE_DIR}/core/qml
    )

    target_link_libraries(SineViewEventIdsQmlTests
        PRIVATE
            Qt${QT_VERSION_MAJOR}::Core
            Qt${QT_VERSION_MAJOR}::Gui
            Qt${QT_VERSION_MAJOR}::Qml
            Qt${QT_VERSION_MAJOR}::Test
            MediatorCore
            MediatorQml
    )

    add_test(
        NAME SineViewEventIdsQmlTests
        COMMAND ${CMAKE_COMMAND} -E env
            "PATH=${_test_path}"
            "QT_PLUGIN_PATH=${_test_qt_plugin_dir}"
            $<TARGET_FILE:SineViewEventIdsQmlTests>
    )
    set_tests_properties(SineViewEventIdsQmlTests PROPERTIES LABELS functional)
endif()

# 脚手架脚本回归：确认 CMakeLists 始终写成无 BOM UTF-8。
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    add_test(
        NAME CreateProjectScriptTests
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/CreateProjectScriptTests.py
    )
    set_tests_properties(CreateProjectScriptTests PROPERTIES LABELS functional)
endif()



# 以 Qt 的通用插件入口驱动原始可执行文件；插件只构建于测试配置。
if(TARGET SinewaveDualDemo)
    find_package(Qt5 REQUIRED COMPONENTS Charts QuickWidgets)
    add_library(SineUiProbe MODULE sine-ui/SineUiProbe.cpp)
    target_link_libraries(SineUiProbe PRIVATE Qt5::Test Qt5::QuickWidgets Qt5::Charts)
    set_target_properties(SineUiProbe PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/plugins/$<CONFIG>/generic")
    foreach(pair "widgets,SinewaveDemo" "qml,SinewaveQmlDemo" "dual,SinewaveDualDemo")
        string(REPLACE "," ";" parts "${pair}")
        list(GET parts 0 mode)
        list(GET parts 1 target)
        add_test(NAME SineUi-${mode} COMMAND ${CMAKE_COMMAND} -E env
            "PATH=${_test_path}"
            "QT_PLUGIN_PATH=$<TARGET_FILE_DIR:SineUiProbe>/.."
            "QT_QUICK_BACKEND=software"
            "QT_FORCE_STDERR_LOGGING=1"
            $<TARGET_FILE:${target}> -platform offscreen -plugin sineuitest:${mode})
        set_tests_properties(SineUi-${mode} PROPERTIES TIMEOUT 30 LABELS functional)
    endforeach()
endif()
