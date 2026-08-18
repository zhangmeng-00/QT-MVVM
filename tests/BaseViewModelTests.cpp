#include <QtTest/QtTest>

#include "BaseViewModel.h"

/*
 * 本测试验证 View 与 ViewModel 的解耦契约：
 *   - View 只依赖 BaseViewModel 基类的虚方法契约（onClicked 等事件通道），
 *     不依赖具体 ViewModel 类型；
 *   - View 通过 QMetaObject::invokeMethod 以 BaseViewModel* 指针调用事件方法，
 *     由虚分派（virtual dispatch）路由到子类 override 实现业务。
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
     * When：invokeMethod(basePtr, "onClicked", Q_ARG(QString, "startBtn"))
     * Then：返回 true，子类 onClicked 被调用且 senderId == "startBtn"
     */
    void onClickedVirtualDispatchStartBtn()
    {
        TestVM vm;
        BaseViewModel* basePtr = &vm;
        QVERIFY(QMetaObject::invokeMethod(
            basePtr, "onClicked", Q_ARG(QString, QStringLiteral("startBtn"))));
        QCOMPARE(vm.clickCount, 1);
        QCOMPARE(vm.lastSenderId, QStringLiteral("startBtn"));
    }

    /*
     * 虚分派契约：不同 senderId 透传到子类 override。
     *
     * Given：TestVM 实例，以 BaseViewModel* 指针持有
     * When：invokeMethod(basePtr, "onClicked", Q_ARG(QString, "stopBtn"))
     * Then：返回 true，子类 onClicked 收到 senderId == "stopBtn"
     */
    void onClickedVirtualDispatchStopBtn()
    {
        TestVM vm;
        BaseViewModel* basePtr = &vm;
        QVERIFY(QMetaObject::invokeMethod(
            basePtr, "onClicked", Q_ARG(QString, QStringLiteral("stopBtn"))));
        QCOMPARE(vm.clickCount, 1);
        QCOMPARE(vm.lastSenderId, QStringLiteral("stopBtn"));
    }

    /*
     * 虚分派契约：多参数事件（double + senderId）经元对象调用，
     * 参数按序透传到子类 override。
     *
     * Given：TestVM 实例，以 BaseViewModel* 指针持有
     * When：invokeMethod(basePtr, "onValueChangedDouble",
     *                    Q_ARG(double, 3.5), Q_ARG(QString, "freqSlider"))
     * Then：返回 true，子类收到 (3.5, "freqSlider")
     */
    void onValueChangedDoubleVirtualDispatch()
    {
        TestVM vm;
        BaseViewModel* basePtr = &vm;
        QVERIFY(QMetaObject::invokeMethod(
            basePtr, "onValueChangedDouble",
            Q_ARG(double, 3.5), Q_ARG(QString, QStringLiteral("freqSlider"))));
        QCOMPARE(vm.valueChangedCount, 1);
        QCOMPARE(vm.lastValue, 3.5);
        QCOMPARE(vm.lastValueSenderId, QStringLiteral("freqSlider"));
    }

    /*
     * 回归：onClicked(senderId) 显式传参路径仍工作
     * （虚方法无默认参数依赖，调用方必须显式传 senderId）。
     *
     * Given：TestVM 实例
     * When：invokeMethod(&vm, "onClicked", Q_ARG(QString, "btn"))
     * Then：返回 true 且 senderId 透传
     */
    void onClickedExplicitArgRegression()
    {
        TestVM vm;
        QVERIFY(QMetaObject::invokeMethod(
            &vm, "onClicked", Q_ARG(QString, QStringLiteral("btn"))));
        QCOMPARE(vm.clickCount, 1);
        QCOMPARE(vm.lastSenderId, QStringLiteral("btn"));
    }
};

QTEST_MAIN(BaseViewModelTests)

#include "BaseViewModelTests.moc"