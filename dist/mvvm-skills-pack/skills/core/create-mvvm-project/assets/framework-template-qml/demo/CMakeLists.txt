# demo/ — MediatorMVAQt 示例程序（QML 变体）
# QML demo 依赖 Qt5::Qml/Quick/Charts 与 core/qml，随 MEDIATOR_ENABLE_QML 门控；
# 置 OFF 时 demo 整体跳过（纯 Core 库构建）。
if(MEDIATOR_ENABLE_QML)
    add_subdirectory(sinewave)
endif()
