# MediatorLogging - QML 模板仅保留日志持久化 Model，不引入 Widgets View/Binding。
add_library(MediatorLogging STATIC
    LogModel.h
    LogModel.cpp
)

target_include_directories(MediatorLogging
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(MediatorLogging
    PUBLIC
        MediatorCore
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Sql
)

target_compile_features(MediatorLogging PUBLIC cxx_std_17)
