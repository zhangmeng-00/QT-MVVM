# ext/ - MediatorMVAQt optional extension libraries（QML 变体）
#
# 与 Widgets 模板的差异：
#   - 不含 ext/binding/（MediatorBinding）：QML 用声明式绑定，无需 C++ 属性绑定库。
#   - 不含 ext/logging/（MediatorLogging）：其 UI（LogListView）与 CMake 均依赖
#     MediatorBinding + Qt5::Widgets；QML 变体下日志展示走 QmlMediatorBridge
#     白名单订阅（sys/、user/logging、user/logList），持久化可另建 QML 版 LogModel。
#   - 仅含 ext/qml/（MediatorQml）：由 MEDIATOR_ENABLE_QML 门控，ON 时才构建，
#     引入 Qt5::Qml 依赖（Qml/Quick 已在顶层 CMakeLists 的 find_package 引入，
#     顶层作用域的 imported target 对子目录可见，无需在此重复 find_package）。
if(MEDIATOR_ENABLE_QML)
    add_subdirectory(qml)
endif()
