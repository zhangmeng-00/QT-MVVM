# ext/ - MediatorMVAQt optional extension libraries（QML 变体）
#
# 与 Widgets 模板的差异：
#   - 不含 ext/binding/（MediatorBinding）：QML 用声明式绑定，无需 C++ 属性绑定库。
#   - ext/logging/ 仅保留无 UI 的 LogModel，供应用层 Bootstrap 装配日志持久化；
#     日志展示走 QmlMediatorBridge 白名单订阅（sys/、user/logging、user/logList）。
#   - 仅含 ext/qml/（MediatorQml）：由 MEDIATOR_ENABLE_QML 门控，ON 时才构建，
#     引入 Qt5::Qml 依赖（Qml/Quick 已在顶层 CMakeLists 的 find_package 引入，
#     顶层作用域的 imported target 对子目录可见，无需在此重复 find_package）。
add_subdirectory(logging)

if(MEDIATOR_ENABLE_QML)
    add_subdirectory(qml)
endif()
