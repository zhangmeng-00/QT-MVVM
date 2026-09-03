# ext/ - QML template optional extensions
if(MEDIATOR_LOGGING_CORE_EFFECTIVE)
    add_subdirectory(logging-core)
endif()

if(MEDIATOR_ENABLE_QML)
    add_subdirectory(qml)
endif()
