#include <QtTest/QtTest>

#include "BaseViewModel.h"

/*
 * 测试子类：override 语义事件方法，置位标志位以验证 invokeMethod 回调生效。
 *
 * 参数说明：
 *   - start/stop：置位对应标志，模拟 QML 引擎调用后的行为
 */
class TestableViewModel : public BaseViewModel {
    Q_OBJECT

public:
    explicit TestableViewModel(QObject* parent = nullptr)
        : BaseViewModel(parent)
    {
    }

    bool startCalled = false;
    bool stopCalled = false;
    QString lastSenderId;

    void start() override { startCalled = true; }
    void stop() override { stopCalled = true; }
    void onClicked(const QString& senderId) override { lastSenderId = senderId; }
};

class BaseViewModelTests : public QObject {
    Q_OBJECT

private slots:
    /*
     * QML 引擎通过 QMetaObject::invokeMethod 零参数调用 start/stop。
     *
     * Given：TestableViewModel 实例
     * When：invokeMethod(obj, "start") / invokeMethod(obj, "stop")
     * Then：返回 true 且对应标志位置位
     */
    void semanticStartInvokableWithZeroArgs()
    {
        TestableViewModel vm;
        QVERIFY(QMetaObject::invokeMethod(&vm, "start"));
        QVERIFY(vm.startCalled);
        QVERIFY(!vm.stopCalled);
    }

    void semanticStopInvokableWithZeroArgs()
    {
        TestableViewModel vm;
        QVERIFY(QMetaObject::invokeMethod(&vm, "stop"));
        QVERIFY(vm.stopCalled);
        QVERIFY(!vm.startCalled);
    }

    /*
     * 回归：Widgets 统一入口 onClicked(senderId) 仍可通过元对象系统调用。
     *
     * Given：TestableViewModel 实例
     * When：invokeMethod(obj, "onClicked", Q_ARG(QString, "btn"))
     * Then：返回 true 且 senderId 透传
     */
    void onClickedUnifiedEntryStillWorks()
    {
        TestableViewModel vm;
        QVERIFY(QMetaObject::invokeMethod(
            &vm, "onClicked", Q_ARG(QString, QStringLiteral("btn"))));
        QCOMPARE(vm.lastSenderId, QStringLiteral("btn"));
        QVERIFY(!vm.startCalled);
        QVERIFY(!vm.stopCalled);
    }
};

QTEST_MAIN(BaseViewModelTests)

#include "BaseViewModelTests.moc"
