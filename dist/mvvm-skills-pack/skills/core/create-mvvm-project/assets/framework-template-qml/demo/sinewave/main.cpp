#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include "AppContext.h"
#include "QmlViewModelRegistration.h"
#include "SineModel.h"
#include "SineViewModel.h"

/*
 * main.cpp（QML 变体 demo 启动器）
 * ============================================================
 * 与 Widgets 模板 demo 的差异：
 *   - 应用壳：QGuiApplication + QQmlApplicationEngine（非 QApplication + QWidget）。
 *   - View 层：声明式 SineView.qml（qrc:/main.qml），不再用 C++ SineView(QWidget)。
 *   - ViewModel：通过 MEDIATOR_REGISTER_QML_VIEWMODEL 注册为 QML 类型
 *     （MyFramework.Qml 1.0 的 SineViewModel），由 QML 侧实例化并声明式绑定。
 *
 * 职责顺序：
 *   1. AppContext 创建 Mediator 及其后台线程；
 *   2. SineModel 经 AddComponent 注册（自动 ConnectObserve + SetupSubscriptions）；
 *   3. QML 类型注册（必须在 QQmlApplicationEngine 加载 QML 之前完成）；
 *   4. 加载 qrc:/main.qml（qml.qrc 把 SineView.qml 以 main.qml 别名打包）。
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
    // 3. QML 类型注册 — 把 SineViewModel 暴露给 QML（声明式绑定用）
    //    QML 侧：import MyFramework.Qml 1.0 后即可实例化 SineViewModel。
    // ============================================================
    MEDIATOR_REGISTER_QML_VIEWMODEL(SineViewModel, "MyFramework.Qml", 1, 0, "SineViewModel");

    // ============================================================
    // 4. QML 引擎 — 加载声明式 View（SineView.qml → qrc:/main.qml）
    // ============================================================
    QQmlApplicationEngine engine;
    engine.load(QUrl(QStringLiteral("qrc:/main.qml")));

    return app.exec();
}
