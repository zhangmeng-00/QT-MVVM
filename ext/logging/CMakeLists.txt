# MediatorLogging — 日志持久化 + 日志列表 UI 库
# 依赖 MediatorCore + MediatorBinding + Qt5::Widgets + Qt5::Sql
#
# 用途：通过 Mediator 订阅日志消息，持久化到 SQLite，并提供 UI 列表显示

add_library(MediatorLogging STATIC
    LogModel.h
    LogModel.cpp
    LogListViewModel.h
    LogListViewModel.cpp
    LogListView.h
    LogListView.cpp
    LogListView.ui
)

target_include_directories(MediatorLogging
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(MediatorLogging
    PUBLIC
        MediatorCore
        MediatorBinding
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Sql
)

target_compile_features(MediatorLogging PUBLIC cxx_std_17)
