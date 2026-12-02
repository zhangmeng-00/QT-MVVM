#include "AppContext.h"
#include "Bootstrap.h"
#include "SineViewModel.h"
#include "SineView.h"
#include "SineQmlRegistration.h"

#include <QApplication>
#include <QQuickWidget>
#include <QtQuick/QQuickItem>
#include <QUrl>
#include <QDebug>

/*
 * 共享 VM 的寿命涵盖两个窗口；离开此函数时先析构视图，再由主入口移除 VM。
 * 返回事件循环退出码，页面加载或共享实例绑定失败返回 1。
 */
static int showViews(QApplication& app, SineViewModel* sharedVm)
{
    SineView widgets(nullptr, sharedVm);
    QQuickWidget quick;
    quick.setResizeMode(QQuickWidget::SizeRootObjectToView);
    quick.setSource(QUrl(QStringLiteral("qrc:/qml/SineView.qml")));
    auto* page = quick.rootObject();
    if (!page || !page->setProperty("vm", QVariant::fromValue(sharedVm))
        || page->property("vm").value<QObject*>() != widgets.viewModel()) {
        qCritical() << "无法加载双视图或绑定共享 ViewModel" << quick.errors();
        return 1;
    }

    widgets.setWindowTitle(QStringLiteral("正弦波 · Widgets（共享 ViewModel）"));
    quick.setWindowTitle(QStringLiteral("正弦波 · QML（共享 ViewModel）"));
    widgets.resize(1000, 700);
    quick.resize(1000, 700);
    widgets.show();
    quick.show();
    return app.exec();
}

/* 双视图使用同一个已订阅 VM，启动及停止均由用户通过页面触发。 */
int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("SinewaveDualDemo"));
    auto& ctx = AppContext::instance();
    if (!Bootstrap::InstallAll(ctx).sineModel) return 1;
    registerSineQmlTypes();

    auto* sharedVm = ctx.AddComponent<SineViewModel>();
    const int result = sharedVm ? showViews(app, sharedVm) : 1;
    if (sharedVm) ctx.RemoveComponent(sharedVm);
    Bootstrap::Shutdown(ctx);
    return result;
}
