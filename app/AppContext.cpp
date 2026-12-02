#include "AppContext.h"

#include "ActorObserve.h"
#include <QCoreApplication>
#include <algorithm>
#include <QMutexLocker>

namespace {
/* 同线程直接执行，跨线程等待事件完成；被调用线程必须有活动的事件循环。 */
template<class Fn>
bool onOwner(QObject* object, Fn&& action)
{
    if (object->thread() == QThread::currentThread()) {
        action();
        return true;
    }
    return QMetaObject::invokeMethod(object, std::forward<Fn>(action), Qt::BlockingQueuedConnection);
}
}

AppContext& AppContext::instance()
{
    static QMutex mutex;
    static std::unique_ptr<AppContext> ctx;
    QMutexLocker lock(&mutex);
    if (!ctx) {
        ctx = std::make_unique<AppContext>();
        // Qt 事件分派器尚在时释放剩余组件和线程，避免进程静态析构阶段再排队。
        qAddPostRoutine([]() { ctx.reset(); });
    }
    return *ctx;
}

AppContext::AppContext(QObject* parent)
    : QObject(parent)
{
    m_mediator = new Mediator();
    m_mediatorThread = new QThread(this);

    m_mediator->moveToThread(m_mediatorThread);
    connect(m_mediatorThread, &QThread::finished, m_mediator, &QObject::deleteLater);

    m_mediatorThread->start();
}

AppContext::~AppContext()
{
    const auto components = m_components;
    for (auto it = components.crbegin(); it != components.crend(); ++it) {
        RemoveComponent(*it);
    }
    shutdownMediatorThread();
}

Mediator* AppContext::mediator() const
{
    return m_mediator;
}

/*
 * 按观察者所属线程串行化登记和设置。屏障返回时，此前发出的订阅请求均已处理。
 * Mediator 不阻塞等待正在向它同步登记的其他线程。
 */
bool AppContext::ConnectObserve(Observe* obs)
{
    if (!obs || !m_mediator) return false;
    if (QThread::currentThread() == m_mediator->thread() && obs->thread() != m_mediator->thread())
        return false;
    bool ready = false;
    const bool invoked = onOwner(obs, [&]() {
        bool added = false;
        if (!onOwner(m_mediator, [&]() { added = m_mediator->ConnectObserve(obs); })) return;
        if (added) obs->SetupSubscriptions();
        if (QThread::currentThread() == m_mediator->thread()) {
            m_mediator->FinishSetup(obs);
            ready = true;
        } else {
            ready = onOwner(m_mediator, []() {});
        }
    });
    return invoked && ready;
}

/* 移除路由并使尚未执行的回调失效。调用方须保持 obs 存活直至返回。 */
void AppContext::DisconnectObserve(Observe* obs)
{
    if (obs && m_mediator) onOwner(m_mediator, [&]() { m_mediator->DisconnectObserve(obs); });
}

/* 在归属线程删除对象；独立分配调度对象，避免在处理自身元调用时删除接收者。 */
bool AppContext::RemoveComponent(QObject* component)
{
    return RemoveComponent(component, {});
}

/* 关闭钩子与析构在同一线程连续执行，业务不能在二者之间重新启动。 */
bool AppContext::RemoveComponent(QObject* component, const std::function<void()>& beforeDestroy)
{
    if (thread() != QThread::currentThread() || !component) return false;
    // 只比较已有弱引用，重复移除时不能用调用方的旧地址构造 QPointer。
    auto found = std::find_if(m_components.begin(), m_components.end(),
                              [component](const auto& item) { return item.data() == component; });
    if (found == m_components.end()) return false;
    // 先确认对象所属线程能接收关闭请求。已停止的外部线程由调用方恢复后重试。
    QThread* const owner = component->thread();
    if (!owner || !owner->isRunning()) return false;
    if (auto* obs = dynamic_cast<Observe*>(component)) {
        // 先让此前发布的消息到达组件队列，再等待已接收的工作完成。
        if (!onOwner(m_mediator, []() {}) || !onOwner(component, []() {})) return false;
        DisconnectObserve(obs);
    }
    const auto destroy = [&]() {
        if (beforeDestroy) beforeDestroy();
        delete component;
    };
    if (owner == QThread::currentThread()) {
        // 同线程钩子可能再次尝试移除，进入钩子前先摘下记录。
        m_components.erase(found);
        destroy();
        return true;
    }
    auto* actor = dynamic_cast<ActorObserve*>(component);
    QPointer<QThread> worker = actor ? actor->workerThread() : nullptr;
    QObject dispatcher;
    dispatcher.moveToThread(owner);
    const bool invoked = onOwner(&dispatcher, [&]() {
        destroy();
        dispatcher.moveToThread(thread());
    });
    // 跨线程分派返回后确认析构已清空弱引用，未执行关闭时保留托管记录。
    if (!invoked || !found->isNull()) return false;
    m_components.erase(found);
    if (worker) {
        worker->wait();
        QCoreApplication::sendPostedEvents(worker, QEvent::DeferredDelete);
    }
    return true;
}

/* finished 连接由工作线程释放 Mediator，Context 所属线程回收 QThread。 */
void AppContext::shutdownMediatorThread()
{
    m_mediatorThread->quit();
    m_mediatorThread->wait();
    m_mediator = nullptr;
}
