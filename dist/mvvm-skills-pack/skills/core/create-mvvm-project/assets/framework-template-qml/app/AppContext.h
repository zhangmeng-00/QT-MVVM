#pragma once

#include <QObject>
#include <QThread>
#include <QVector>
#include <QPointer>
#include <QDebug>
#include <QMetaObject>

#include <functional>
#include <memory>
#include <type_traits>

#include "Mediator.h"
#include "Observe.h"


class AppContext : public QObject
{
    Q_OBJECT
public:
    static AppContext& instance();

    explicit AppContext(QObject* parent = nullptr);
    ~AppContext();

    Mediator* mediator() const;

    // --------- 线程安全：所有 mediator 调用都走这里 ----------
    bool ConnectObserve(Observe* obs);
    /* 在外部观察者归属线程注销；重复调用安全。 */
    void DisconnectObserve(Observe* obs);

    /*
     * 移除并销毁托管组件
     *
     * 参数说明：
     *   - component：由 AddComponent() 创建的 QObject
     *
     * 返回值：组件是否已在其所属线程安全销毁。所属线程已停止时返回 false，
     * 保留托管关系，外部线程所有者恢复事件循环后可重试。调用期间须保持事件循环可用。
     */
    bool RemoveComponent(QObject* component);
    /* 关闭钩子在停止投递后、组件归属线程析构前执行。 */
    bool RemoveComponent(QObject* component, const std::function<void()>& beforeDestroy);

    // 线程安全 wrapper：所有 mediator 调用都走这里
    template<typename Fn>
    void InvokeOnMediator(Fn&& fn)
    {
        if (!m_mediator) return;

        // Qt5.15 支持 functor invoke
        QMetaObject::invokeMethod(
            m_mediator,
            [f = std::forward<Fn>(fn)]() mutable { f(); },
            Qt::QueuedConnection
            );
    }

    // --------- 组件容器：统一创建/托管 QObject（Model/Actor/Service/Driver…） ----------
    template<typename T, typename... Args>
    typename std::enable_if<std::is_base_of<QObject, T>::value, T*>::type
    AddComponent(Args&&... args)
    {
        // 统一把 parent 设为 AppContext，这样生命周期由 AppContext 托管
        if (QThread::currentThread() != thread()) return nullptr;
        T* obj = new T(std::forward<Args>(args)...);
        if (obj->thread() == thread()) {
            obj->setParent(this);
        }
        m_components.push_back(obj);

        // 如果它也是 Observe，就自动 ConnectObserve（线程安全）
        if (auto obs = dynamic_cast<Observe*>(obj)) {
            if (!ConnectObserve(obs)) {
                RemoveComponent(obj);
                return nullptr;
            }
        }
        return obj;
    }


private:
    void shutdownMediatorThread();

private:
    Mediator*  m_mediator = nullptr;
    QThread*   m_mediatorThread = nullptr;

    QVector<QPointer<QObject>> m_components;

};
