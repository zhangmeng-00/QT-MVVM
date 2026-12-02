---
name: write-app-bootstrapper
description: "Use when writing or adjusting Qt MVVM application startup, component registration order, custom metatypes, top-level View creation, or shutdown lifecycle."
---

# Write App Bootstrapper

示例使用生成工程 `demo/sinewave/` 中同名应用头文件。成员定义放入对应类的 .cpp；应用自己的 `app/Tags.h` 与事件 ID 头均在该示例目录内。

## 职责

编写应用层 `Bootstrap.h/.cpp` 与 `main.cpp`。`Bootstrap` 集中装配全局共享 Model、设备驱动和后台服务；`main.cpp` 只做应用壳。

## 规则

- `main.cpp` 只做应用壳：`QApplication`、`AppContext::instance()`、`Bootstrap::InstallAll(ctx)`、顶层 View、`app.exec()`、`Bootstrap::Shutdown(ctx)`。
- 全局共享 Model 通过 `Bootstrap::InstallAll(ctx)` 内的 `AppContext::AddComponent<T>(显式参数)` 托管（自动 ConnectObserve + 触发 `SetupSubscriptions()`，生命周期由 AppContext 统一托管）。
- `Bootstrap` 属于**应用目标**（demo/可执行程序），不属于共享的 `MediatorRuntime`。当它依赖应用专属的 Model/扩展时，不得放进 `app/MediatorRuntime`。
- `InstallAll` 只在主线程、事件循环启动前调用；幂等（重复调用返回同一份 `CoreObjects`，不重复创建/订阅）。
- `InstallAll` 使用 `AddComponent`，不做手动 `new + SetParentIfQObject + ConnectObserve` 三段式组装。
- 检查 AddComponent 的返回值；失败时停止启动。多组件装配要逆序释放已经安装的组件。
- 使用 RemoveComponent(component, beforeDestroy) 在停止投递后于组件所属线程清理资源；成功后才清空指针。所属线程已停止时返回 false，Context 仍持有组件；在线程恢复并能处理事件后、Context 析构前重试。
- `Shutdown` 必须清空 `CoreObjects` 指针和 `installedContext`，使正常关闭后可再次 `InstallAll(ctx)`。
- `Shutdown` 不关闭 `AppContext` 或 Mediator 线程；Mediator 线程关闭由 `AppContext` 析构函数的私有流程负责。
- `Bootstrap` 不创建 View/ViewModel。
- 独立 Widgets 窗口或 QML 页面持有各自的 VM。双视图组合入口可用 AddComponent 托管一个共享 VM，借给两种 View；该入口负责移除。
- 全局自定义类型注册必须早于第一次 `Subscribe()` / `Publish()`。
- 日志不是标准装配项。仅在启用 `MediatorLoggingCore` 时，才通过 `AppContext::AddComponent<Logger>()` 显式安装并向依赖者注入。
- 从 ctx.AddComponent<Logger>() 取得实例，按契约设置 setPublishTag，注入后使用 logger->info(module, message) 等实例方法。Logger 的接入与生命周期由 ctx 负责。

## 推荐输出

- `Bootstrap.h`：声明 `CoreObjects` 结构、`InstallAll(AppContext&)`、`Shutdown(AppContext&)`。
- `Bootstrap.cpp`：实现 `InstallAll` / `Shutdown`。
- `main.cpp`：只做应用壳，调用 `InstallAll` / `Shutdown`。
- `RegisterCustomMetaTypes()` 或等价入口。
- 启动顺序说明。

`Bootstrap.h`：

```cpp
#pragma once

class AppContext;
class SineModel;

/*
 * Bootstrap
 *
 * 职责：在应用主线程、事件循环启动前装配 Sinewave Demo 的全局 Model。
 * 约束：仅管理组件级生命周期，不创建 View/ViewModel，也不关闭 AppContext 或 Mediator。
 */
namespace Bootstrap {

struct CoreObjects {
    SineModel* sineModel = nullptr;
};

/*
 * 安装全局 Model
 *
 * 参数说明：
 *   - context：托管组件的应用上下文
 *
 * 返回值：已安装组件的稳定指针快照；重复调用返回同一组对象。
 * 约束：必须在主线程且 QApplication 事件循环启动前调用；构造失败视为致命错误，不支持重试。
 */
CoreObjects InstallAll(AppContext& context);

/*
 * 关闭全局 Model
 *
 * 参数说明：
 *   - context：与 InstallAll 对应的应用上下文
 *
 * 副作用：按安装逆序关闭具有生命周期接口的组件；重复调用不会重复关闭。
 */
void Shutdown(AppContext& context);

}
```

`Bootstrap.cpp`（要点）：

```cpp
#include "Bootstrap.h"

#include "AppContext.h"
#include "SineModel.h"

namespace {

Bootstrap::CoreObjects coreObjects;
AppContext* installedContext = nullptr;
bool shutdownCompleted = false;

}

Bootstrap::CoreObjects Bootstrap::InstallAll(AppContext& context)
{
    if (installedContext != nullptr) {
        Q_ASSERT_X(installedContext == &context,
                   "Bootstrap::InstallAll",
                   "Bootstrap is already installed for another AppContext");
        return coreObjects;
    }

    SineModel* const sineModel = context.AddComponent<SineModel>(nullptr, true);

    if (!sineModel) return {};
    coreObjects.sineModel = sineModel;
    installedContext = &context;
    shutdownCompleted = false;
    return coreObjects;
}

void Bootstrap::Shutdown(AppContext& context)
{
    if (shutdownCompleted || installedContext != &context) {
        return;
    }

    if (coreObjects.sineModel != nullptr) {
        SineModel* const sineModel = coreObjects.sineModel;
        if (!context.RemoveComponent(sineModel, [sineModel]() { sineModel->shutdown(); }))
            return;
        coreObjects.sineModel = nullptr;
    }

    shutdownCompleted = true;
    installedContext = nullptr;
}
```

`main.cpp`：

```cpp
#include <QApplication>
#include "AppContext.h"
#include "Bootstrap.h"
#include "SineView.h"

/* 在应用上下文所属线程装配模型。窗口销毁后再关闭后台组件。 */
int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    auto& ctx = AppContext::instance();
    if (!Bootstrap::InstallAll(ctx).sineModel) return 1;
    int result;
    {
        SineView view;
        view.show();
        result = app.exec();
    }
    Bootstrap::Shutdown(ctx);
    return result;
}
```

## QML 应用启动

生成工程的 `demo/sinewave/main.cpp` 是完整入口。QML 模板默认启用 MediatorQml。Qt Charts 的独立窗口用 QApplication 并链接 Qt Widgets；QQmlApplicationEngine 加载 qrc 中的 Main.qml（ApplicationWindow 内嵌 SineView）。

在 load 前调用 registerSineQmlTypes() 注册可实例化的 VM 与 EventIds。加载后从根对象的 vm 属性取出引擎拥有的观察者，在其所属线程检查 ConnectObserve 的返回值。加载或接入失败时先 Shutdown，再返回错误。正常退出先 DisconnectObserve，再 Shutdown。

```cpp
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
```

## 不负责

- 不创建 ViewModel。
- 不创建子 View。
- 不编写 Model 业务逻辑。
- 不选择 Policy。

## 自查清单

- [ ] `main.cpp` 是否只做应用壳（`QApplication`、`AppContext::instance()`、`Bootstrap::InstallAll(ctx)`、顶层 View、`app.exec()`、`Bootstrap::Shutdown(ctx)`）。
- [ ] 全局 Model 是否通过 `Bootstrap::InstallAll` 内的 `AppContext::AddComponent<T>()` 托管。
- [ ] `Bootstrap` 是否属于应用目标，未放进共享 `MediatorRuntime`（当它依赖应用专属 Model/扩展时）。
- [ ] `InstallAll` 是否幂等、只在主线程事件循环启动前调用、使用 `AddComponent` 而非手动三段式组装。
- [ ] `Shutdown` 是否幂等、按反向依赖顺序在组件所属线程关闭资源、调用 `RemoveComponent`、清空指针/上下文以支持再次安装，且未关闭 `AppContext`/Mediator。
- [ ] `Bootstrap` 是否未创建 View/ViewModel。
- [ ] 独立 VM 与双视图共享 VM 的所有者及清理顺序是否明确。
- [ ] 自定义类型是否早于 Subscribe/Publish 注册。
- [ ] 顶层 View 是否由 main 创建。
- [ ] （QML 路径）QML 类型注册是否在 `Bootstrap::InstallAll(ctx)` 之后、`engine.load()` 之前。
- [ ] （QML 路径）`setContextProperty` 是否仅用于全局单例服务（`AppContext`），未用于每 View 的 ViewModel。

