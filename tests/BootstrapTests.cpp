#include <QtTest/QtTest>
#include <QPointer>

#include "AppContext.h"
#include "Bootstrap.h"
#include "SineModel.h"

/*
 * BootstrapTests
 *
 * 验证应用层全局组件装配入口的幂等性与关闭边界。
 */
class BootstrapTests : public QObject {
    Q_OBJECT

private slots:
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

QTEST_GUILESS_MAIN(BootstrapTests)
#include "BootstrapTests.moc"
