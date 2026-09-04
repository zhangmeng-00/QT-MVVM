# MediatorQml - QML 支持库（可选模块）
# Depends on MediatorCore + MediatorRuntime + Qt5::Qml
#
# 职责：
#   - QmlViewModelRegistration.h  统一 QML ViewModel 类型注册宏（header-only）
#   - QmlMediatorBridge.h/.cpp    QML 与 Mediator 之间的消息桥（ActorObserve + 系统服务白名单）
#
# 说明：
#   本库仅由 MEDIATOR_ENABLE_QML=ON 门控引入，默认 OFF 时不存在于构建图中。

set(MEDIATOR_QML_SOURCES
    QmlViewModelRegistration.h
    QmlMediatorBridge.h
    QmlMediatorBridge.cpp
)

add_library(MediatorQml STATIC ${MEDIATOR_QML_SOURCES})

target_include_directories(MediatorQml
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include/MediatorQml>
)

# Bridge 依赖 AppContext(MediatorRuntime) 提供应用上下文，故 PUBLIC 传递
target_link_libraries(MediatorQml
    PUBLIC
        MediatorCore
        MediatorRuntime
        Qt${QT_VERSION_MAJOR}::Qml
)

target_compile_features(MediatorQml PUBLIC cxx_std_17)

install(FILES QmlViewModelRegistration.h QmlMediatorBridge.h
    DESTINATION include/MediatorQml
)
install(TARGETS MediatorQml EXPORT MediatorCoreTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
)
