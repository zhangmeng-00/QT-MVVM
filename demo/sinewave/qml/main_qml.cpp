/*
 * main_qml.cpp —— QML 版 Sine Wave Demo 启动器
 * ============================================================
 * 与 Widgets 版 main.cpp 同构的 AppContext 引导流程：
 *   1. AppContext —— 创建 Mediator 及其后台线程
 *   2. AddComponent<SineModel> —— 正弦波生成（独立线程）
 *   3. 注册 SineViewModel 到 QML 类型系统（必须在 engine.load 之前）
 *   4. QQmlApplicationEngine 加载 qrc:/qml/SineView.qml
 *   5. 取出 QML 中实例化的 vm，ConnectObserve 到 AppContext 并推送默认参数
 *
 * 与 Widgets 版差异：ViewModel 由 QML 引擎实例化（而非 C++ new），
 * 因此步骤 5 通过根对象属性取回 vm 完成 Mediator 接入——业务逻辑不变。
 */
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QUrl>

#include "AppContext.h"
#include "Observe.h"
#include "SineModel.h"
#include "SineViewModel.h"
#include "QmlViewModelRegistration.h"

int main(int argc, char* argv[])
{
    // QtCharts QML 插件基于 QtWidgets 库构建，用 QApplication 保证链接与运行安全
    QApplication app(argc, argv);
    app.setApplicationName("SinewaveQmlDemo");

    // 1. AppContext — 创建 Mediator 及其后台线程
    AppContext& ctx = AppContext::instance();

    // 2. SineModel — 正弦波生成（独立线程）
    ctx.AddComponent<SineModel>(nullptr, true);

    // 3. 注册 SineViewModel：QML 中 import MyFramework.Qml 1.0 后可实例化
    MEDIATOR_REGISTER_QML_VIEWMODEL(SineViewModel, "MyFramework.Qml", 1, 0, "SineViewModel");

    // 4. 加载 QML View（根对象即 SineView.qml 的 Item）
    QQmlApplicationEngine engine;
    engine.load(QUrl(QStringLiteral("qrc:/qml/SineView.qml")));

    const QList<QObject*> roots = engine.rootObjects();
    if (roots.isEmpty()) {
        // 加载失败（如 QtCharts QML 模块缺失时）如实暴露，不静默继续
        qCritical("SineView.qml failed to load — check QtCharts QML module (qtchartsqml2) availability");
        return -1;
    }

    // 5. QML 中 vm 由引擎实例化，此处把它接入 Mediator 并推送默认参数
    //    （对齐 Widgets 版 SineView 构造函数的 ConnectObserve + publishDefaults）
    QObject* vm = roots.first()->property("vm").value<QObject*>();
    if (auto* obs = dynamic_cast<Observe*>(vm)) {
        ctx.ConnectObserve(obs);
    }
    if (auto* sineVM = qobject_cast<SineViewModel*>(vm)) {
        sineVM->publishDefaults();
    }

    return app.exec();
}
