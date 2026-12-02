#include "SineViewModel.h"
#include "SineViewEventIds.h"

#include "AlwaysPolicy.h"
#include "app/Tags.h"

#include <QVariantMap>
#include <QDebug>

SineViewModel::SineViewModel(QObject* parent)
    : BaseViewModel(parent)
{
}

QVariantList SineViewModel::points() const
{
    return bufferToVariantList();
}

void SineViewModel::setAmplitude(double val)
{
    if (qFuzzyCompare(m_amplitude, val)) {
        return;
    }
    m_amplitude = qMax(0.0, qMin(10.0, val));
    emit amplitudeChanged();
}

void SineViewModel::setFrequency(double val)
{
    if (qFuzzyCompare(m_frequency, val)) {
        return;
    }
    m_frequency = qMax(1.0, qMin(1000.0, val));
    emit frequencyChanged();
}

void SineViewModel::setPhase(double val)
{
    if (qFuzzyCompare(m_phase, val)) {
        return;
    }
    m_phase = qMax(0.0, qMin(360.0, val));
    emit phaseChanged();
}

void SineViewModel::setSampleCount(int val)
{
    val = qBound(10, val, 500);
    if (m_sampleCount == val) {
        return;
    }
    m_sampleCount = val;
    // 缩短缓冲时立即刷新，包括已暂停和已停止的界面。
    if (m_buffer.size() > val) {
        m_buffer.erase(m_buffer.begin(), m_buffer.end() - val);
        emit pointsChanged();
    }
    emit sampleCountChanged();
}

void SineViewModel::publishDefaults()
{
    Publish(SineTags::Frequency, QVariant(m_frequency));
    Publish(SineTags::Amplitude, QVariant(m_amplitude));
    Publish(SineTags::Phase, QVariant(m_phase));
    Publish(SineTags::SampleCount, QVariant(m_sampleCount));
}

void SineViewModel::SetupSubscriptions()
{
    // 兼容直接发布旧点数命令的调用方。显示容量仅由 VM 持有。
    Subscribe(SineTags::SampleCount, QVariant(100), std::make_shared<AlwaysPolicy>());
    Subscribe(SineTags::Point, QVariant::fromValue(QVariantMap()),
              std::make_shared<AlwaysPolicy>());
    Subscribe(SineTags::Status, QVariant("stopped"),
              std::make_shared<AlwaysPolicy>(true)); // sticky：晚订阅立即得到当前状态

    RegisterHandlers({
        {SineTags::SampleCount, [this](const QVariant& v) { setSampleCount(v.toInt()); }},
        {SineTags::Point,
         [this](const QVariant& value) { handlePoint(value); }},
        {SineTags::Status,
         [this](const QVariant& value) { handleStatus(value); }},
    });
}

// ============================================================
// 订阅 handler
// ============================================================

void SineViewModel::handlePoint(const QVariant& value)
{
    QVariantMap point = value.toMap();
    double t = point["t"].toDouble();
    double y = point["y"].toDouble();

    // 停止后重启会从 t=0 采样，清掉上一段曲线以免折返。
    if (!m_buffer.isEmpty() && t <= m_buffer.last().first) {
        m_buffer.clear();
    }
    m_buffer.append({t, y});
    while (m_buffer.size() > m_sampleCount) {
        m_buffer.removeFirst();
    }

    emit pointsChanged();
}

void SineViewModel::handleStatus(const QVariant& value)
{
    updateStatus(value.toString());
}

void SineViewModel::updateStatus(const QString& newStatus)
{
    if (m_status == newStatus) {
        return;
    }
    m_status = newStatus;

    if (m_status == "running") {
        m_statusColor = QColor("#2E7D32");  // green
    } else if (m_status == "paused") {
        m_statusColor = QColor("#F57C00");  // orange
    } else {
        m_statusColor = QColor("#9E9E9E");  // gray
    }

    emit statusChanged();
    emit statusColorChanged();
}

// ============================================================
// View 输入事件（BaseViewModel 虚方法契约，senderId 走 EventIds 单源）
// ============================================================

void SineViewModel::onClicked(const QString& senderId)
{
    if (senderId == SineViewEventIds::StartButton) {
        Publish(SineTags::Start, QVariant(true));
    } else if (senderId == SineViewEventIds::PauseButton) {
        Publish(SineTags::Pause, QVariant(true));
    } else if (senderId == SineViewEventIds::StopButton) {
        Publish(SineTags::Stop, QVariant(true));
    }
}

void SineViewModel::onValueChangedDouble(double value, const QString& senderId)
{
    if (senderId == SineViewEventIds::FrequencySlider) {
        setFrequency(value);
        Publish(SineTags::Frequency, QVariant(value));
    } else if (senderId == SineViewEventIds::AmplitudeSlider) {
        setAmplitude(value);
        Publish(SineTags::Amplitude, QVariant(value));
    } else if (senderId == SineViewEventIds::PhaseSlider) {
        setPhase(value);
        Publish(SineTags::Phase, QVariant(value));
    }
}

void SineViewModel::onValueChanged(int value, const QString& senderId)
{
    if (senderId == SineViewEventIds::SampleCountSlider) {
        // 保留旧事件接口的同步属性回显，消息也供已有订阅方使用。
        setSampleCount(value);
        Publish(SineTags::SampleCount, QVariant(value));
    }
}

QVariantList SineViewModel::bufferToVariantList() const
{
    QVariantList list;
    list.reserve(m_buffer.size());
    for (const auto& pair : m_buffer) {
        QVariantMap point;
        point["t"] = pair.first;
        point["y"] = pair.second;
        list.append(point);
    }
    return list;
}
