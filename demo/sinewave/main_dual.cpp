/*
 * main_dual.cpp —— 双视图验证 Harness（同一 VM 服务两种 View）
 * ============================================================
 * 验证目标：MVVM 解耦 —— 同一个 SineViewModel 实例同时驱动
 *   - 窗口 A：Widgets 版 SineView（QWidget + QtCharts）
 *   - 窗口 B：QML 版 SineView.qml（QQuickWidget 内嵌）
 *
 * 数据流（单一数据源，两 View 只消费不生产）：
 *   SineModel --Publish sine/point|sine/status--> 共享 SineViewModel
 *     --emit pointsChanged/statusChanged--> 窗口 A / 窗口 B 各自刷新
 *
 * 共享 VM 注入方式（demo-only 场景，全局单例注入的合法用途）：
 *   - 窗口 A：SineView 构造函数第二参数传入共享 VM（外部注入模式，
 *     View 不自建 VM，也不再 ConnectObserve / publishDefaults）
 *   - 窗口 B：QML 根对象 setProperty("vm", sharedVm) 覆盖默认自建 vm。
 *     SineView.qml 声明了 property SineViewModel vm: SineViewModel {}，
 *     该声明会遮蔽 context property（context 注入无法覆盖属性值），
 *     因此用 setProperty 显式覆盖；Connections{ target: root.vm } 在
 *     vm 变化时自动重连到共享 VM（Qt 5.15 行为）。
 *
 * 自动验证时间线（写入 sinewave_dual_verify.log 供无头环境取证）：
 *   t=0s  启动：两窗口已显示，status=stopped
 *   t=1s  sharedVm.onClicked(SineViewEventIds::StartButton) → 两窗口应同步进入 running 并开始绘制
 *   t=4s  快照1：status=running 且 points>0 → 两窗口显示同一波形
 *   t=7s  sharedVm.onClicked(SineViewEventIds::StopButton)  → 两窗口应同步停止
 *   t=8s  快照2：status=stopped → 同步停止、无串扰
 *   （进程保持存活，供人工目视与外部 kill 冒烟）
 *
 * 注：框架头（含 Logger.h → LogEntry.h）先于 Qt GUI 头包含。
 * LogEntry.h 已内置 Windows ERROR 宏 #undef 守卫（见 core/model/LogEntry.h），
 * 此处顺序不再是硬性约束，仅为可读性保持框架头在前。
 */
#include "AppContext.h"
#include "SineModel.h"
#include "SineViewModel.h"
#include "SineView.h"
#include "SineViewEventIds.h"
#include "SineViewEventIdsQml.h"
#include "Logger.h"
#include "QmlViewModelRegistration.h"

#include <QApplication>
#include <QQuickWidget>
#include <QtQuick/QQuickItem>
#include <QTimer>
#include <QUrl>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QDebug>

namespace {

/*
 * 验证日志写入：无头环境下的同步取证（进程存活 + 状态/点数快照）
 */
void writeVerifyLog(const QString& line)
{
    QFile file(QDir::current().filePath(QStringLiteral("sinewave_dual_verify.log")));
    if (!file.open(QIODevice::Append | QIODevice::Text)) {
        return;
    }
    QTextStream ts(&file);
    ts << QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss.zzz"))
       << QStringLiteral(" [DualHarness] ") << line << QStringLiteral("\n");
}

} // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("SinewaveDualDemo"));

    // ============================================================
    // 1. AppContext —— 创建 Mediator 及其后台线程
    // ============================================================
    AppContext& ctx = AppContext::instance();

    // ============================================================
    // 2. SineModel —— 正弦波生成（独立线程）
    // ============================================================
    ctx.AddComponent<SineModel>(nullptr, true);

    // ============================================================
    // 3. 共享 SineViewModel —— 唯一 VM 实例，双 View 共用
    //    （AddComponent 自动 ConnectObserve，VM 由 AppContext 托管）
    // ============================================================
    auto* sharedVm = ctx.AddComponent<SineViewModel>();

    // ============================================================
    // 4. 注册 SineViewModel QML 类型 与 SineViewEventIds QML 单例
    //    （SineView.qml 默认自建 vm 依赖该注册；随后注入共享 VM 覆盖；
    //     单例注册必须在 QQuickWidget 加载 QML 之前完成）
    // ============================================================
    MEDIATOR_REGISTER_QML_VIEWMODEL(SineViewModel, "MyFramework.Qml", 1, 0, "SineViewModel");
    SineViewEventIdsQml::registerSingleton();

    // ============================================================
    // 5. 窗口 A：Widgets SineView（外部注入共享 VM）
    // ============================================================
    auto* widgetView = new SineView(nullptr, sharedVm);
    widgetView->setWindowTitle(QStringLiteral("Window A — Widgets SineView (shared VM)"));
    widgetView->resize(1000, 700);
    widgetView->show();

    // ============================================================
    // 6. 窗口 B：QML SineView.qml（QQuickWidget 内嵌，注入共享 VM）
    // ============================================================
    auto* quickView = new QQuickWidget();
    quickView->setResizeMode(QQuickWidget::SizeRootObjectToView);
    quickView->setSource(QUrl(QStringLiteral("qrc:/qml/SineView.qml")));
    if (quickView->status() != QQuickWidget::Ready) {
        qCritical() << "[DualHarness] SineView.qml failed to load, status:" << quickView->status()
                    << ", errors:" << quickView->errors();
        writeVerifyLog(QStringLiteral("QML SineView.qml load FAILED"));
        return -1;
    }

    QObject* qmlRoot = quickView->rootObject();
    if (!qmlRoot) {
        qCritical() << "[DualHarness] QML root object is null";
        writeVerifyLog(QStringLiteral("QML root object is null"));
        return -1;
    }

    // 覆盖 SineView.qml 默认自建的 vm，注入共享 VM 实例
    qmlRoot->setProperty("vm", QVariant::fromValue(sharedVm));

    // 验证注入生效：根对象 vm 属性必须指向共享 VM，否则 QML 窗口不跟随
    const bool injected = (qmlRoot->property("vm").value<QObject*>() == sharedVm);
    writeVerifyLog(injected ? QStringLiteral("shared VM injected into QML root (ok)")
                            : QStringLiteral("shared VM injection FAILED"));

    quickView->setWindowTitle(QStringLiteral("Window B — QML SineView.qml (shared VM)"));
    quickView->resize(800, 480);
    quickView->show();

    // ============================================================
    // 7. 日志发布 tag（与 Widgets main.cpp 对齐，LogListView 消费）
    // ============================================================
    Logger::instance()->setPublishTag(QStringLiteral("user/logging"));

    // ============================================================
    // 8. 自动验证时间线：启动 → 快照1 → 停止 → 快照2
    //    （通过共享 VM 的语义方法驱动，两窗口应同步响应）
    // ============================================================
    writeVerifyLog(QStringLiteral("dual harness started, status=%1 points=%2")
                       .arg(sharedVm->status())
                       .arg(sharedVm->points().size()));

    QTimer::singleShot(1000, [sharedVm]() {
        // 经基类虚方法契约驱动（与 Widgets 按钮事件同通道；onClicked 在子类为 protected）
        static_cast<BaseViewModel*>(sharedVm)->onClicked(SineViewEventIds::StartButton);
        writeVerifyLog(QStringLiteral("sharedVm.onClicked(SineViewEventIds::StartButton) invoked"));
    });

    QTimer::singleShot(4000, [sharedVm]() {
        writeVerifyLog(QStringLiteral("sync-check #1 (expect running & points>0): status=%1 points=%2")
                           .arg(sharedVm->status())
                           .arg(sharedVm->points().size()));
    });

    QTimer::singleShot(7000, [sharedVm]() {
        static_cast<BaseViewModel*>(sharedVm)->onClicked(SineViewEventIds::StopButton);   // 双 View 应同步停止
        writeVerifyLog(QStringLiteral("sharedVm.onClicked(SineViewEventIds::StopButton) invoked"));
    });

    QTimer::singleShot(8000, [sharedVm]() {
        writeVerifyLog(QStringLiteral("sync-check #2 (expect stopped): status=%1 points=%2")
                           .arg(sharedVm->status())
                           .arg(sharedVm->points().size()));
    });

    int result = app.exec();

    // 清理（共享 VM 由 AppContext 托管，无需手动释放）
    delete widgetView;
    delete quickView;

    return result;
}
