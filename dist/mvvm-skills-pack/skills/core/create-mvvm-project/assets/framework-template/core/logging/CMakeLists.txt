add_library(MediatorLoggingCore STATIC
    LogEntry.h
    Logger.h
    Logger.cpp
)

target_include_directories(MediatorLoggingCore
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include/MediatorLoggingCore>
)

target_link_libraries(MediatorLoggingCore PUBLIC MediatorCore Qt${QT_VERSION_MAJOR}::Core)
target_compile_features(MediatorLoggingCore PUBLIC cxx_std_17)

install(FILES LogEntry.h Logger.h DESTINATION include/MediatorLoggingCore)
install(TARGETS MediatorLoggingCore EXPORT MediatorCoreTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
)
