#pragma once

#include "BaseViewModel.h"

#include <QColor>
#include <QVariantList>
#include <QList>
#include <QPair>

/*
 * SineViewModel（QML 变体）
 * ============================================================
 * 正弦波 Demo 的 ViewModel
 *
 * 与 Widgets 模板 SineViewModel 的差异：
 *   - 暴露给 QML 使用：构造为默认构造（QML 实例化需要），并新增
 *     Q_INVOKABLE start() / pause() / stop() / connectToAppContext()。
 *     （Widgets 模板通过受保护的 onClicked/onValueChanged* 转发按钮事件；
 *      QML 无 senderId 概念，改为直接调用 Q_INVOKABLE 方法。）
 *   - 订阅 sine/point、sine/status；暴露 Qt Property 供 QML 声明式绑定。
 *   - Q_PROPERTY 的 WRITE setter 保持 public，QML 中可直接
 *     viewModel.frequency = x 触发 setFrequency（含钳制 + 发信号）。
 */
class SineViewModel : public BaseViewModel {
    Q_OBJECT

    Q_PROPERTY(QVariantList points READ points NOTIFY pointsChanged)
    Q_PROPERTY(double amplitude READ amplitude WRITE setAmplitude NOTIFY amplitudeChanged)
    Q_PROPERTY(double frequency READ frequency WRITE setFrequency NOTIFY frequencyChanged)
    Q_PROPERTY(double phase READ phase WRITE setPhase NOTIFY phaseChanged)
    Q_PROPERTY(int sampleCount READ sampleCount WRITE setSampleCount NOTIFY sampleCountChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QColor statusColor READ statusColor NOTIFY statusColorChanged)

public:
    explicit SineViewModel(QObject* parent = nullptr);

    QVariantList points() const;
    double amplitude() const { return m_amplitude; }
    void setAmplitude(double val);
    double frequency() const { return m_frequency; }
    void setFrequency(double val);
    double phase() const { return m_phase; }
    void setPhase(double val);
    int sampleCount() const { return m_sampleCount; }
    void setSampleCount(int val);
    QString status() const { return m_status; }
    QColor statusColor() const { return m_statusColor; }

    // 初始化时推送默认参数到 Model（QML Component.onCompleted 调用）
    Q_INVOKABLE void publishDefaults();

    // ===== QML 按钮命令（QML 侧直接调用，替代 Widgets 的 senderId 转发）=====
    Q_INVOKABLE void start();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void stop();

    // 把本 ViewModel 注册到 AppContext 的 Mediator（QML Component.onCompleted 调用；
    // ConnectObserve 内部会执行 SetupSubscriptions）
    Q_INVOKABLE void connectToAppContext();

signals:
    void pointsChanged();
    void amplitudeChanged();
    void frequencyChanged();
    void phaseChanged();
    void sampleCountChanged();
    void statusChanged();
    void statusColorChanged();

protected:
    void SetupSubscriptions() override;
    void ObserveData(const QString& tag, const QVariant& value) override;

private:
    void updateStatus(const QString& newStatus);
    QVariantList bufferToVariantList() const;

    // 滑动窗口缓冲区
    QList<QPair<double, double>> m_buffer;
    static const int MAX_BUFFER_SIZE = 500;

    // 参数镜像
    double m_amplitude = 1.0;
    double m_frequency = 100.0;
    double m_phase     = 0.0;
    int    m_sampleCount = 100;

    QString m_status      = "stopped";
    QColor  m_statusColor = Qt::gray;
};
