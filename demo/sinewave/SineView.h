#pragma once

#include <QWidget>
#include <QSlider>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>

class BaseViewModel;
class SineViewModel;   // 仅供 viewModelAs() 的 qobject_cast 使用（数据通道）
class LogListView;

namespace QtCharts {
class QChart;
class QChartView;
class QLineSeries;
class QValueAxis;
}

/*
 * SineView
 * ============================================================
 * 正弦波 Demo 主界面
 *
 * 布局：
 * - 顶部：启动/暂停/停止 + 状态指示灯
 * - 中间：QChartView（左）+ 控制面板（右）
 * - 底部：LogListView（嵌入）
 */
class SineView : public QWidget {
    Q_OBJECT
public:
    /*
     * 构造函数
     *
     * 参数说明：
     *   - parent：父窗口
     *   - externalViewModel：外部注入的共享 ViewModel（双视图 harness 使用）。
     *     类型为基类 BaseViewModel*（View 只依赖基类虚方法契约，事件通道解耦）；
     *     为 nullptr（默认）时 View 自建 VM 并负责 Mediator 接入与默认参数推送；
     *     非 nullptr 时 View 只做消费方，VM 的接入与初始化由调用方负责，
     *     避免同一 VM 被重复 ConnectObserve / publishDefaults。
     */
    explicit SineView(QWidget* parent = nullptr,
                      BaseViewModel* externalViewModel = nullptr);
    ~SineView() override;

    /*
     * viewModel() —— 契约访问（事件通道）
     * 返回基类指针，调用方通过基类虚方法契约（onClicked 等）驱动 VM。
     */
    BaseViewModel* viewModel() const { return m_viewModel; }

    /*
     * viewModelAs() —— 数据属性访问（数据通道）
     * 返回具体 SineViewModel 指针；调用方需要具体属性/信号时使用，
     * 经 qobject_cast 安全转换（类型不符时返回 nullptr）。
     */
    SineViewModel* viewModelAs() const;
    LogListView* logListView() const { return m_logListView; }

private:
    void setupUI();
    void setupChart();
    void setupControls();
    void setupBindings();
    void setupConnections();
    void updateChartFromPoints();

    // ViewModel（基类契约指针：事件通道走基类虚方法，数据通道经 qobject_cast 访问子类）
    BaseViewModel* m_viewModel = nullptr;

    // 日志列表（嵌入框架组件）
    LogListView* m_logListView = nullptr;

    // Chart 组件
    QtCharts::QChart*      m_chart      = nullptr;
    QtCharts::QChartView*  m_chartView  = nullptr;
    QtCharts::QLineSeries* m_series     = nullptr;
    QtCharts::QValueAxis*  m_axisX      = nullptr;
    QtCharts::QValueAxis*  m_axisY      = nullptr;

    // 控制控件
    QPushButton* m_startBtn  = nullptr;
    QPushButton* m_pauseBtn  = nullptr;
    QPushButton* m_stopBtn   = nullptr;
    QLabel*      m_statusLabel = nullptr;

    QSlider* m_freqSlider   = nullptr;
    QLabel*  m_freqLabel    = nullptr;

    QSlider* m_ampSlider    = nullptr;
    QLabel*  m_ampLabel     = nullptr;

    QSlider* m_phaseSlider  = nullptr;
    QLabel*  m_phaseLabel   = nullptr;

    QSlider* m_sampleSlider = nullptr;
    QLabel*  m_sampleLabel  = nullptr;
};
