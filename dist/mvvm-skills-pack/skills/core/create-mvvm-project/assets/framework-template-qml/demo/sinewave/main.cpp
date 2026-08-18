#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include "AppContext.h"
#include "Observe.h"
#include "QmlViewModelRegistration.h"
#include "SineModel.h"
#include "SineViewModel.h"
#include "BaseViewModel.h"
#include "SineViewEventIdsQml.h"

/*
 * main.cpp（QML 变体 demo 启动器）
 * ============================================================
 * 与 Widgets 模板 demo 的差异：
 *   - 应用壳：QGuiApplication + QQmlApplicationEngine（非 QApplication + QWidget）。
 *   - View 层：声明式 SineView.qml（qrc:/main.qml），不再用 C++ SineView(QWidget)。
 *   - ViewModel：通过 MEDIATOR_REGISTER_QML_VIEWMODEL 注册为 QML 类型
 *     （MyFramework.Qml 1.0 的 SineViewModel），由 QML 侧实例化并声明式绑定。
 *   - 事件通道：SineView.qml 通过 `property BaseViewModel vm: SineViewModel {}`
 *     调用基类虚方法，senderId 取 SineViewEventIds 单例（与 C++ 常量同源）。
 *
 * 职责顺序：
 *   1. AppContext 创建 Mediator 及其后台线程；
 *   2. SineModel 经 AddComponent 注册（自动 ConnectObserve + SetupSubscriptions）；
 *   3. QML 类型注册（BaseViewModel + SineViewModel + SineViewEventIds 单例，
 *      必须在 QQmlApplicationEngine 加载 QML 之前完成）；
 *   4. 加载 qrc:/main.qml（qml.qrc 把 SineView.qml 以 main.qml 别名打包）；
 *   5. 取出 QML 中实例化的 vm，ConnectObserve 到 AppContext。
 */
int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName("SinewaveDemo");

    // ============================================================
    // 1. AppContext — 创建 Mediator 及其后台线程
    // ============================================================
    AppContext& ctx = AppContext::instance();

    // ============================================================
    // 2. SineModel — 正弦波生成（独立线程）
    // ============================================================
    ctx.AddComponent<SineModel>(nullptr, true);

    // ============================================================
    // 3. QML 类型注册 — BaseViewModel 先注册（SineView.qml 的
    //    `property BaseViewModel vm` 需要该类型可见），再注册 SineViewModel
    //    （可实例化，作为 vm 的实际实例）；SineViewEventIds 注册为单例
    //    （QML 事件 senderId 与 C++ 常量同源）。
    // ============================================================
    MEDIATOR_REGISTER_QML_VIEWMODEL(BaseViewModel, "MyFramework.Qml", 1, 0, "BaseViewModel");
    MEDIATOR_REGISTER_QML_VIEWMODEL(SineViewModel, "MyFramework.Qml", 1, 0, "SineViewModel");
    SineViewEventIdsQml::registerSingleton();

    // ============================================================
    // 4. QML 引擎 — 加载声明式 View（SineView.qml → qrc:/main.qml）
    // ============================================================
    QQmlApplicationEngine engine;
    engine.load(QUrl(QStringLiteral("qrc:/main.qml")));

    const QList<QObject*> roots = engine.rootObjects();
    if (roots.isEmpty()) {
        qCritical("SineView.qml failed to load");
        return -1;
    }

    // ============================================================
    // 5. QML 中 vm 由引擎实例化，此处只把它接入 Mediator（ConnectObserve）
    // ============================================================
    QObject* vm = roots.first()->property("vm").value<QObject*>();
    if (auto* obs = dynamic_cast<Observe*>(vm)) {
        ctx.ConnectObserve(obs);
    }

    return app.exec();
}
