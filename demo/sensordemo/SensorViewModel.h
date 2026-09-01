#pragma once

#include "BaseViewModel.h"

/*
 * SensorViewModel
 * ============================================================
 * 温度传感器 Demo 的 ViewModel
 *
 * 订阅 sensor/temperature、sensor/status
 * 暴露 Qt Property 给 View Binding
 * 接收 View 控件事件（onClicked 等），Publish sensor/cmd/* 指令
 *
 * 分层（write-viewmodel）：
 *   - SetupSubscriptions() 只做 Subscribe(...)；
 *   - ObserveData() 只按 tag 分派到私有 handler；
 *   - 业务逻辑（状态、告警判定）放在私有 handler，首行 LOG_DEBUG；
 *   - 事件通道重写 BaseViewModel 虚方法，senderId 走 EventIds 单源。
 */
class SensorViewModel : public BaseViewModel {
    Q_OBJECT

    Q_PROPERTY(double temperature READ temperature NOTIFY temperatureChanged)
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(int intervalMs READ intervalMs WRITE setIntervalMs NOTIFY intervalMsChanged)

public:
    explicit SensorViewModel(QObject* parent = nullptr);

    double temperature() const { return m_temperature; }
    bool running() const { return m_running; }
    QString status() const { return m_status; }
    int intervalMs() const { return m_intervalMs; }
    void setIntervalMs(int val);

    // 初始化时推送默认周期到 Model
    Q_INVOKABLE void publishDefaults();

signals:
    void temperatureChanged();
    void runningChanged();
    void statusChanged();
    void intervalMsChanged();

protected:
    void SetupSubscriptions() override;
    void ProcessData(const QString& tag, const QVariant& value) override;

    // ===== View 输入事件（重写 BaseViewModel 虚方法契约） =====
    void onClicked(const QString& senderId) override;
    void onValueChanged(int value, const QString& senderId) override;

private:
    // ===== 订阅 handler（ObserveData 只分派到私有函数） =====
    void handleTemperature(const QVariant& value);
    void handleStatus(const QVariant& value);

    void updateStatus(const QString& newStatus, bool running);

    double m_temperature = 25.0;
    bool   m_running     = false;
    int    m_intervalMs  = 500;
    QString m_status     = "stopped";
};

