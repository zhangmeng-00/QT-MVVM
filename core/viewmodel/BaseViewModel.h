#pragma once
#include <QObject>
#include <QDateTime>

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
    explicit BaseViewModel(QObject* parent = nullptr)
        : ActorObserve(parent)
    {}

    // 公开的 Publish 槽，供 Binding 层调用
    // 通过元对象系统调用时需要是 slot 或 Q_INVOKABLE
    Q_INVOKABLE void Publish(const QString& tag, const QVariant& value) {
        Observe::Publish(tag, value);
    }

    // ========== 语义事件入口（QML 推荐） ==========
    // QML 声明式事件处理直接调用语义方法，无需 senderId 间接层。
    // 注意：无默认参数——QML invokeMethod 忽略 C++ 默认参数。
    Q_INVOKABLE virtual void start() {}
    Q_INVOKABLE virtual void stop() {}

    // ========== 统一事件入口（Widgets convention） ==========
    // senderId 字符串路由为 Widgets signal/slot 映射设计；
    // QML 声明式事件处理（每个控件的 onClicked 独立作用域）使用上面的语义方法。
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
           // 子类实现 ObserveData(tag, value)
};
