#include "SineView.h"
#include "SineViewModel.h"
#include "SineViewEventIds.h"
#include "Binding.h"
#include "AppContext.h"

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QDebug>
#include <QSignalBlocker>

SineView::SineView(QWidget* parent, BaseViewModel* externalViewModel)
    : QWidget(parent)
    , m_viewModel(externalViewModel ? externalViewModel : new SineViewModel(this))
{
    setupUI();
    setupChart();
    setupControls();
    setupBindings();
    setupConnections();


    /*
     * 仅自建 VM 时负责 Mediator 接入与默认参数推送；
     * 外部注入（双视图 harness）时由调用方统一接入共享 VM，
     * 避免同一 VM 被重复 ConnectObserve（重复订阅）与重复 publishDefaults。
     */
    if (!externalViewModel) {
        AppContext::instance().ConnectObserve(m_viewModel);
        /* 仅注销自建 VM。若 VM 先被释放，Qt 自动移除这个连接。 */
        connect(this, &QObject::destroyed, m_viewModel, [vm = m_viewModel]() {
            AppContext::instance().DisconnectObserve(vm);
        });
        // publishDefaults 为 SineViewModel 特有方法（数据通道留子类），经 qobject_cast 访问
        if (auto* vm = qobject_cast<SineViewModel*>(m_viewModel)) {
            vm->publishDefaults();
        }
    }
}

SineView::~SineView()
{
}

SineViewModel* SineView::viewModelAs() const
{
    // 数据通道：具体类型访问经 qobject_cast 安全转换（类型不符返回 nullptr）
    return qobject_cast<SineViewModel*>(m_viewModel);
}

void SineView::setupUI()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(6);

    // ===== 顶部按钮栏 =====
    auto* topBar = new QHBoxLayout();

    m_startBtn = new QPushButton(QStringLiteral("启动"));
    m_startBtn->setObjectName(QStringLiteral("startButton"));
    m_pauseBtn = new QPushButton(QStringLiteral("暂停"));
    m_pauseBtn->setObjectName(QStringLiteral("pauseButton"));
    m_stopBtn  = new QPushButton(QStringLiteral("停止"));
    m_stopBtn->setObjectName(QStringLiteral("stopButton"));
    m_statusLabel = new QLabel(QStringLiteral("● stopped"));
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));

    m_startBtn->setMinimumWidth(80);
    m_pauseBtn->setMinimumWidth(80);
    m_stopBtn->setMinimumWidth(80);
    m_statusLabel->setStyleSheet("font-size: 14px; font-weight: bold; color: #9E9E9E;");

    topBar->addWidget(m_startBtn);
    topBar->addWidget(m_pauseBtn);
    topBar->addWidget(m_stopBtn);
    topBar->addStretch();
    topBar->addWidget(m_statusLabel);
    mainLayout->addLayout(topBar);

    // ===== 中间区域：chart + controls =====
    auto* middleLayout = new QHBoxLayout();

    // --- Chart ---
    m_chartView = new QtCharts::QChartView();
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setMinimumSize(500, 300);
    middleLayout->addWidget(m_chartView, 3);

    // --- 控制面板 ---
    auto* controlsGroup = new QGroupBox(QStringLiteral("参数控制"));
    auto* controlsLayout = new QVBoxLayout(controlsGroup);
    controlsLayout->setSpacing(10);

    // 频率
    controlsLayout->addWidget(new QLabel(QStringLiteral("频率 (Hz):")));
    m_freqSlider = new QSlider(Qt::Horizontal);
    m_freqSlider->setRange(1, 1000);
    m_freqSlider->setValue(1);
    m_freqLabel = new QLabel(QStringLiteral("1"));
    auto* freqRow = new QHBoxLayout();
    freqRow->addWidget(m_freqSlider, 1);
    freqRow->addWidget(m_freqLabel);
    controlsLayout->addLayout(freqRow);

    // 幅值
    controlsLayout->addWidget(new QLabel(QStringLiteral("幅值:")));
    m_ampSlider = new QSlider(Qt::Horizontal);
    m_ampSlider->setRange(0, 100);  // /10 = 0.0 ~ 10.0
    m_ampSlider->setValue(10);       // default 1.0
    m_ampLabel = new QLabel(QStringLiteral("1.0"));
    auto* ampRow = new QHBoxLayout();
    ampRow->addWidget(m_ampSlider, 1);
    ampRow->addWidget(m_ampLabel);
    controlsLayout->addLayout(ampRow);

    // 相位
    controlsLayout->addWidget(new QLabel(QStringLiteral("相位 (度):")));
    m_phaseSlider = new QSlider(Qt::Horizontal);
    m_phaseSlider->setRange(0, 360);
    m_phaseSlider->setValue(0);
    m_phaseLabel = new QLabel(QStringLiteral("0"));
    auto* phaseRow = new QHBoxLayout();
    phaseRow->addWidget(m_phaseSlider, 1);
    phaseRow->addWidget(m_phaseLabel);
    controlsLayout->addLayout(phaseRow);

    // 采样点数
    controlsLayout->addWidget(new QLabel(QStringLiteral("显示缓冲点数:")));
    m_sampleSlider = new QSlider(Qt::Horizontal);
    m_sampleSlider->setObjectName(QStringLiteral("sampleSlider"));
    m_sampleSlider->setRange(10, 500);
    m_sampleSlider->setValue(100);
    m_sampleLabel = new QLabel(QStringLiteral("100"));
    auto* sampleRow = new QHBoxLayout();
    sampleRow->addWidget(m_sampleSlider, 1);
    sampleRow->addWidget(m_sampleLabel);
    controlsLayout->addLayout(sampleRow);

    controlsLayout->addStretch();
    middleLayout->addWidget(controlsGroup, 1);
    mainLayout->addLayout(middleLayout, 1);

    // ===== 底部日志列表 =====

    setWindowTitle(QStringLiteral("Sine Wave Demo"));
    resize(1000, 700);
}

void SineView::setupChart()
{
    m_chart = new QtCharts::QChart();
    m_chart->setTitle(QStringLiteral("正弦波形"));
    m_chart->legend()->hide();

    m_series = new QtCharts::QLineSeries();
    m_chart->addSeries(m_series);

    m_axisX = new QtCharts::QValueAxis();
    m_axisX->setTitleText(QStringLiteral("Time (s)"));
    m_axisX->setRange(0, 2.0);
    m_chart->addAxis(m_axisX, Qt::AlignBottom);
    m_series->attachAxis(m_axisX);

    m_axisY = new QtCharts::QValueAxis();
    m_axisY->setTitleText(QStringLiteral("Amplitude"));
    m_axisY->setRange(-1.2, 1.2);
    m_chart->addAxis(m_axisY, Qt::AlignLeft);
    m_series->attachAxis(m_axisY);

    m_chartView->setChart(m_chart);
}

void SineView::setupControls()
{
    // 滑块值变更 → 更新显示的 label + 触发 ViewModel（事件通道：基类虚方法，虚分派到子类）
    QObject::connect(m_freqSlider, &QSlider::valueChanged,
                     this, [this](int val) {
        m_freqLabel->setText(QString::number(val));
        m_viewModel->onValueChangedDouble(static_cast<double>(val), SineViewEventIds::FrequencySlider);
    });

    QObject::connect(m_ampSlider, &QSlider::valueChanged,
                     this, [this](int val) {
        double amp = val / 10.0;
        m_ampLabel->setText(QString::number(amp, 'f', 1));
        m_viewModel->onValueChangedDouble(amp, SineViewEventIds::AmplitudeSlider);
    });

    QObject::connect(m_phaseSlider, &QSlider::valueChanged,
                     this, [this](int val) {
        m_phaseLabel->setText(QString::number(val));
        m_viewModel->onValueChangedDouble(static_cast<double>(val), SineViewEventIds::PhaseSlider);
    });

    QObject::connect(m_sampleSlider, &QSlider::valueChanged,
                     this, [this](int val) {
        m_sampleLabel->setText(QString::number(val));
        m_viewModel->onValueChanged(val, SineViewEventIds::SampleCountSlider);
    });

    // 按钮 → ViewModel（事件通道：基类虚方法，虚分派到子类）
    QObject::connect(m_startBtn, &QPushButton::clicked,
                     this, [this]() {
        m_viewModel->onClicked(SineViewEventIds::StartButton);
    });

    QObject::connect(m_pauseBtn, &QPushButton::clicked,
                     this, [this]() {
        m_viewModel->onClicked(SineViewEventIds::PauseButton);
    });

    QObject::connect(m_stopBtn, &QPushButton::clicked,
                     this, [this]() {
        m_viewModel->onClicked(SineViewEventIds::StopButton);
    });
}

void SineView::setupBindings()
{
    // VM Property → View 控件 (Binding)
    Binding::BindProperty(m_statusLabel, "text", m_viewModel, "status");
    // Note: statusColor 绑定到 styleSheet 无法直接用 Property
    // 改用下面的 setupConnections 处理
}

void SineView::setupConnections()
{
    // 数据通道：SineViewModel 特有信号/属性需具体类型访问，
    // 经 qobject_cast 局部变量获取（仅事件通道解耦，数据通道留子类）
    auto* vm = qobject_cast<SineViewModel*>(m_viewModel);
    if (!vm) {
        return;
    }

    // 双视图下另一页也可以调整信号参数，更新滑块时阻断反向事件。
    connect(vm, &SineViewModel::frequencyChanged, this, [this, vm]() {
        const QSignalBlocker blocker(m_freqSlider);
        m_freqSlider->setValue(qRound(vm->frequency()));
        m_freqLabel->setNum(vm->frequency());
    });
    connect(vm, &SineViewModel::phaseChanged, this, [this, vm]() {
        const QSignalBlocker blocker(m_phaseSlider);
        m_phaseSlider->setValue(qRound(vm->phase()));
        m_phaseLabel->setNum(vm->phase());
    });
    // 回显外部命令或另一视图的调整，避免滑块反向重发消息。
    connect(vm, &SineViewModel::sampleCountChanged, this, [this, vm]() {
        const QSignalBlocker blocker(m_sampleSlider);
        m_sampleSlider->setValue(vm->sampleCount());
        m_sampleLabel->setNum(vm->sampleCount());
    });
    connect(vm, &SineViewModel::statusChanged, this, [this, vm]() {
        m_pauseBtn->setText(vm->status() == "paused" ? tr("继续") : tr("暂停"));
    });
    // points 变更 → 重绘 chart
    QObject::connect(vm, &SineViewModel::pointsChanged,
                     this, &SineView::updateChartFromPoints);

    // status 变更 → 更新 label 颜色
    QObject::connect(vm, &SineViewModel::statusColorChanged,
                     this, [this, vm]() {
        QColor c = vm->statusColor();
        m_statusLabel->setStyleSheet(
            QString("font-size: 14px; font-weight: bold; color: %1;")
                .arg(c.name()));
    });

    // amplitude 变更 → 更新 Y 轴范围
    QObject::connect(vm, &SineViewModel::amplitudeChanged,
                     this, [this, vm]() {
        double amp = vm->amplitude();
        const QSignalBlocker blocker(m_ampSlider);
        m_ampSlider->setValue(qRound(amp * 10));
        m_ampLabel->setText(QString::number(amp, 'f', 1));
        m_axisY->setRange(-amp * 1.2, amp * 1.2);
    });

    // 初始状态
    m_statusLabel->setStyleSheet(
        QString("font-size: 14px; font-weight: bold; color: %1;")
            .arg(vm->statusColor().name()));
    m_statusLabel->setText(vm->status());
}

void SineView::updateChartFromPoints()
{
    // 数据通道：points() 为 SineViewModel 特有属性，经 qobject_cast 访问
    auto* vm = qobject_cast<SineViewModel*>(m_viewModel);
    if (!vm) {
        return;
    }
    QVariantList points = vm->points();
    m_series->clear();

    if (points.isEmpty()) {
        return;
    }

    double minT = points.first().toMap()["t"].toDouble();
    double maxT = points.last().toMap()["t"].toDouble();

    for (const QVariant& p : points) {
        QVariantMap item = p.toMap();
        m_series->append(item["t"].toDouble(), item["y"].toDouble());
    }

    // X 轴自动滚动：显示最近 2 秒
    if (maxT > 2.0) {
        m_axisX->setRange(maxT - 2.0, maxT);
    } else {
        m_axisX->setRange(0, 2.0);
    }
}
