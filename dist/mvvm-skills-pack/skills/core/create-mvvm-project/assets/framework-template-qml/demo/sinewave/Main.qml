import QtQuick 2.15
import QtQuick.Controls 2.15

// 独立入口拥有顶层窗口，双视图直接嵌入同一个 SineView。
ApplicationWindow {
    visible: true
    width: 1000
    height: 700
    title: qsTr("正弦波示例")
    property alias vm: view.vm
    SineView { id: view; anchors.fill: parent }
}
