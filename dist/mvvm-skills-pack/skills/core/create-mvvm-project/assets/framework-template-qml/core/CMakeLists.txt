# MediatorCore - pure message framework core library
# Only depends on Qt5::Core, can be reused across projects independently
#
# Contains:
#   - mediator/    Mediator, Observe, Topic
#   - actor/       ActorObserve
#   - policy/      ISubscriptionPolicy, AlwaysPolicy, ValueChangedPolicy
#   - model/       IModel, BaseModel

add_library(MediatorCore
    # policy
    policy/ISubscriptionPolicy.h
    policy/AlwaysPolicy.h
    policy/ValueChangedPolicy.h

    # mediator
    mediator/Observe.h
    mediator/Observe.cpp
    mediator/Topic.h
    mediator/Topic.cpp
    mediator/Mediator.h
    mediator/Mediator.cpp

    # actor
    actor/ActorObserve.h
    actor/ActorObserve.cpp

    # viewmodel
    viewmodel/BaseViewModel.h
    viewmodel/BaseViewModel.cpp

    # model
    model/BaseModel.h
    model/BaseModel.cpp
    model/IModel.h
)

target_include_directories(MediatorCore
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/actor>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/mediator>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/model>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/policy>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/viewmodel>
        $<INSTALL_INTERFACE:include/MediatorCore>
        $<INSTALL_INTERFACE:include/MediatorCore/actor>
        $<INSTALL_INTERFACE:include/MediatorCore/mediator>
        $<INSTALL_INTERFACE:include/MediatorCore/model>
        $<INSTALL_INTERFACE:include/MediatorCore/policy>
        $<INSTALL_INTERFACE:include/MediatorCore/viewmodel>
)

target_link_libraries(MediatorCore
    PUBLIC
        Qt${QT_VERSION_MAJOR}::Core
)

target_compile_features(MediatorCore PUBLIC cxx_std_17)

add_library(MediatorCore::MediatorCore ALIAS MediatorCore)

# ========== install commands ==========

foreach(_mediator_core_include_dir actor mediator model policy viewmodel)
    install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/${_mediator_core_include_dir}/
        DESTINATION include/MediatorCore/${_mediator_core_include_dir}
        FILES_MATCHING PATTERN "*.h"
    )
endforeach()

install(TARGETS MediatorCore EXPORT MediatorCoreTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
)
install(EXPORT MediatorCoreTargets NAMESPACE Mediator:: DESTINATION lib/cmake/MediatorCore)

include(CMakePackageConfigHelpers)

set(MEDIATOR_CORE_FIND_DEPENDENCIES
    "find_dependency(Qt${QT_VERSION_MAJOR} COMPONENTS Core)"
)
if(MEDIATOR_BINDING_EFFECTIVE OR MEDIATOR_ENABLE_LOGGING_UI)
    string(APPEND MEDIATOR_CORE_FIND_DEPENDENCIES
        "\nfind_dependency(Qt${QT_VERSION_MAJOR} COMPONENTS Widgets)"
    )
endif()
if(MEDIATOR_ENABLE_LOGGING_UI)
    string(APPEND MEDIATOR_CORE_FIND_DEPENDENCIES
        "\nfind_dependency(Qt${QT_VERSION_MAJOR} COMPONENTS Sql)"
    )
endif()
if(MEDIATOR_ENABLE_QML)
    string(APPEND MEDIATOR_CORE_FIND_DEPENDENCIES
        "\nfind_dependency(Qt${QT_VERSION_MAJOR} COMPONENTS Qml Quick)"
    )
endif()

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/MediatorCoreConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/MediatorCoreConfig.cmake
    INSTALL_DESTINATION lib/cmake/MediatorCore
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/MediatorCoreConfigVersion.cmake
    VERSION 1.0.0
    COMPATIBILITY AnyNewerVersion
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/MediatorCoreConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/MediatorCoreConfigVersion.cmake
    DESTINATION lib/cmake/MediatorCore
)
