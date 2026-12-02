#include "SineModel.h"

#include "AlwaysPolicy.h"
#include "app/Tags.h"

#include <QDebug>
#include <QtMath>
#include <memory>

SineModel::SineModel(QObject* parent, bool useSeparateThread)
    : BaseModel(parent, useSeparateThread)
{
}

void SineModel::initialize()
{
    SetupSubscriptions();
}

void SineModel::shutdown()
{
    if (m_timer && m_timer->isActive()) {
        m_timer->stop();
    }

}

void SineModel::SetupSubscriptions()
{
    setupTimer();

    if (m_subscriptionsConfigured) {
        return;
    }
    m_subscriptionsConfigured = true;

    Subscribe(SineTags::Start, QVariant(false),
              std::make_shared<AlwaysPolicy>());
    Subscribe(SineTags::Stop, QVariant(false),
              std::make_shared<AlwaysPolicy>());
    Subscribe(SineTags::Pause, QVariant(false),
              std::make_shared<AlwaysPolicy>());
    Subscribe(SineTags::Frequency, QVariant(1.0),
              std::make_shared<AlwaysPolicy>());
    Subscribe(SineTags::Amplitude, QVariant(1.0),
              std::make_shared<AlwaysPolicy>());
    Subscribe(SineTags::Phase, QVariant(0.0),
              std::make_shared<AlwaysPolicy>());

    // 纯转发：lambda 只调用私有 handler，业务逻辑在 handler 内。
    RegisterHandlers({
        {SineTags::Start,      [this](const QVariant& v) { handleStartCommand(v); }},
        {SineTags::Stop,       [this](const QVariant& v) { handleStopCommand(v); }},
        {SineTags::Pause,      [this](const QVariant& v) { handlePauseCommand(v); }},
        {SineTags::Frequency,  [this](const QVariant& v) { handleFrequencyCommand(v); }},
        {SineTags::Amplitude,  [this](const QVariant& v) { handleAmplitudeCommand(v); }},
        {SineTags::Phase,      [this](const QVariant& v) { handlePhaseCommand(v); }},
    });
}

// ============================================================
// 命令 handler（write-model：私有成员函数）
// ============================================================

void SineModel::handleStartCommand(const QVariant& value)
{

    if (!value.toBool()) {
        return;
    }
    m_running = true;
    m_paused = false;
    startTimer();
    Publish(SineTags::Status, QVariant("running"));

}

void SineModel::handleStopCommand(const QVariant& value)
{

    if (!value.toBool()) {
        return;
    }
    m_running = false;
    m_paused = false;
    m_currentT = 0.0;
    stopTimer();
    Publish(SineTags::Status, QVariant("stopped"));

}

void SineModel::handlePauseCommand(const QVariant& value)
{

    // 只有活动采样会话才能暂停或继续。
    if (!m_running || !value.toBool()) {
        return;
    }
    m_paused = !m_paused;
    if (m_paused) {
        stopTimer();
        Publish(SineTags::Status, QVariant("paused"));

    } else {
        startTimer();
        Publish(SineTags::Status, QVariant("running"));

    }
}

void SineModel::handleFrequencyCommand(const QVariant& value)
{

    m_frequency = qMax(1.0, qMin(1000.0, value.toDouble()));
}

void SineModel::handleAmplitudeCommand(const QVariant& value)
{

    m_amplitude = qMax(0.0, qMin(10.0, value.toDouble()));
}

void SineModel::handlePhaseCommand(const QVariant& value)
{

    m_phase = qMax(0.0, qMin(360.0, value.toDouble()));
}

// ============================================================
// 定时器与采样
// ============================================================

void SineModel::setupTimer()
{
    if (m_timerConfigured) {
        return;
    }

    /*
     * 定时器职责：
     *   - 在模型所属线程中周期性触发采样
     *   - 不参与 UI 绘制，只发布 sine/point
     *
     * 约束：
     *   - AppContext 实际调用的是 SetupSubscriptions()
     *   - 独立线程模型不能启动构造线程中创建的 QTimer
     */
    m_timer = new QTimer(this);
    m_timer->setInterval(m_intervalMs);
    QObject::connect(m_timer, &QTimer::timeout,
                     this, &SineModel::onTimerTick,
                     Qt::DirectConnection);
    m_timerConfigured = true;

}

void SineModel::startTimer()
{
    setupTimer();
    m_timer->start(m_intervalMs);
}

void SineModel::stopTimer()
{
    if (m_timer && m_timer->isActive()) {
        m_timer->stop();
    }
}

void SineModel::onTimerTick()
{
    if (!m_running || m_paused) {
        return;
    }

    // y = A * sin(2π * f * t + φ)
    double phaseRad = m_phase * M_PI / 180.0;
    double y = m_amplitude * qSin(2.0 * M_PI * m_frequency * m_currentT + phaseRad);

    // Qt 通用类型：QVariantMap 承载单点（t, y）
    QVariantMap point;
    point["t"] = m_currentT;
    point["y"] = y;

    Publish(SineTags::Point, QVariant::fromValue(point));

    m_currentT += m_intervalMs / 1000.0;
}
