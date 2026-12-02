#pragma once

#include "ActorObserve.h"

#include <QJSValue>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QVariant>

class QQmlEngine;

/*
 * QmlMediatorBridge
 * ============================================================
 * 模块职责：
 *   QML 可调用的 Mediator 消息桥——允许 QML 页面直接 Publish/Subscribe
 *   系统级服务 Topic（Logger / LogList 等），无需经过 C++ ViewModel。
 *
 * 设计约束（对抗审查结论）：
 *   1. 必须继承 ActorObserve 而非 Observe：
 *      ActorObserve::handleData 会把消息经 Qt::QueuedConnection 投递回
 *      本对象所属线程，从而保证 ObserveData 在引擎线程执行——
 *      QJSValue 只能在其归属 QQmlEngine 所在线程安全调用。
 *   2. 仅限系统级服务：subscribe/publish 均按"允许前缀"白名单校验，
 *      业务 Topic 一律 qWarning 拒绝，防止 MVVM 分层红线被绕过。
 *   3. 生命周期：析构时退订全部 tag 并清空回调映射，避免悬挂。
 *
 * 线程模型：
 *   - 本桥必须创建在 QQmlEngine 所在线程（通常为主线程）；构造函数
 *     做一次兜底 moveToThread(engine->thread())。
 *   - subscribe / unsubscribe / ObserveData / 析构只在引擎线程访问
 *     m_callbacks；跨线程安全由 ActorObserve 的线程迁移保证。
 *   - publish 是线程安全的（只 emit 队列信号，不触碰回调映射）。
 *
 * 白名单机制：
 *   - 默认前缀：sys/、user/logging、user/logList（系统级服务 tag）。
 *   - 可通过 setAllowedPrefixes 覆盖；tag 以任一前缀开头即视为允许。
 *
 * 生命周期：
 *   - 本桥必须先于其 QQmlEngine 销毁（QJSValue 依赖引擎存活）。
 *   - 使用前需先接入 Mediator：QML 侧在 Component.onCompleted 调
 *     connectToAppContext()；C++ 侧可调 AppContext::instance().ConnectObserve(this)
 *     或直接对测试用的独立 Mediator ConnectObserve。
 */
class QmlMediatorBridge : public ActorObserve {
    Q_OBJECT
    Q_PROPERTY(QString lastValue READ lastValue NOTIFY lastValueChanged)

public:
    /*
     * 构造
     * --------------------------------------------------------
     * 参数说明：
     *   - engine：归属 QQmlEngine（ObserveData 内用其 toScriptValue 做
     *     QVariant→JS 转换；本桥必须在引擎线程创建/销毁）
     *   - parent：QObject 父对象
     *   - allowedPrefixes：白名单前缀；为空则用默认系统级前缀
     */
    explicit QmlMediatorBridge(QQmlEngine* engine,
                               QObject* parent = nullptr,
                               const QStringList& allowedPrefixes = {});

    ~QmlMediatorBridge() override;

    /* 覆盖白名单前缀（可在 main.cpp 或 QML 初始化时收紧/放开） */
    Q_INVOKABLE void setAllowedPrefixes(const QStringList& prefixes);

    /*
     * publish
     * --------------------------------------------------------
     * 向 Mediator 发布消息。白名单校验，业务 Topic 打 qWarning 并拒绝。
     * 线程安全：可安全地从任意线程调用（只 emit 队列信号）。
     */
    Q_INVOKABLE void publish(const QString& tag, const QVariant& value);

    /*
     * subscribe
     * --------------------------------------------------------
     * 订阅指定 tag。白名单校验，非白名单 tag 打 qWarning 并拒绝。
     *
     * 参数说明：
     *   - tag：系统级 Topic，如 "sys/status"
     *   - expectedValue：订阅类型样板值（Mediator 以 typeName + tag 双层索引）
     *   - callback：QML 函数，收到消息时以 (tag, value) 两个参数被调用
     *
     * 返回值：true 订阅成功；false 被拒绝（tag 不在白名单 / callback 不可调用）
     */
    Q_INVOKABLE QJSValue subscribe(const QString& tag,
                                   const QVariant& expectedValue,
                                   const QJSValue& callback);

    /* 退订指定 tag：移除回调并取消 Mediator 订阅 */
    Q_INVOKABLE void unsubscribe(const QString& tag);
    /* 精确退订样板值对应的 QVariant 类型，保留同标签的其他回调。 */
    Q_INVOKABLE void unsubscribeType(const QString& tag, const QVariant& expectedValue);

    /*
     * connectToAppContext
     * --------------------------------------------------------
     * 把本桥注册到 AppContext 的真实 Mediator（QML 侧可在
     * Component.onCompleted 调用；ConnectObserve 内部为 BlockingQueued，
     * 返回时已连接）。注：Qt 5.15 下 QmlMediatorBridge 需运行时
     * 显式注册，可参考 QmlViewModelRegistration.h 的 qmlRegisterType 方式。
     */
    Q_INVOKABLE void connectToAppContext();

    QString lastValue() const { return m_lastValue; }

signals:
    /* 收到任一已订阅 tag 的消息时发出（QML 可用 Connections 监听） */
    void messageReceived(const QString& tag, const QVariant& value);
    void lastValueChanged();

protected:
    /* ActorObserve 保证在引擎线程执行；转发给 QML callback + 信号 */
    void ObserveData(const QString& tag, const QVariant& value) override;

private:
    bool isTagAllowed(const QString& tag) const;
    void unsubscribeAll();

private:
    QQmlEngine* m_engine = nullptr;      // 归属引擎（QVariant→JS 转换）
    QStringList m_allowedPrefixes;       // 白名单前缀（前缀匹配）
    QMap<QString, QMap<int, QJSValue>> m_callbacks; // 标签和元类型共同确定回调
    QString m_lastValue;                 // 最近一次收到的值（sticky 便利）
};
