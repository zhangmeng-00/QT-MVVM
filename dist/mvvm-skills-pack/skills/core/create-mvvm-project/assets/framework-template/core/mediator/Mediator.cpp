#include "Mediator.h"
#include <QDebug>
#include <QMetaType>
#include <QMutexLocker>
#include <atomic>
#include <QThread>
#include <QCoreApplication>

/* 每次接入持有独立路由。Topic 仅访问同线程路由，Qt 负责跨线程投递。 */
class ObserverRoute final : public Observe {
    Q_OBJECT
public:
    ObserverRoute(Observe* target, QObject* parent)
        : Observe(parent), observer(target), active(std::make_shared<std::atomic_bool>(true))
    {
        connect(this, &ObserverRoute::deliver, target,
                [target, alive = active](const QString& tag, const QVariant& value) {
                    if (alive->load()) target->OnDataReceived(tag, value);
                }, Qt::QueuedConnection);
    }

    ~ObserverRoute() override { active->store(false); }
    /* 转发到业务对象所属线程。 */
    void PostData(const QString& tag, const QVariant& value) override { emit deliver(tag, value); }
    QPointer<Observe> observer;
signals:
    void deliver(const QString& tag, const QVariant& value);
private:
    std::shared_ptr<std::atomic_bool> active;
};

/*
 * 构造函数
 */
Mediator::Mediator(QObject* parent)
    : QObject(parent)
{
    /*
     * Qt5 queued connection 传递 PolicyPtr（std::shared_ptr）必须注册元类型
     * 放在这里注册，确保 Mediator 初始化后一定可用
     */
    qRegisterMetaType<PolicyPtr>("PolicyPtr");
}

/*
 * ConnectObserve
 */
bool Mediator::ConnectObserve(Observe* obs)
{
    if (!obs) return false;
    if (thread() != QThread::currentThread()) {
        bool added = false;
        QMetaObject::invokeMethod(this, [&]() { added = ConnectObserve(obs); }, Qt::BlockingQueuedConnection);
        return added;
    }
    auto existing = m_routes.value(obs);
    if (existing && existing->observer) return false;
    delete m_routes.take(obs);

    auto* route = new ObserverRoute(obs, this);
    m_routes.insert(obs, route);
    connect(obs, &QObject::destroyed, route, [this, obs, route]() {
        // 旧路由销毁后，Qt 会丢弃以它为上下文的排队事件。
        m_routes.remove(obs);
        route->deleteLater();
    }, Qt::QueuedConnection);
    connect(obs, &Observe::RequestSubscribe, route,
            [this, route](Observe*, const QString& tag, const QVariant& value, PolicyPtr policy) {
                OnSubscribe(route, tag, value, policy);
            }, Qt::QueuedConnection);
    connect(obs, &Observe::RequestPublish, route,
            [this](const QString& tag, const QVariant& value) { OnPublish(tag, value); },
            Qt::QueuedConnection);
    connect(obs, qOverload<Observe*, QString>(&Observe::RequestUnsubscribe), route,
            [this, route](Observe*, const QString& tag) { OnUnsubscribe(route, tag); },
            Qt::QueuedConnection);
    connect(obs, qOverload<Observe*, QString, QVariant>(&Observe::RequestUnsubscribe), route,
            [this, route](Observe*, const QString& tag, const QVariant& value) {
                OnUnsubscribe(route, tag, value);
            }, Qt::QueuedConnection);
    return true;
}

void Mediator::FinishSetup(Observe* obs)
{
    Q_ASSERT(thread() == QThread::currentThread());
    if (auto* route = m_routes.value(obs))
        QCoreApplication::sendPostedEvents(route, QEvent::MetaCall);
}

void Mediator::DisconnectObserve(Observe* obs)
{
    if (thread() != QThread::currentThread()) {
        QMetaObject::invokeMethod(this, [&]() { DisconnectObserve(obs); }, Qt::BlockingQueuedConnection);
        return;
    }
    delete m_routes.take(obs);
}

/*
 * OnSubscribe - unified handler (with value)
 */
void Mediator::OnSubscribe(Observe* observer,
                           const QString& tag,
                           const QVariant& value,
                           PolicyPtr policy)
{
    if (!observer || !policy) {
        qWarning() << "[Mediator] OnSubscribe: null observer or policy";
        return;
    }

    const QString typeName = value.typeName();
    auto topic = getOrCreateTopic(typeName, tag);
    topic->AddSubscriber(observer, policy);

    qDebug() << "[Mediator] Subscribed:" << observer
             << "tag:" << tag
             << "type:" << typeName
             << "policy:" << (policy->ShouldReplayLastValue() ? "Always(sticky)" : "Always");

    /*
     * Sticky replay（方案A：无订阅者缓存 + 新订阅者 replay）
     * 仅当 policy 声明 replayLastValue（如 AlwaysPolicy(true)）时，
     * 从 Mediator 层 state cache 读取历史值并投递给新订阅者；
     * 保持 Topic 层职责不变（Topic::m_lastValue 为死缓存，不参与 replay）。
     */
    if (policy->ShouldReplayLastValue()) {
        QVariant cached;
        bool hasCached = false;
        {
            QMutexLocker locker(&m_mutex);
            auto typeIt = m_stateCache.find(typeName);
            if (typeIt != m_stateCache.end()) {
                auto tagIt = typeIt->find(tag);
                if (tagIt != typeIt->end()) {
                    cached    = tagIt.value();
                    hasCached = true;
                }
            }
        }
        if (hasCached) {
            qDebug() << "[Mediator] Replay cached value to sticky subscriber"
                     << "tag:" << tag << "value:" << cached;
            // 与 Topic::Notify 一致：投递到订阅者所属线程，保证跨线程安全
            observer->PostData(tag, cached);
        }
    }
}

/*
 * OnUnsubscribe - without type info (2-arg)
 */
void Mediator::OnUnsubscribe(Observe* obs, const QString& tag)
{
    if (!obs) return;

    QMutexLocker locker(&m_mutex);
    for (auto& typeMap : m_topics) {
        auto it = typeMap.find(tag);
        if (it != typeMap.end()) {
            it.value()->RemoveSubscriber(obs);
        }
    }
}

/*
 * OnUnsubscribe - with type info (3-arg)
 * Precise unsubscription by typeName + tag matching
 */
void Mediator::OnUnsubscribe(Observe* obs, const QString& tag, const QVariant& value)
{
    if (!obs) return;

    const QString typeName = value.typeName();
    auto topic = findTopic(typeName, tag);
    if (topic) {
        topic->RemoveSubscriber(obs);
    }
}

/*
 * OnPublish
 */
void Mediator::OnPublish(const QString& tag,
                         const QVariant& value)
{
    const QString typeName = value.typeName();

    /*
     * 方案A：无论有无订阅者，始终把最近值写入 state cache，
     * 供晚订阅的 sticky 订阅者 replay。
     * （旧实现只在无订阅者时写 cache，有订阅者时直接 Notify，
     *   导致"有订阅者在场时发布"的最后值对后续晚订阅者不可见）
     */
    {
        QMutexLocker locker(&m_mutex);
        m_stateCache[typeName][tag] = value;
    }

    auto topic = findTopic(typeName, tag);
    if (topic && topic->HasSubscriber()) {
        topic->Notify(value);
    }
}

std::shared_ptr<Topic> Mediator::findTopic(const QString& typeName,
                                            const QString& tag)
{
    QMutexLocker locker(&m_mutex);
    auto typeIt = m_topics.find(typeName);
    if (typeIt == m_topics.end()) {
        return nullptr;
    }
    auto tagIt = typeIt->find(tag);
    if (tagIt == typeIt->end()) {
        return nullptr;
    }
    return tagIt.value();
}

std::shared_ptr<Topic> Mediator::getOrCreateTopic(const QString& typeName,
                                                   const QString& tag)
{
    QMutexLocker locker(&m_mutex);
    auto& entry = m_topics[typeName][tag];
    if (!entry) {
        entry = std::make_shared<Topic>(tag);
    }
    return entry;
}

#include "Mediator.moc"
