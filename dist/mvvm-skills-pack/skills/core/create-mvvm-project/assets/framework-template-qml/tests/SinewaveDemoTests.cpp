#include <QtTest/QtTest>

#include "AppContext.h"
#include "SineModel.h"
#include "app/Tags.h"

/* 验证独立线程 Model 对启动命令的业务响应。 */
class SinewaveDemoTests : public QObject {
    Q_OBJECT

private slots:
    /* 经真实线程收发启动命令，在测试线程检查发布值，最后由 Model 所属线程关闭计时器并析构。 */
    void sineModelPublishesPointsAfterStartCommand()
    {
        AppContext context;
        auto* model = context.AddComponent<SineModel>(nullptr, true);
        QVERIFY(model);
        bool received = false;
        Observe sender;
        QVERIFY(context.ConnectObserve(&sender));
        connect(model, &Observe::RequestPublish, &sender, [&](const QString& tag, const QVariant&) {
            if (tag == SineTags::Point)
                received = true;
        }, Qt::QueuedConnection);

        sender.Publish(SineTags::Start, true);
        QTRY_VERIFY_WITH_TIMEOUT(received, 250);
        QVERIFY(context.RemoveComponent(model, [model]() { model->shutdown(); }));
    }
};

QTEST_MAIN(SinewaveDemoTests)
#include "SinewaveDemoTests.moc"
