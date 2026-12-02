#include <QtTest/QtTest>

#include "AppContext.h"
#include "SineModel.h"
#include "app/Tags.h"

/* 验证独立线程 Model 对启动命令的业务响应。 */
class SinewaveDemoTests : public QObject {
    Q_OBJECT

private:
    /* 经真实线程收发启动命令，在测试线程检查发布值，最后由 Model 所属线程关闭计时器并析构。 */
    void verifyStartPublication(const QString& expectedTag, const QVariant& expectedValue = {})
    {
        AppContext context;
        auto* model = context.AddComponent<SineModel>(nullptr, true);
        QVERIFY(model);
        bool received = false;
        Observe sender;
        QVERIFY(context.ConnectObserve(&sender));
        connect(model, &Observe::RequestPublish, &sender, [&](const QString& tag, const QVariant& value) {
            if (tag == expectedTag && (!expectedValue.isValid() || value == expectedValue))
                received = true;
        }, Qt::QueuedConnection);

        sender.Publish(SineTags::Start, true);
        QTRY_VERIFY_WITH_TIMEOUT(received, 250);
        QVERIFY(context.RemoveComponent(model, [model]() { model->shutdown(); }));
    }

private slots:
    /* 启动后应从 Model 收到采样点。 */
    void sineModelPublishesPointsAfterStartCommand()
    {
        verifyStartPublication(SineTags::Point);
    }

    /* 启动后应收到 running 状态。 */
    void sineModelPublishesRunningStatusAfterStartCommand()
    {
        verifyStartPublication(SineTags::Status, QStringLiteral("running"));
    }
};

QTEST_MAIN(SinewaveDemoTests)
#include "SinewaveDemoTests.moc"
