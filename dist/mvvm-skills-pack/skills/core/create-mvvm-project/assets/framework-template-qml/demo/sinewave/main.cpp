#include <QApplication>
#include <QQmlApplicationEngine>
#include <QUrl>

#include "AppContext.h"
#include "Bootstrap.h"
#include "Observe.h"
#include "SineQmlRegistration.h"

int main(int argc, char* argv[])
{
    // QtCharts QML 插件基于 QtWidgets 库构建，用 QApplication 保证链接与运行安全
    QApplication app(argc, argv);
    app.setApplicationName("SinewaveQmlDemo");

    // 1. AppContext — 创建 Mediator 及其后台线程
    AppContext& ctx = AppContext::instance();

    Bootstrap::InstallAll(ctx);

    // 3. 统一注册 BaseViewModel / SineViewModel / EventIds。
    registerSineQmlTypes();

    // 4. 加载承载 SineView 的顶层窗口
    QQmlApplicationEngine engine;
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));

    const QList<QObject*> roots = engine.rootObjects();
    if (roots.isEmpty()) {
        // 加载失败（如 QtCharts QML 模块缺失时）如实暴露，不静默继续
        qCritical("Main.qml failed to load — check QtCharts QML module (qtchartsqml2) availability");
        Bootstrap::Shutdown(ctx);
        return -1;
    }

    // 5. QML 中 vm 由引擎实例化，此处只把它接入 Mediator（ConnectObserve）。
    QObject* vm = roots.first()->property("vm").value<QObject*>();
    QPointer<Observe> observer = dynamic_cast<Observe*>(vm);
    if (!observer || !ctx.ConnectObserve(observer)) {
        qCritical("Cannot connect the QML ViewModel");
        Bootstrap::Shutdown(ctx);
        return -1;
    }

    const int result = app.exec();
    ctx.DisconnectObserve(observer);
    Bootstrap::Shutdown(ctx);
    return result;
}
