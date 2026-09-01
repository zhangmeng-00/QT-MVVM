#include "SensorViewModel.h"
#include "SensorViewEventIds.h"

#include "AlwaysPolicy.h"
#include "Logger.h"

SensorViewModel::SensorViewModel(QObject* parent)
    : BaseViewModel(parent)
{
}

void SensorViewModel::setIntervalMs(int val)
{
    int clamped = qBound(100, val, 5000);
    if (m_intervalMs == clamped) {
        return;
    }
    m_intervalMs = clamped;
    emit intervalMsChanged();
}

void SensorViewModel::publishDefaults()
{
    Publish("sensor/cmd/interval", QVariant(m_intervalMs));
}

void SensorViewModel::SetupSubscriptions()
{
    Subscribe("sensor/temperature", QVariant(0.0),
              std::make_shared<AlwaysPolicy>());
    Subscribe("sensor/status", QVariant("stopped"),
              std::make_shared<AlwaysPolicy>(true)); // sticky：晚订阅立即拿到当前状态
}

void SensorViewModel::ProcessData(const QString& tag, const QVariant& value)
{
    if (tag == "sensor/temperature") {
        handleTemperature(value);
    } else if (tag == "sensor/status") {
        handleStatus(value);
    }
}

// ============================================================
// 订阅 handler（私有成员函数，首行 LOG_DEBUG）
// ============================================================

void SensorViewModel::handleTemperature(const QVariant& value)
{
    LOG_DEBUG("SensorViewModel", "sensor/temperature received");

    double t = value.toDouble();
    if (qFuzzyCompare(m_temperature, t)) {
        return;
    }
    m_temperature = t;
    emit temperatureChanged();
}

void SensorViewModel::handleStatus(const QVariant& value)
{
    LOG_DEBUG("SensorViewModel", QString("sensor/status = %1").arg(value.toString()));
    updateStatus(value.toString(), value.toString() == "running");
}

void SensorViewModel::updateStatus(const QString& newStatus, bool running)
{
    if (m_status == newStatus && m_running == running) {
        return;
    }
    m_status = newStatus;
    m_running = running;
    emit statusChanged();
    emit runningChanged();
}

// ============================================================
// View 输入事件（BaseViewModel 虚方法契约，senderId 走 EventIds 单源）
// ============================================================

void SensorViewModel::onClicked(const QString& senderId)
{
    if (senderId == SensorViewEventIds::StartButton) {
        Publish("sensor/cmd/start", QVariant(true));
    } else if (senderId == SensorViewEventIds::StopButton) {
        Publish("sensor/cmd/stop", QVariant(true));
    }
}

void SensorViewModel::onValueChanged(int value, const QString& senderId)
{
    if (senderId == SensorViewEventIds::IntervalSlider) {
        setIntervalMs(value);
        Publish("sensor/cmd/interval", QVariant(value));
    }
}

