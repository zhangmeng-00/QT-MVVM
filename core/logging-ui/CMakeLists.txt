# MediatorLoggingUi - optional log persistence and Widgets UI library
# Depends on MediatorCore + MediatorBinding + Qt5::Widgets + Qt5::Sql
#
# Purpose: Subscribe to log messages via Mediator, persist to SQLite, provide UI list display

add_library(MediatorLoggingUi STATIC
    LogModel.h
    LogModel.cpp
    LogListViewModel.h
    LogListViewModel.cpp
    LogListView.h
    LogListView.cpp
    LogListView.ui
)

target_include_directories(MediatorLoggingUi
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include/MediatorLoggingUi>
)

target_link_libraries(MediatorLoggingUi
    PUBLIC
        MediatorCore
        MediatorLoggingCore
        MediatorBinding
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Sql
)

target_compile_features(MediatorLoggingUi PUBLIC cxx_std_17)

install(FILES LogModel.h LogListViewModel.h LogListView.h
    DESTINATION include/MediatorLoggingUi
)
install(TARGETS MediatorLoggingUi EXPORT MediatorCoreTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
)
