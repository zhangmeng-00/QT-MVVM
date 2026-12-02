#include "QmlMediatorBridge.h"

#include <QDebug>
#include <QThread>

#include <QQmlEngine>

#include "AlwaysPolicy.h"
#include "AppContext.h"

namespace {
/* 默认白名单：系统级服务 tag（Logger / LogList），业务 Topic 一律拒绝 */
const QStringList kDefaultAllowedPrefixes = {
    QStringLiteral("sys/"),
    QStringLiteral("user/logging"),
    QStringLiteral("user/logList"),
};
} // namespace

/*
 * 构造：记录引擎引用并确定白名单；兜底确保与引擎同线程。
 */
QmlMediatorBridge::QmlMediatorBridge(QQmlEngine* engine,
                                     QObject* parent,
                                     const QStringList& allowedPrefixes)
    : ActorObserve(parent, /*useSeparateThread=*/false)
    , m_engine(engine)
    , m_allowedPrefixes(allowedPrefixes.isEmpty() ? kDefaultAllowedPrefixes
                                                  : allowedPrefixes)
{
    // 兜底：ObserveData 依赖"桥对象所属线程 == 引擎线程"的亲和关系
    if (m_engine && thread() != m_engine->thread()) {
        moveToThread(m_engine->thread());
    }
}

/*
 * 析构：先退订全部 tag，再清空回调映射（QJSValue 需在引擎存活期间、
 * 引擎线程销毁；本桥销毁顺序必须早于 QQmlEngine，见头文件说明）。
 */
QmlMediatorBridge::~QmlMediatorBridge()
{
    unsubscribeAll();
    m_callbacks.clear();
}

void QmlMediatorBridge::setAllowedPrefixes(const QStringList& prefixes)
{
    m_allowedPrefixes = prefixes;
}

void QmlMediatorBridge::publish(const QString& tag, const QVariant& value)
{
    if (!isTagAllowed(tag)) {
        // noquote：QDebug 默认给 QString 加引号，这里保持 tag 可读
        qWarning().noquote() << "[QmlMediatorBridge] Reject publish (business topic not allowed):"
                             << tag;
        return;
    }
    Publish(tag, value);
}

QJSValue QmlMediatorBridge::subscribe(const QString& tag,
                                      const QVariant& expectedValue,
                                      const QJSValue& callback)
{
    if (!isTagAllowed(tag)) {
        qWarning().noquote() << "[QmlMediatorBridge] Reject subscribe (business topic not allowed):"
                             << tag;
        return QJSValue(false);
    }
    if (!callback.isCallable()) {
        qWarning().noquote() << "[QmlMediatorBridge] Reject subscribe (callback not callable):"
                             << tag;
        return QJSValue(false);
    }

    // 先存回调再发订阅请求：保证 Mediator 回投消息时回调已就位。
    // m_callbacks 只在引擎线程访问（subscribe 由 QML 调用，天然在引擎线程）。
    m_callbacks[tag][expectedValue.userType()] = callback;

    // AlwaysPolicy：每次发布都通知（简单、可预期）
    Subscribe(tag, expectedValue, std::make_shared<AlwaysPolicy>());
    return QJSValue(true);
}

void QmlMediatorBridge::unsubscribe(const QString& tag)
{
    if (!m_callbacks.remove(tag)) {
        return; // 未订阅该 tag，忽略
    }
    Unsubscribe(tag);
}

/* 同时更新本地回调表和 Core 类型订阅。最后一种类型移除后释放标签项。 */
void QmlMediatorBridge::unsubscribeType(const QString& tag, const QVariant& expectedValue)
{
    auto it = m_callbacks.find(tag);
    if (it == m_callbacks.end() || !it->remove(expectedValue.userType())) return;
    if (it->isEmpty()) m_callbacks.erase(it);
    Unsubscribe(tag, expectedValue);
}

void QmlMediatorBridge::connectToAppContext()
{
    AppContext::instance().ConnectObserve(this);
}

/*
 * ObserveData：ActorObserve 已保证在桥对象所属线程（= 引擎线程）执行。
 * 职责：更新 sticky 属性、发信号、执行 QML 回调（QVariant→JS 转换）。
 */
void QmlMediatorBridge::ObserveData(const QString& tag, const QVariant& value)
{
    Q_ASSERT(m_engine && QThread::currentThread() == m_engine->thread());

    // sticky 便利：记录最近值 + 通知 QML 属性监听
    m_lastValue = value.toString();
    emit lastValueChanged();
    emit messageReceived(tag, value);

    auto it = m_callbacks.find(tag);
    if (it == m_callbacks.end()) {
        return;
    }
    // 先拷贝再调用：JS 回调内部可能对本桥退订/重新订阅，导致 m_callbacks
    // 被修改（迭代器失效），持副本可避免访问已析构的 QJSValue。
    // （Qt5 的 QJSValue::call 为非 const 成员，故不可加 const）
    QJSValue callback = it->value(value.userType());
    if (!callback.isCallable()) {
        return;
    }
    QJSValueList args;
    args.append(m_engine->toScriptValue(tag));   // 第一个参数：tag
    args.append(m_engine->toScriptValue(value)); // 第二个参数：value
    callback.call(args);
}

bool QmlMediatorBridge::isTagAllowed(const QString& tag) const
{
    for (const QString& prefix : m_allowedPrefixes) {
        if (tag.startsWith(prefix)) {
            return true;
        }
    }
    return false;
}

/*
 * 析构辅助：对全部已订阅 tag 发出退订请求，并清空回调映射。
 * 注：Mediator/Topic 侧的 QPointer 机制也会在对象析构后自动清理订阅项，
 * 此处显式退订让时序确定，不依赖异步清理。
 */
void QmlMediatorBridge::unsubscribeAll()
{
    const QList<QString> tags = m_callbacks.keys();
    for (const QString& tag : tags) {
        Unsubscribe(tag);
    }
    m_callbacks.clear();
}
