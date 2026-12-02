#include <QtTest/QtTest>

#include <QThread>
#include <QQmlEngine>
#include <QJSValue>

#include "QmlMediatorBridge.h"
#include "Mediator.h"
#include "Observe.h"
#include "AlwaysPolicy.h"
#include "AppContext.h"

/*
 * ThreadValueRecorder
 * ============================================================
 * 作为 JS 全局对象注入 QML 引擎的 C++ 记录器。
 *
 * 用途：QML 回调（QJSValue）在引擎线程同步执行时调用 record()，
 * 把"调用发生的线程 + 收到的值"记录到 C++ 侧，供测试断言：
 * - 值正确（callback 收到的参数与 Mediator 发布的一致）
 * - 线程正确（record 在引擎线程执行 ⇒ QJSValue::call 在引擎线程执行）
 */
class ThreadValueRecorder : public QObject {
    Q_OBJECT
public:
    Q_INVOKABLE void record(const QVariant& value)
    {
        thread = QThread::currentThread();
        values.append(value);
    }

    QThread* thread = nullptr;
    QList<QVariant> values;
};

/*
 * TestPublisher
 * ============================================================
 * 独立发布者（Observe）：从 C++ 侧向 Mediator 发布消息，
 * 模拟 Logger/其他系统服务发布系统级 tag 的真实路径。
 */
class TestPublisher : public Observe {
    Q_OBJECT
public:
    explicit TestPublisher(QObject* parent = nullptr)
        : Observe(parent)
    {
    }

    void publishTag(const QString& tag, const QVariant& value)
    {
        Publish(tag, value);
    }
};

/*
 * QmlMediatorBridgeTests
 * ============================================================
 * 覆盖：
 * - 系统 tag 订阅 → 发布 → 回调被调用（值正确）
 * - 业务 tag subscribe/publish 被白名单拒绝（回调不触发）
 * - 跨线程发布 → 回调仍在引擎线程执行
 * - 析构后发布不崩溃（退订清理）
 * - setAllowedPrefixes 可放开/收紧白名单
 * - messageReceived 信号 / lastValue sticky 属性
 * - connectToAppContext 走 AppContext 真实 Mediator 线程
 */
class QmlMediatorBridgeTests : public QObject {
    Q_OBJECT

private slots:
    /* 原生 Observe::Subscribe 调用者无需注册 JS，也应收到桥的通用通知。 */
    void nativeSubscriptionKeepsMessageSignal()
    {
        QQmlEngine engine;
        Mediator mediator;
        QmlMediatorBridge bridge(&engine);
        mediator.ConnectObserve(&bridge);
        QSignalSpy spy(&bridge, &QmlMediatorBridge::messageReceived);
        bridge.Subscribe("sys/native", 0, std::make_shared<AlwaysPolicy>());
        bridge.Publish("sys/native", 1);
        QTRY_COMPARE(spy.size(), 1);
    }

    /* 通过公共桥与 Core 发布，分别验证独立回调、按类型退订、整组退订。 */
    void sameTagRoutesAndUnsubscribesByType()
    {
        QQmlEngine engine;
        Mediator mediator;
        QmlMediatorBridge bridge(&engine);
        TestPublisher publisher;
        mediator.ConnectObserve(&bridge);
        mediator.ConnectObserve(&publisher);
        const QString tag = "sys/typed";
        engine.evaluate("var events = []");
        QVERIFY(bridge.subscribe(tag, 0, engine.evaluate("(function(t,v){events.push('i'+v)})")).toBool());
        QVERIFY(bridge.subscribe(tag, QString(), engine.evaluate("(function(t,v){events.push('s'+v)})")).toBool());
        publisher.Publish(tag, 1);
        publisher.Publish(tag, QStringLiteral("a"));
        QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall);
        QCoreApplication::sendPostedEvents(&bridge, QEvent::MetaCall);
        QCOMPARE(engine.evaluate("events.join(',')").toString(), QStringLiteral("i1,sa"));
        publisher.Publish(tag, 2);
        bridge.unsubscribeType(tag, 0);
        publisher.Publish(tag, 3);
        publisher.Publish(tag, QStringLiteral("b"));
        QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall);
        QCoreApplication::sendPostedEvents(&bridge, QEvent::MetaCall);
        QCOMPARE(engine.evaluate("events.join(',')").toString(), QStringLiteral("i1,sa,sb"));
        bridge.unsubscribe(tag);
        publisher.Publish(tag, QStringLiteral("c"));
        QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall);
        QCoreApplication::sendPostedEvents(&bridge, QEvent::MetaCall);
        QCOMPARE(engine.evaluate("events.join(',')").toString(), QStringLiteral("i1,sa,sb"));
    }

    /*
     * 系统 tag：subscribe 后由独立发布者 Publish，QML callback 应收到正确值。
     */
    void subscribeReceivesPublishedValue()
    {
        QQmlEngine engine;
        ThreadValueRecorder recorder;
        Mediator mediator;
        TestPublisher publisher;
        mediator.ConnectObserve(&publisher);

        engine.globalObject().setProperty(QStringLiteral("rec"),
                                          engine.toScriptValue(&recorder));

        QmlMediatorBridge bridge(&engine);
        mediator.ConnectObserve(&bridge);

        const QString tag = QStringLiteral("sys/status");
        QJSValue cb = engine.evaluate(
            QStringLiteral("(function(tag, value) { rec.record(value); })"));
        QVERIFY(cb.isCallable());

        QVERIFY(bridge.subscribe(tag, QVariant(QStringLiteral("idle")), cb).toBool());
        QCoreApplication::processEvents(); // 处理订阅请求

        publisher.publishTag(tag, QVariant(QStringLiteral("running")));

        QTRY_VERIFY(!recorder.values.isEmpty());
        QCOMPARE(recorder.values.first().toString(), QStringLiteral("running"));
        QCOMPARE(recorder.thread, engine.thread());
    }

    /*
     * 业务 tag：subscribe 返回 false 且打 qWarning；publish 被拒。
     * 同一桥对系统 tag 仍正常工作，证明拒绝与白名单相关而非桥故障。
     */
    void businessTagSubscribeAndPublishAreRejected()
    {
        QQmlEngine engine;
        ThreadValueRecorder recorder;
        Mediator mediator;
        TestPublisher publisher;
        mediator.ConnectObserve(&publisher);

        engine.globalObject().setProperty(QStringLiteral("rec"),
                                          engine.toScriptValue(&recorder));

        QmlMediatorBridge bridge(&engine);
        mediator.ConnectObserve(&bridge);
        QJSValue cb = engine.evaluate(
            QStringLiteral("(function(tag, value) { rec.record(value); })"));

        // 业务 Topic 订阅：拒绝 + 警告（ignoreMessage 未收到会判失败）
        QTest::ignoreMessage(
            QtWarningMsg,
            QStringLiteral("[QmlMediatorBridge] Reject subscribe (business topic not allowed): app/score").toUtf8().constData());
        QJSValue ok = bridge.subscribe(QStringLiteral("app/score"), QVariant(0), cb);
        QVERIFY(!ok.toBool());

        // 业务 Topic 发布：拒绝 + 警告
        QTest::ignoreMessage(
            QtWarningMsg,
            QStringLiteral("[QmlMediatorBridge] Reject publish (business topic not allowed): app/score").toUtf8().constData());
        bridge.publish(QStringLiteral("app/score"), QVariant(42));
        QTest::qWait(50);
        QCOMPARE(recorder.values.size(), 0);

        // 同桥系统 tag 仍可用
        const QString tag = QStringLiteral("sys/status");
        QVERIFY(bridge.subscribe(tag, QVariant(QStringLiteral("idle")), cb).toBool());
        QCoreApplication::processEvents();
        publisher.publishTag(tag, QVariant(QStringLiteral("ok")));
        QTRY_COMPARE(recorder.values.size(), 1);
        QCOMPARE(recorder.values.first().toString(), QStringLiteral("ok"));
    }

    /*
     * 非可调用 callback：subscribe 应拒绝。
     */
    void subscribeRejectsNonCallableCallback()
    {
        QQmlEngine engine;
        QmlMediatorBridge bridge(&engine);
        Mediator mediator;
        mediator.ConnectObserve(&bridge);

        QTest::ignoreMessage(
            QtWarningMsg,
            QStringLiteral("[QmlMediatorBridge] Reject subscribe (callback not callable): sys/status").toUtf8().constData());
        QJSValue notAFunction = engine.evaluate(QStringLiteral("42"));
        QVERIFY(!bridge.subscribe(QStringLiteral("sys/status"),
                                  QVariant(QStringLiteral("idle")),
                                  notAFunction).toBool());
    }

    /*
     * 跨线程：从独立 QThread 调用 bridge.publish，callback 仍必须在引擎线程执行。
     * （QJSValue 只能在其归属 QQmlEngine 所在线程安全调用——ActorObserve 的
     *   线程迁移机制是达成该约束的关键，此测试是它的回归防线。）
     */
    void crossThreadPublishRunsCallbackOnEngineThread()
    {
        QQmlEngine engine;
        ThreadValueRecorder recorder;
        Mediator mediator;

        engine.globalObject().setProperty(QStringLiteral("rec"),
                                          engine.toScriptValue(&recorder));

        QmlMediatorBridge bridge(&engine);
        mediator.ConnectObserve(&bridge);

        const QString tag = QStringLiteral("sys/status");
        QJSValue cb = engine.evaluate(
            QStringLiteral("(function(tag, value) { rec.record(value); })"));
        QVERIFY(bridge.subscribe(tag, QVariant(QStringLiteral("idle")), cb).toBool());
        QCoreApplication::processEvents();

        // 独立线程发布（worker 的 started 信号槽内同步调用 publish）
        QThread worker;
        QObject::connect(&worker, &QThread::started, [&]() {
            bridge.publish(tag, QVariant(QStringLiteral("from-worker")));
            worker.quit();
        });
        worker.start();
        QVERIFY(worker.wait(5000));

        QTRY_VERIFY(!recorder.values.isEmpty());
        QCOMPARE(recorder.values.first().toString(), QStringLiteral("from-worker"));
        QCOMPARE(recorder.thread, engine.thread());
    }

    /*
     * 析构清理：桥销毁后发布同 tag 不崩溃，且回调不再触发。
     */
    void destructorCleansUpSubscriptions()
    {
        QQmlEngine engine;
        ThreadValueRecorder recorder;
        Mediator mediator;
        TestPublisher publisher;
        mediator.ConnectObserve(&publisher);

        engine.globalObject().setProperty(QStringLiteral("rec"),
                                          engine.toScriptValue(&recorder));
        QJSValue cb = engine.evaluate(
            QStringLiteral("(function(tag, value) { rec.record(value); })"));

        const QString tag = QStringLiteral("sys/status");
        auto* bridge = new QmlMediatorBridge(&engine);
        mediator.ConnectObserve(bridge);

        QVERIFY(bridge->subscribe(tag, QVariant(QStringLiteral("idle")), cb).toBool());
        QCoreApplication::processEvents();

        publisher.publishTag(tag, QVariant(QStringLiteral("alive")));
        QTRY_COMPARE(recorder.values.size(), 1);
        recorder.values.clear();

        delete bridge;                    // 触发析构退订清理
        QCoreApplication::processEvents();

        publisher.publishTag(tag, QVariant(QStringLiteral("after-destroy")));
        QTest::qWait(100);
        QCOMPARE(recorder.values.size(), 0); // 不崩溃且不再投递
    }

    /*
     * setAllowedPrefixes 覆盖白名单后，原先被拒的业务 tag 可订阅/发布。
     */
    void setAllowedPrefixesGrantsNewTopics()
    {
        QQmlEngine engine;
        ThreadValueRecorder recorder;
        Mediator mediator;
        TestPublisher publisher;
        mediator.ConnectObserve(&publisher);

        engine.globalObject().setProperty(QStringLiteral("rec"),
                                          engine.toScriptValue(&recorder));
        QJSValue cb = engine.evaluate(
            QStringLiteral("(function(tag, value) { rec.record(value); })"));

        QmlMediatorBridge bridge(&engine);
        mediator.ConnectObserve(&bridge);

        QTest::ignoreMessage(
            QtWarningMsg,
            QStringLiteral("[QmlMediatorBridge] Reject subscribe (business topic not allowed): app/score").toUtf8().constData());
        QVERIFY(!bridge.subscribe(QStringLiteral("app/score"), QVariant(0), cb).toBool());

        bridge.setAllowedPrefixes({QStringLiteral("app/")});
        QVERIFY(bridge.subscribe(QStringLiteral("app/score"), QVariant(0), cb).toBool());
        QCoreApplication::processEvents();

        publisher.publishTag(QStringLiteral("app/score"), QVariant(100));
        QTRY_COMPARE(recorder.values.size(), 1);
        QCOMPARE(recorder.values.first().toInt(), 100);
    }

    /*
     * messageReceived 信号与 lastValue sticky 属性。
     */
    void messageReceivedSignalAndLastValueAreUpdated()
    {
        QQmlEngine engine;
        Mediator mediator;
        TestPublisher publisher;
        mediator.ConnectObserve(&publisher);

        QmlMediatorBridge bridge(&engine);
        mediator.ConnectObserve(&bridge);

        QSignalSpy spy(&bridge, &QmlMediatorBridge::messageReceived);
        QSignalSpy lastValueSpy(&bridge, &QmlMediatorBridge::lastValueChanged);

        const QString tag = QStringLiteral("sys/status");
        QVERIFY(bridge.subscribe(tag,
                                 QVariant(QStringLiteral("idle")),
                                 engine.evaluate(QStringLiteral("(function(){})"))).toBool());
        QCoreApplication::processEvents();

        publisher.publishTag(tag, QVariant(QStringLiteral("running")));

        QTRY_COMPARE(spy.count(), 1);
        QCOMPARE(spy.at(0).at(0).toString(), tag);
        QCOMPARE(spy.at(0).at(1).toString(), QStringLiteral("running"));

        QCOMPARE(lastValueSpy.count(), 1);
        QCOMPARE(bridge.lastValue(), QStringLiteral("running"));
    }

    /*
     * unsubscribe 后不再收到该 tag 的消息。
     */
    void unsubscribeStopsDelivery()
    {
        QQmlEngine engine;
        ThreadValueRecorder recorder;
        Mediator mediator;
        TestPublisher publisher;
        mediator.ConnectObserve(&publisher);

        engine.globalObject().setProperty(QStringLiteral("rec"),
                                          engine.toScriptValue(&recorder));
        QJSValue cb = engine.evaluate(
            QStringLiteral("(function(tag, value) { rec.record(value); })"));

        QmlMediatorBridge bridge(&engine);
        mediator.ConnectObserve(&bridge);

        const QString tag = QStringLiteral("sys/status");
        QVERIFY(bridge.subscribe(tag, QVariant(QStringLiteral("idle")), cb).toBool());
        QCoreApplication::processEvents();

        publisher.publishTag(tag, QVariant(QStringLiteral("one")));
        QTRY_COMPARE(recorder.values.size(), 1);

        bridge.unsubscribe(tag);
        QCoreApplication::processEvents();
        recorder.values.clear();

        publisher.publishTag(tag, QVariant(QStringLiteral("two")));
        QTest::qWait(50);
        QCOMPARE(recorder.values.size(), 0);
    }

    /*
     * connectToAppContext：注册到 AppContext 的真实 Mediator 线程后，
     * 系统 tag 订阅/发布全链路可用，回调仍在引擎线程。
     */
    void connectToAppContextDeliversThroughRealMediator()
    {
        QQmlEngine engine;
        ThreadValueRecorder recorder;

        engine.globalObject().setProperty(QStringLiteral("rec"),
                                          engine.toScriptValue(&recorder));

        QmlMediatorBridge bridge(&engine);
        bridge.connectToAppContext(); // BlockingQueued 注册，返回时已连接
        QCoreApplication::processEvents();

        const QString tag = QStringLiteral("sys/status");
        QJSValue cb = engine.evaluate(
            QStringLiteral("(function(tag, value) { rec.record(value); })"));
        QVERIFY(bridge.subscribe(tag, QVariant(QStringLiteral("idle")), cb).toBool());
        QCoreApplication::processEvents();

        bridge.publish(tag, QVariant(QStringLiteral("via-appcontext")));

        QTRY_COMPARE(recorder.values.size(), 1);
        QCOMPARE(recorder.values.first().toString(), QStringLiteral("via-appcontext"));
        QCOMPARE(recorder.thread, engine.thread());
    }
};

QTEST_MAIN(QmlMediatorBridgeTests)

#include "QmlMediatorBridgeTests.moc"
