import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtCharts 2.15

import MyFramework.Qml 1.0

/*
 * SineView.qml（QML 变体 demo 的声明式 View）
 * ============================================================
 * 与 Widgets 模板 SineView(QWidget) 的对应关系：
 *   - 顶部按钮栏 + 状态指示灯 → Button + Rectangle(状态色) + Label
 *   - 中部波形（QChartView/QLineSeries） → ChartView + LineSeries
 *   - 右侧参数控制（QSlider） → QtQuick.Controls Slider
 *   - C++ Binding 库 → QML 声明式绑定（vm.status 等数据属性）
 *
 * 职责约束（MVVM，见 specs/2026-08-13-view-event-message-contract-design.md）：
 *   - 本文件只做展示与事件转发，不写业务逻辑；
 *   - 事件通道：控件事件只调用 BaseViewModel 虚方法（onClicked /
 *     onValueChangedDouble / onValueChanged），由虚分派路由到具体 VM 的
 *     override；senderId 一律取 SineViewEventIds 单例属性（与 C++ 常量同源，
 *     禁止散落裸字符串）；
 *   - 数据通道：vm.status / vm.points / vm.amplitude 等属性声明在子类
 *     SineViewModel，QML 经属性名通过元对象系统访问；
 *   - `property BaseViewModel vm: SineViewModel {}` 使 View 只依赖基类契约。
 */
ApplicationWindow {
    id: root
    visible: true
    title: qsTr("Sine Wave Demo (QML)")
    width: 1000
    height: 700

    // ===== ViewModel：声明为基类类型，实例为 SineViewModel =====
    // 事件通道走基类虚方法；数据属性经属性名访问。
    property BaseViewModel vm: SineViewModel {}

    /*
     * points（QVariantList of {t, y}）→ LineSeries 重绘。
     * 由 Connections.onPointsChanged 触发；X 轴滚动显示最近 2 秒。
     */
    function updateSeries() {
        const pts = root.vm.points
        lineSeries.clear()
        for (let i = 0; i < pts.length; ++i) {
            lineSeries.append(pts[i].t, pts[i].y)
        }
        if (pts.length > 0) {
            const maxT = pts[pts.length - 1].t
            axisX.max = maxT > 2.0 ? maxT : 2.0
            axisX.min = maxT > 2.0 ? maxT - 2.0 : 0.0
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 6

        // ===== 顶部按钮栏 + 状态 =====
        RowLayout {
            spacing: 6
            // 事件通道：调用基类虚方法 onClicked，senderId 取单例常量
            Button { text: qsTr("启动"); onClicked: root.vm.onClicked(SineViewEventIds.startButton) }
            Button { text: qsTr("暂停"); onClicked: root.vm.onClicked(SineViewEventIds.pauseButton) }
            Button { text: qsTr("停止"); onClicked: root.vm.onClicked(SineViewEventIds.stopButton) }
            Item { Layout.fillWidth: true }
            Rectangle {
                width: 12
                height: 12
                radius: 6
                color: root.vm.statusColor
                Layout.alignment: Qt.AlignVCenter
            }
            Label {
                text: root.vm.status
                font.bold: true
            }
        }

        // ===== 中部：波形 + 控制面板 =====
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            // --- 波形（对应 Widgets 的 QChartView）---
            ChartView {
                id: chart
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 500
                antialiasing: true
                legend.visible: false
                title: qsTr("正弦波形")

                ValueAxis {
                    id: axisX
                    titleText: qsTr("Time (s)")
                    min: 0
                    max: 2.0
                }
                ValueAxis {
                    id: axisY
                    titleText: qsTr("Amplitude")
                    min: -1.2
                    max: 1.2
                }
                LineSeries {
                    id: lineSeries
                    axisX: axisX
                    axisY: axisY
                }
            }

            // --- 控制面板（对应 Widgets 的 QGroupBox + QSlider）---
            GroupBox {
                title: qsTr("参数控制")
                Layout.preferredWidth: 240
                Layout.fillHeight: true
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 4
                    spacing: 8

                    Label { text: qsTr("频率 (Hz):") }
                    Slider {
                        id: freqSlider
                        from: 1
                        to: 1000
                        value: 100
                        // 事件通道：调用基类虚方法 onValueChangedDouble，
                        // senderId 取单例常量（对应 SineViewModel::FrequencySlider）
                        onMoved: root.vm.onValueChangedDouble(value, SineViewEventIds.frequencySlider)
                    }

                    Label { text: qsTr("幅值:") }
                    Slider {
                        id: ampSlider
                        from: 0
                        to: 100
                        value: 10      // /10 = 1.0
                        onMoved: root.vm.onValueChangedDouble(value / 10.0, SineViewEventIds.amplitudeSlider)
                    }

                    Label { text: qsTr("相位 (度):") }
                    Slider {
                        id: phaseSlider
                        from: 0
                        to: 360
                        value: 0
                        onMoved: root.vm.onValueChangedDouble(value, SineViewEventIds.phaseSlider)
                    }

                    Label { text: qsTr("采样点数:") }
                    Slider {
                        id: sampleSlider
                        from: 10
                        to: 500
                        value: 100
                        onMoved: root.vm.onValueChanged(value, SineViewEventIds.sampleCountSlider)
                    }

                    Item { Layout.fillHeight: true }
                }
            }
        }

        // ===== 底部提示 =====
        Label {
            text: qsTr("QML 声明式绑定（无 C++ Binding 库）；VM 只读数据经 Mediator 分发")
            color: "#909090"
        }
    }

    // ===== VM 信号 → 刷新 View =====
    Connections {
        target: root.vm
        function onPointsChanged() { root.updateSeries() }
        function onAmplitudeChanged() {
            axisY.min = -root.vm.amplitude * 1.2
            axisY.max = root.vm.amplitude * 1.2
        }
    }
}
