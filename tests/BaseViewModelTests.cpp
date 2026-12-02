#include <QtTest/QtTest>
#include <QThread>

#include "BaseViewModel.h"
#include "SineViewModel.h"
#include "SineViewEventIds.h"
#include "app/Tags.h"

/*
 * 本测试验证 View 与 ViewModel 的解耦契约：
 *   - View 只依赖 BaseViewModel 基类的虚方法契约（onClicked 等事件通道），
 *     不依赖具体 ViewModel 类型；
 *   - View 通过 QMetaObject::invokeMethod 以 BaseViewModel* 指针调用事件方法，
 *     由虚分派（virtual dispatch）路由到子类 override 实现业务；
 *   - senderId 全部使用 SineViewEventIds 单源常量（View 与 VM 共用同一份契约，
 *     禁止散落裸字符串）。
 *
 * 关键点：invokeMethod 的调用对象指针类型为 BaseViewModel*，
 * 但实际对象是子类实例，虚方法调用经 vtable 到达子类 override——
 * 这正是 View 解耦的机制保证。
 */

/*
 * 测试子类：override 虚方法事件契约，记录调用次数与参数以验证虚分派生效。
 *
 * 参数说明：
 *   - onClicked / onValueChangedDouble：记录调用次数与参数，
 *     模拟具体 ViewModel 对 View 事件的业务响应
 */
class TestVM : public BaseViewModel {
    Q_OBJECT

public:
    explicit TestVM(QObject* parent = nullptr)
        : BaseViewModel(parent)
    {
    }

    int clickCount = 0;
    QString lastSenderId;
    int valueChangedCount = 0;
    double lastValue = 0.0;
    QString lastValueSenderId;

public:
    int processedValue = 0;
    QThread* processedThread = nullptr;

    void setupHandlers()
    {
        RegisterHandler(QStringLiteral("test/value"),
                        [this](const QVariant& value) {
                            processedValue = value.toInt();
                            processedThread = QThread::currentThread();
                        });
    }

    void onClicked(const QString& senderId) override
    {
        ++clickCount;
        lastSenderId = senderId;
    }

    void onValueChangedDouble(double value, const QString& senderId) override
    {
        ++valueChangedCount;
        lastValue = value;
        lastValueSenderId = senderId;
    }
};

class BaseViewModelTests : public QObject {
    Q_OBJECT

private slots:
    /*
     * 虚分派契约：View 通过 BaseViewModel 基类指针 + 元对象调用 onClicked，
     * 虚分派到子类 override。
     *
     * Given：TestVM 实例，以 BaseViewModel* 指针持有
     * When：invokeMethod(basePtr, "onClicked", Q_ARG(QString, SineViewEventIds::StartButton))
     * Then：返回 true，子类 onClicked 被调用且 senderId == SineViewEventIds::StartButton
     */
    void onClickedVirtualDispatchStartBtn()
    {
        TestVM vm;
        BaseViewModel* basePtr = &vm;
        QVERIFY(QMetaObject::invokeMethod(
            basePtr, "onClicked", Q_ARG(QString, SineViewEventIds::StartButton)));
        QCOMPARE(vm.clickCount, 1);
        QCOMPARE(vm.lastSenderId, SineViewEventIds::StartButton);
    }

    /*
     * 虚分派契约：不同 senderId 透传到子类 override。
     *
     * Given：TestVM 实例，以 BaseViewModel* 指针持有
     * When：invokeMethod(basePtr, "onClicked", Q_ARG(QString, SineViewEventIds::StopButton))
     * Then：返回 true，子类 onClicked 收到 senderId == SineViewEventIds::StopButton
     */
    void onClickedVirtualDispatchStopBtn()
    {
        TestVM vm;
        BaseViewModel* basePtr = &vm;
        QVERIFY(QMetaObject::invokeMethod(
            basePtr, "onClicked", Q_ARG(QString, SineViewEventIds::StopButton)));
        QCOMPARE(vm.clickCount, 1);
        QCOMPARE(vm.lastSenderId, SineViewEventIds::StopButton);
    }

    /*
     * 虚分派契约：多参数事件（double + senderId）经元对象调用，
     * 参数按序透传到子类 override。
     *
     * Given：TestVM 实例，以 BaseViewModel* 指针持有
     * When：invokeMethod(basePtr, "onValueChangedDouble",
     *                    Q_ARG(double, 3.5), Q_ARG(QString, SineViewEventIds::FrequencySlider))
     * Then：返回 true，子类收到 (3.5, SineViewEventIds::FrequencySlider)
     */
    void onValueChangedDoubleVirtualDispatch()
    {
        TestVM vm;
        BaseViewModel* basePtr = &vm;
        QVERIFY(QMetaObject::invokeMethod(
            basePtr, "onValueChangedDouble",
            Q_ARG(double, 3.5), Q_ARG(QString, SineViewEventIds::FrequencySlider)));
        QCOMPARE(vm.valueChangedCount, 1);
        QCOMPARE(vm.lastValue, 3.5);
        QCOMPARE(vm.lastValueSenderId, SineViewEventIds::FrequencySlider);
    }

    /*
     * 回归：onClicked(senderId) 显式传参路径仍工作
     * （虚方法无默认参数依赖，调用方必须显式传 senderId）。
     *
     * Given：TestVM 实例
     * When：invokeMethod(&vm, "onClicked", Q_ARG(QString, SineViewEventIds::PauseButton))
     * Then：返回 true 且 senderId 透传
     */
    void onClickedExplicitArgRegression()
    {
        TestVM vm;
        QVERIFY(QMetaObject::invokeMethod(
            &vm, "onClicked", Q_ARG(QString, SineViewEventIds::PauseButton)));
        QCOMPARE(vm.clickCount, 1);
        QCOMPARE(vm.lastSenderId, SineViewEventIds::PauseButton);
    }

    /*
     * 虚分派契约（真实业务 VM）：EventIds 常量经 BaseViewModel* 虚分派
     * 到达 SineViewModel override，并发布对应业务命令。
     *
     * Given：SineViewModel 实例，以 BaseViewModel* 持有，监听 RequestPublish
     * When：invokeMethod(basePtr, "onClicked", Q_ARG(QString, SineViewEventIds::StartButton))
     * Then：返回 true，SineViewModel::onClicked 发布 sine/cmd/start=true
     */
    void onClickedEventIdReachesSineViewModelOverride()
    {
        SineViewModel vm;
        BaseViewModel* basePtr = &vm;
        QSignalSpy publishSpy(&vm, SIGNAL(RequestPublish(QString,QVariant)));
        QVERIFY(publishSpy.isValid());

        QVERIFY(QMetaObject::invokeMethod(
            basePtr, "onClicked", Q_ARG(QString, SineViewEventIds::StartButton)));

        QCOMPARE(publishSpy.count(), 1);
        QCOMPARE(publishSpy.at(0).at(0).toString(), QStringLiteral("sine/cmd/start"));
        QCOMPARE(publishSpy.at(0).at(1).toBool(), true);
    }

    /* 兼容历史事件、直接属性写入与旧消息，三条路径约束同一份显示容量。 */
    void sineBufferCapacityAcceptsLegacyInputs()
    {
        SineViewModel vm;
        BaseViewModel& events = vm;
        static_cast<Observe&>(vm).SetupSubscriptions();
        QSignalSpy sent(&vm, &Observe::RequestPublish);
        events.onValueChanged(17, SineViewEventIds::SampleCountSlider);
        QCOMPARE(vm.sampleCount(), 17);
        QCOMPARE(sent.takeFirst(), QVariantList({SineTags::SampleCount, 17}));
        QVERIFY(vm.setProperty("sampleCount", 999));
        QCOMPARE(vm.sampleCount(), 500);
        vm.OnDataReceived(QStringLiteral("sine/cmd/sampleCount"), 1);
        QTRY_COMPARE(vm.sampleCount(), 10);
    }

    void queuedDataRunsOnViewModelThread()
    {
        TestVM vm;
        vm.setupHandlers();
        vm.OnDataReceived(QStringLiteral("test/value"), QVariant(42));
        QTRY_COMPARE(vm.processedValue, 42);
        QCOMPARE(vm.processedThread, vm.thread());
    }

    void unregisteredTagIsIgnored()
    {
        TestVM vm;
        vm.setupHandlers();
        vm.OnDataReceived(QStringLiteral("test/unknown"), QVariant(42));
        QTest::qWait(20);
        QCOMPARE(vm.processedValue, 0);
    }
};

/*
 * 用 QTEST_GUILESS_MAIN：本测试目标因编译 SineViewModel.cpp 而链接了
 * Qt5::Gui（QColor），若用 QTEST_MAIN 会构造 QGuiApplication，在无显示
 * 环境下阻塞；GUILESS 强制 QCoreApplication，测试无需窗口系统。
 */
QTEST_GUILESS_MAIN(BaseViewModelTests)

#include "BaseViewModelTests.moc"
