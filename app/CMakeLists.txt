# MediatorRuntime - application runtime infrastructure
# Contains: AppContext (Mediator thread management)
#
# Depends on MediatorCore + Qt5::Core

add_library(MediatorRuntime STATIC
    AppContext.h
    AppContext.cpp
)

target_include_directories(MediatorRuntime
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include/MediatorRuntime>
)

target_link_libraries(MediatorRuntime
    PUBLIC
        MediatorCore
        Qt${QT_VERSION_MAJOR}::Core
)

target_compile_features(MediatorRuntime PUBLIC cxx_std_17)

install(FILES AppContext.h DESTINATION include/MediatorRuntime)
install(TARGETS MediatorRuntime EXPORT MediatorCoreTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
)
