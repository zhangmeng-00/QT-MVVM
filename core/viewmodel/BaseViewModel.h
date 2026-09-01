#pragma once
#include <QObject>
#include <QDateTime>
#include <QMutex>
#include <QPair>
#include <QList>
#include <QHash>
#include <atomic>
#include <functional>
#include <initializer_list>

#include "ActorObserve.h"

/*
 * BaseViewModel
 * ============================================================
 * - ViewModel 也是 Observe（订阅总线）
 * - 但它对 View 的输出是：Qt Property + signals
 */
class BaseViewModel : public ActorObserve {
    Q_OBJECT
public:
    using HandlerFunc = std::function<void(const QVariant&)>;
    explicit BaseViewModel(QObject* parent = nullptr)
        : ActorObserve(parent)
    {}
    ~BaseViewModel() override { m_shuttingDown.store(true); }

    // 公开的 Publish 槽，供 Binding 层调用
    // 通过元对象系统调用时需要是 slot 或 Q_INVOKABLE
    Q_INVOKABLE void Publish(const QString& tag, const QVariant& value) {
        Observe::Publish(tag, value);
    }

    /*
     * View 输入事件契约（虚方法）
     * ============================================================
     * View 层（QML 或 Widgets）只依赖本基类的虚方法契约与属性：
     *   - 事件通道：View 的控件操作调用对应虚方法（onClicked 等），
     *     由子类 override 实现业务（虚分派到具体 ViewModel）；
     *   - 数据通道：View 通过 Q_PROPERTY 元对象访问具体属性
     *     （属性声明在子类，见 QML `property: vm.xxx` 绑定）。
     * 这样 View 不依赖具体 ViewModel 类型，实现 View 与 VM 解耦。
     *
     * 注意：所有虚方法均无默认参数依赖——QML invokeMethod 忽略 C++
     * 默认参数，调用方必须显式传参（senderId 等）。
     */
    // ========== 按钮事件 ==========
    Q_INVOKABLE virtual void onClicked(const QString& senderId = QString()) {}
    Q_INVOKABLE virtual void onPressed(const QString& senderId = QString()) {}
    Q_INVOKABLE virtual void onReleased(const QString& senderId = QString()) {}
    Q_INVOKABLE virtual void onToggled(bool checked, const QString& senderId = QString()) {}

    // ========== 复选框/单选按钮 ==========
    Q_INVOKABLE virtual void onStateChanged(int state, const QString& senderId = QString()) {}

    // ========== 下拉框 ==========
    Q_INVOKABLE virtual void onCurrentIndexChanged(int index, const QString& senderId = QString()) {}
    Q_INVOKABLE virtual void onCurrentTextChanged(const QString& text, const QString& senderId = QString()) {}

    // ========== 数值输入 ==========
    Q_INVOKABLE virtual void onValueChanged(int value, const QString& senderId = QString()) {}
    Q_INVOKABLE virtual void onValueChangedDouble(double value, const QString& senderId = QString()) {}

    // ========== 文本输入 ==========
    Q_INVOKABLE virtual void onTextChanged(const QString& text, const QString& senderId = QString()) {}
    Q_INVOKABLE virtual void onTextEdited(const QString& text, const QString& senderId = QString()) {}
    Q_INVOKABLE virtual void onReturnPressed(const QString& senderId = QString()) {}

protected:
    void ObserveData(const QString& tag, const QVariant& value) override;
    void RegisterHandler(const QString& tag, HandlerFunc handler);
    void RegisterHandlers(std::initializer_list<QPair<QString, HandlerFunc>> handlers);

private:
    void Enqueue(const QString& tag, const QVariant& value);
    void Drain();
    QMutex m_queueMutex;
    QList<QPair<QString, QVariant>> m_queue;
    std::atomic<bool> m_drainScheduled{false};
    std::atomic<bool> m_shuttingDown{false};
    QHash<QString, HandlerFunc> m_handlers;
};
