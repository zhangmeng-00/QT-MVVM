/*
 * SineView.qml
 * ============================================================
 * 正弦波 Demo —— QML 版 View（与 Widgets 版 SineView.cpp 双轨验证）
 *
 * 职责边界（QML View 层）：
 *   - 只做 UI：控件布局、声明式属性绑定、事件转发、图表绘制刷新
 *   - 不写业务逻辑：控件事件通过 BaseViewModel 虚方法契约委托给具体 VM
 *   - 不直接访问 Mediator / Model：数据只从 vm 的 Q_PROPERTY 单向流入
 *
 * 架构约束（View 只依赖 BaseViewModel 契约）：
 *   - 事件通道：控件 onClicked 调用基类虚方法 vm.onClicked(SineViewEventIds.startButton)，
 *     由虚分派路由到 SineViewModel::onClicked 实现业务（Publish sine/cmd/*）；
 *     senderId 一律取 QML 单例 SineViewEventIds 的属性（与 C++ 常量同源，
 *     禁止散落裸字符串）；
 *   - 数据通道：vm.status / vm.points / vm.amplitude 等属性声明在子类
 *     SineViewModel，QML 经属性名通过元对象系统访问，无需 C++ 类型信息；
 *   - property 声明为 BaseViewModel 类型 + SineViewModel 实例化，
 *     使 View 源码不依赖具体 VM 类型，实现 View 与 VM 解耦。
 *
 * 数据流：
 *   SineModel --Publish sine/point--> SineViewModel.ObserveData
 *     --emit pointsChanged--> 本文件 Connections 命令式刷新 LineSeries
 *   状态：
 *   SineModel --Publish sine/status--> vm.status / vm.statusColor
 *     --声明式绑定--> 状态 Text 自动更新
 */
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtCharts 2.15
import MyFramework.Qml 1.0

Item {
    id: root
    width: 800
    height: 480

    /*
     * ViewModel 实例（qmlRegisterType 注册的 SineViewModel）
     * 声明为 BaseViewModel 基类类型：View 只依赖基类虚方法契约
     * （onClicked 等事件通道），数据属性（status/points/amplitude）
     * 保留在子类，经 QML 属性名访问。
     * 默认由 QML 引擎实例化；双视图 harness 场景下 C++ 侧可
     * 通过 setProperty("vm", sharedVm) 覆盖为共享实例。
     */
    property BaseViewModel vm: SineViewModel {}

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 6

        // ===== 顶部：控制按钮 + 状态 =====
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Button {
                text: "启动"
                // 事件通道：调用基类虚方法 onClicked，虚分派到 SineViewModel::onClicked
                // （senderId 取单例属性，与 C++ SineViewEventIds::StartButton 同源）
                onClicked: root.vm.onClicked(SineViewEventIds.startButton)
            }

            Button {
                text: "停止"
                // 事件通道：调用基类虚方法 onClicked，虚分派到 SineViewModel::onClicked
                onClicked: root.vm.onClicked(SineViewEventIds.stopButton)
            }

            Item { Layout.preferredWidth: 8; Layout.preferredHeight: 1 }

            // 声明式状态绑定：vm.status / vm.statusColor 变更时自动刷新
            Text {
                text: "● " + root.vm.status
                color: root.vm.statusColor
                font.pixelSize: 14
                font.bold: true
                Layout.alignment: Qt.AlignVCenter
            }
        }

        // ===== 图表区：ChartView + LineSeries =====
        ChartView {
            id: chart
            Layout.fillWidth: true
            Layout.fillHeight: true
            antialiasing: true
            title: "正弦波形"
            legend.visible: false

            LineSeries {
                id: lineSeries
                // 内联声明坐标轴并自动 attach（与 Widgets 版 QValueAxis 对应）
                axisX: ValueAxis {
                    id: axisX
                    titleText: "Time (s)"
                    min: 0
                    max: 2.0
                }
                axisY: ValueAxis {
                    id: axisY
                    titleText: "Amplitude"
                    min: -1.2
                    max: 1.2
                }
            }
        }
    }

    /*
     * VM -> View 命令式刷新（UI-only 逻辑）
     * ------------------------------------------------------------------
     * vm.points 是 QVariantList，元素为 {t, y} 的 QVariantMap；
     * 刷新方式对齐 Widgets 版 SineView::updateChartFromPoints()：
     *   series->clear() + append 循环 + X 轴最近 2 秒自动滚动。
     * 图表重绘是纯 UI 表现，不归属 ViewModel 职责，故保留在 View 层。
     */
    Connections {
        target: root.vm

        function onPointsChanged() {
            var pts = root.vm.points
            lineSeries.clear()
            for (var i = 0; i < pts.length; i++) {
                lineSeries.append(pts[i].t, pts[i].y)
            }
            // X 轴自动滚动：显示最近 2 秒
            if (pts.length > 0) {
                var maxT = pts[pts.length - 1].t
                if (maxT > 2.0) {
                    axisX.min = maxT - 2.0
                    axisX.max = maxT
                } else {
                    axisX.min = 0
                    axisX.max = 2.0
                }
            }
        }

        // 幅值变更 -> Y 轴范围同步（对齐 Widgets 版 amplitudeChanged 处理）
        function onAmplitudeChanged() {
            var amp = root.vm.amplitude
            axisY.min = -amp * 1.2
            axisY.max = amp * 1.2
        }
    }
}
