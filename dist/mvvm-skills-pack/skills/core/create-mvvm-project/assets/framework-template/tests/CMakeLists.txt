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

# 生成器可单独复制 tests。仅当本次构建包含示例时引用其模型源文件。
if(NOT TARGET SinewaveDemo)
    return()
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
