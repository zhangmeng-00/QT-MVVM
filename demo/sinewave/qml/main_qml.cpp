/*
 * main_qml.cpp —— QML 版 Sine Wave Demo 启动器
 * ============================================================
 * 与 Widgets 版 main.cpp 同构的 AppContext 引导流程：
 *   1. AppContext —— 创建 Mediator 及其后台线程
 *   2. AddComponent<SineModel> —— 正弦波生成（独立线程）
 *   3. 注册 BaseViewModel + SineViewModel 到 QML 类型系统（必须在 engine.load 之前）
 *   4. QQmlApplicationEngine 加载 qrc:/qml/SineView.qml
 *   5. 取出 QML 中实例化的 vm，ConnectObserve 到 AppContext
 *
 * 与 Widgets 版差异：ViewModel 由 QML 引擎实例化（而非 C++ new），
 * 因此步骤 5 通过根对象属性取回 vm 完成 Mediator 接入——业务逻辑不变。
 *
 * 类型注册说明：
 *   - BaseViewModel 必须先注册：SineView.qml 中 `property BaseViewModel vm`
 *     声明了基类类型，QML 引擎需要该类型可见，才能接受 SineViewModel 实例；
 *   - SineViewModel 注册为可实例化类型，作为 vm 属性的实际实例。
 */
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QUrl>

#include "AppContext.h"
#include "Observe.h"
#include "SineModel.h"
#include "SineViewModel.h"
#include "BaseViewModel.h"
#include "SineViewEventIdsQml.h"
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

    // 3. 注册 QML 类型：先注册基类 BaseViewModel（QML 中 property BaseViewModel vm
    //    需要该类型可见），再注册 SineViewModel（可实例化，作为 vm 的实际实例）；
    //    同时注册 SineViewEventIds QML 单例（SineView.qml 用 SineViewEventIds.startButton
    //    等属性取 senderId，与 C++ 常量同源）
    MEDIATOR_REGISTER_QML_VIEWMODEL(BaseViewModel, "MyFramework.Qml", 1, 0, "BaseViewModel");
    MEDIATOR_REGISTER_QML_VIEWMODEL(SineViewModel, "MyFramework.Qml", 1, 0, "SineViewModel");
    SineViewEventIdsQml::registerSingleton();

    // 4. 加载 QML View（根对象即 SineView.qml 的 Item）
    QQmlApplicationEngine engine;
    engine.load(QUrl(QStringLiteral("qrc:/qml/SineView.qml")));

    const QList<QObject*> roots = engine.rootObjects();
    if (roots.isEmpty()) {
        // 加载失败（如 QtCharts QML 模块缺失时）如实暴露，不静默继续
        qCritical("SineView.qml failed to load — check QtCharts QML module (qtchartsqml2) availability");
        return -1;
    }

    // 5. QML 中 vm 由引擎实例化，此处只把它接入 Mediator（ConnectObserve）。
    //    不再推送默认参数（publishDefaults 是子类方法，启动器不应依赖具体 VM 类型）：
    //    SineModel 与 SineViewModel 的默认参数完全一致（100Hz / 1.0 / 0° / 100 点），
    //    Model 侧初始状态即正确值，无需下发；业务场景中 ViewModel 应在
    //    SetupSubscriptions 后自管理初始化，由 Model 侧初始状态驱动。
    QObject* vm = roots.first()->property("vm").value<QObject*>();
    if (auto* obs = dynamic_cast<Observe*>(vm)) {
        ctx.ConnectObserve(obs);
    }

    return app.exec();
}
