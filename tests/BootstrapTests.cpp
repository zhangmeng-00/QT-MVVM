#include <QtTest/QtTest>
#include <QPointer>

#include "AppContext.h"
#include "Bootstrap.h"
#include "ActorObserve.h"
#include "AlwaysPolicy.h"
#include "SineModel.h"
#ifdef TEST_LOG_MODEL
#include "Logger.h"
#include "LogModel.h"
#include <QTemporaryDir>
#include <QScopeGuard>
#include <QDir>
#include <QSqlQuery>
#endif

/* 外部观察者由调用方销毁，计数用于区分注销前后的交付。 */
class ExternalObserver : public Observe {
public:
    int received = 0;
    void SetupSubscriptions() override {
        Subscribe("test/external", 0, std::make_shared<AlwaysPolicy>());
    }
    void ObserveData(const QString&, const QVariant&) override { ++received; }
};

/* 收集线程、顺序和次数；所有断言都在同步移除后读取。 */
class LifecycleActor : public ActorObserve {
public:
    LifecycleActor(QStringList& events) : ActorObserve(nullptr, true), events(events) {}
    void shutdown() { record("shutdown"); }
    ~LifecycleActor() override { record("destroy"); }
    void SetupSubscriptions() override {
        record("ready");
        Subscribe("test/first", 0, std::make_shared<AlwaysPolicy>());
    }
    void ObserveData(const QString&, const QVariant&) override { record("first"); }
private:
    /* 每个阶段须运行在对象实际所属线程。 */
    void record(const QString& event) {
        events << (thread() == QThread::currentThread() ? event : QStringLiteral("wrong thread"));
    }
    QStringList& events;
};

/*
 * BootstrapTests
 *
 * 验证应用层全局组件装配入口的幂等性与关闭边界。
 */
class BootstrapTests : public QObject {
    Q_OBJECT

private slots:
    /* 停止外部线程后拒绝移除；线程所有者恢复事件循环后可用同一地址重试。 */
    void stoppedOwnerRetainsComponentForRetry()
    {
        QThread owner;
        AppContext context;
        QPointer<QObject> component = context.AddComponent<QObject>();
        QVERIFY(component);
        component->setParent(nullptr);
        component->moveToThread(&owner);
        owner.start();
        owner.quit();
        QVERIFY(owner.wait(3000));
        int closes = 0;
        const auto close = [&]() { closes += QThread::currentThread() == &owner ? 1 : 10; };
        QVERIFY(!context.RemoveComponent(component, close));
        QVERIFY(component);
        QCOMPARE(closes, 0);
        owner.start();
        const bool removed = context.RemoveComponent(component, close);
        owner.quit();
        QVERIFY(owner.wait(3000));
        QVERIFY(removed);
        QVERIFY(component.isNull());
        QCOMPARE(closes, 1);
    }

#ifdef TEST_LOG_MODEL
    /* 两次安装同进程写同一临时库。通过独立读连接核对事务及释放后的连接集合。 */
    void logReinstallCommitsBothTransactions()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto oldDirectory = QDir::currentPath();
        const auto restoreDirectory = qScopeGuard([&]() { QDir::setCurrent(oldDirectory); });
        QVERIFY(QDir::setCurrent(directory.path()));
        AppContext ctx;
        auto* logger = ctx.AddComponent<Logger>();
        QVERIFY(logger);
        const auto baseline = QSqlDatabase::connectionNames();
        auto* other = ctx.AddComponent<LogModel>("other/log", "other/list", nullptr, true);
        QVERIFY(other);
        const auto connections = QSqlDatabase::connectionNames();
        for (const QString message : {QStringLiteral("first"), QStringLiteral("second")}) {
            auto* log = ctx.AddComponent<LogModel>("user/logging", "user/logList", nullptr, true);
            QVERIFY(log);
            logger->info("reinstall", message);
            QVERIFY(ctx.RemoveComponent(log));
            QCOMPARE(QSqlDatabase::connectionNames(), connections);
        }
        logger->setPublishTag("other/log");
        logger->info("reinstall", "independent");
        QVERIFY(ctx.RemoveComponent(other));
        QCOMPARE(QSqlDatabase::connectionNames(), baseline);
        {
            auto reader = QSqlDatabase::addDatabase("QSQLITE", "verify-reinstall");
            reader.setDatabaseName(directory.filePath("logs.db"));
            QVERIFY(reader.open());
            QSqlQuery query(reader);
            QVERIFY(query.exec("SELECT message FROM log_entries JOIN log_sources ON "
                               "log_sources.id=source_id WHERE logger_name='reinstall' ORDER BY log_entries.id"));
            QStringList messages;
            while (query.next()) messages << query.value(0).toString();
            QCOMPARE(messages, QStringList({"first", "second", "independent"}));
        }
        QSqlDatabase::removeDatabase("verify-reinstall");
    }
#endif
    /* 接入后立刻发布，独立线程必须先登记、仅执行一次，再在同一线程析构。 */
    void firstMessagePrecedesOwnerThreadDestruction()
    {
        AppContext ctx;
        Observe sender;
        QVERIFY(ctx.ConnectObserve(&sender));
        QStringList events;
        auto* actor = ctx.AddComponent<LifecycleActor>(events);
        QVERIFY(actor);
        QVERIFY(ctx.ConnectObserve(actor));
        sender.Publish("test/first", 1);
        QVERIFY(ctx.RemoveComponent(actor, [actor]() { actor->shutdown(); }));
        QVERIFY(!ctx.RemoveComponent(actor));
        QCOMPARE(events, QStringList({"ready", "first", "shutdown", "destroy"}));
    }

    /* 外部对象可以在请求排队期间销毁，也可以注销后复用同一个对象。 */
    void externalObserverRetiresPendingDeliveries()
    {
        AppContext ctx;
        Observe publisher;
        QVERIFY(ctx.ConnectObserve(&publisher));
        for (int i = 0; i < 12; ++i) {
            ExternalObserver external;
            QVERIFY(ctx.ConnectObserve(&external));
            publisher.Publish("test/external", i);
            if (i % 2 == 0) {
                ctx.DisconnectObserve(&external);
                QCoreApplication::sendPostedEvents(&external, QEvent::MetaCall);
                QCOMPARE(external.received, 0);
                QVERIFY(ctx.ConnectObserve(&external));
                publisher.Publish("test/external", i);
                QTRY_COMPARE(external.received, 1);
            }
        }
    }

    /**
     * @brief 每例结束后释放 Bootstrap 组件，避免用例依赖前例安装状态。
     * @note 保留 AppContext 单例及其 Mediator 线程，供后续用例继续使用。
     */
    void cleanup()
    {
        Bootstrap::Shutdown(AppContext::instance());
    }

    /**
     * @brief 首次安装必须返回完整的全局组件快照。
     */
    void installAllReturnsCompleteCoreObjects()
    {
        const Bootstrap::CoreObjects core =
            Bootstrap::InstallAll(AppContext::instance());

        QVERIFY(core.sineModel != nullptr);
    }

    /**
     * @brief 重复安装不得重复创建全局组件。
     */
    void installAllIsIdempotent()
    {
        AppContext& ctx = AppContext::instance();
        const Bootstrap::CoreObjects first = Bootstrap::InstallAll(ctx);
        const Bootstrap::CoreObjects second = Bootstrap::InstallAll(ctx);

        QCOMPARE(second.sineModel, first.sineModel);
    }

    /**
     * @brief 重复关闭必须安全，且不越权管理 AppContext 的 Mediator 线程。
     */
    void shutdownDeletesInstalledComponents()
    {
        AppContext& ctx = AppContext::instance();
        const Bootstrap::CoreObjects core = Bootstrap::InstallAll(ctx);
        const QPointer<SineModel> sineModel = core.sineModel;

        Bootstrap::Shutdown(ctx);
        Bootstrap::Shutdown(ctx);

        QVERIFY(sineModel.isNull());
    }

    /**
     * @brief 关闭后重新安装必须创建新的有效组件，不得返回已销毁指针。
     */
    void installAllCanRunAfterShutdown()
    {
        AppContext& ctx = AppContext::instance();
        Bootstrap::InstallAll(ctx);

        Bootstrap::Shutdown(ctx);
        const Bootstrap::CoreObjects reinstalled = Bootstrap::InstallAll(ctx);

        QVERIFY(reinstalled.sineModel != nullptr);

        Bootstrap::Shutdown(ctx);
    }
};

/* 实际销毁应用，验证遗留 Actor 在事件分派器退出前完成释放。 */
int main(int argc, char** argv)
{
    QPointer<ActorObserve> remaining;
    int result = 0;
    {
        QCoreApplication app(argc, argv);
        BootstrapTests tests;
        result = QTest::qExec(&tests, argc, argv);
        remaining = AppContext::instance().AddComponent<ActorObserve>(nullptr, true);
        if (!remaining) return 1;
    }
    return remaining.isNull() ? result : 1;
}
#include "BootstrapTests.moc"
