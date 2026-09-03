---
name: write-app-bootstrapper
description: "Use when writing or adjusting Qt MVVM application startup, component registration order, custom metatypes, top-level View creation, or shutdown lifecycle."
---

# Write App Bootstrapper

## 职责

编写应用层 `Bootstrap.h/.cpp` 与 `main.cpp`。`Bootstrap` 集中装配全局共享 Model、设备驱动和后台服务；`main.cpp` 只做应用壳。

## 规则

- `main.cpp` 只做应用壳：`QApplication`、`AppContext::instance()`、`Bootstrap::InstallAll(ctx)`、顶层 View、`app.exec()`、`Bootstrap::Shutdown(ctx)`。
- 全局共享 Model 通过 `Bootstrap::InstallAll(ctx)` 内的 `AppContext::AddComponent<T>(显式参数)` 托管（自动 ConnectObserve + 触发 `SetupSubscriptions()`，生命周期由 AppContext 统一托管）。
- `Bootstrap` 属于**应用目标**（demo/可执行程序），不属于共享的 `MediatorRuntime`。当它依赖应用专属的 Model/扩展时，不得放进 `app/MediatorRuntime`。
- `InstallAll` 只在主线程、事件循环启动前调用；幂等（重复调用返回同一份 `CoreObjects`，不重复创建/订阅）。
- `InstallAll` 使用 `AddComponent`，不做手动 `new + SetParentIfQObject + ConnectObserve` 三段式组装。
- `InstallAll` 部分构造失败是**致命、不可重试**的：没有事务回滚，异常向上传播，`installedContext` 保持空，调用方必须终止启动。
- `Shutdown` 幂等（可重复调用），按组件安装的**反向顺序**调用组件已有的 `shutdown()` / `stop()` / `flush()` / `close()`；对独立线程组件，在组件所属线程内调用（如 `QMetaObject::invokeMethod(..., Qt::BlockingQueuedConnection)`），然后调用 `AppContext::RemoveComponent()` 销毁组件。
- `Shutdown` 必须清空 `CoreObjects` 指针和 `installedContext`，使正常关闭后可再次 `InstallAll(ctx)`。
- `Shutdown` 不关闭 `AppContext` 或 Mediator 线程；Mediator 线程关闭由 `AppContext` 析构函数的私有流程负责。
- `Bootstrap` 不创建 View/ViewModel。
- ViewModel 不由启动器创建，必须由对应 View 创建。
- 全局自定义类型注册必须早于第一次 `Subscribe()` / `Publish()`。
- 日志不是标准装配项。仅在启用 `MediatorLoggingCore` 时，才通过 `AppContext::AddComponent<Logger>()` 显式安装并向依赖者注入。
- 禁止使用 `Logger::instance()` 和 `LOG_*` 宏。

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
class LogModel;
class SineModel;

namespace Bootstrap {

struct CoreObjects {
    LogModel* logModel = nullptr;
    SineModel* sineModel = nullptr;
    // 按项目实际全局组件增加，不放 ViewModel / View。
};

CoreObjects InstallAll(AppContext& context);
void Shutdown(AppContext& context);

} // namespace Bootstrap
```

`Bootstrap.cpp`（要点）：

```cpp
namespace {
Bootstrap::CoreObjects coreObjects;
AppContext* installedContext = nullptr;
bool shutdownCompleted = false;
}

Bootstrap::CoreObjects Bootstrap::InstallAll(AppContext& context)
{
    if (installedContext != nullptr) {
        return coreObjects; // 幂等：重复调用返回同一份
    }

    // 按依赖顺序创建；全部成功后才发布 CoreObjects 快照。
    LogModel* const logModel = context.AddComponent<LogModel>(
        QStringLiteral("user/logging"),
        QStringLiteral("user/logList"),
        nullptr,
        true);
    SineModel* const sineModel = context.AddComponent<SineModel>(nullptr, true);

    coreObjects.logModel = logModel;
    coreObjects.sineModel = sineModel;
    installedContext = &context;
    shutdownCompleted = false;
    return coreObjects;
}

void Bootstrap::Shutdown(AppContext& context)
{
    if (shutdownCompleted || installedContext != &context) {
        return; // 幂等
    }

    // 按安装反向顺序关闭；独立线程组件在组件所属线程内调用
    if (coreObjects.sineModel) {
        SineModel* const sineModel = coreObjects.sineModel;
        if (QThread::currentThread() == sineModel->thread()) {
            sineModel->shutdown();
        } else {
            QMetaObject::invokeMethod(
                sineModel,
                [sineModel]() { sineModel->shutdown(); },
                Qt::BlockingQueuedConnection);
        }
        context.RemoveComponent(sineModel);
        coreObjects.sineModel = nullptr;
    }
    if (coreObjects.logModel) {
        LogModel* const logModel = coreObjects.logModel;
        if (QThread::currentThread() == logModel->thread()) {
            logModel->shutdown();
        } else {
            QMetaObject::invokeMethod(
                logModel,
                [logModel]() { logModel->shutdown(); },
                Qt::BlockingQueuedConnection);
        }
        context.RemoveComponent(logModel);
        coreObjects.logModel = nullptr;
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

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    AppContext& ctx = AppContext::instance();

    // 装配全局 Model / 服务（主线程、事件循环启动前）
    Bootstrap::InstallAll(ctx);

    // 顶层 View（内部创建自己的 ViewModel）
    auto* view = new MainView();
    view->show();

    int result = app.exec();

    // 反向关闭并移除全局组件；不关闭 AppContext/Mediator
    Bootstrap::Shutdown(ctx);
    delete view;
    return result;
}
```

## QML 应用启动（可选，MEDIATOR_ENABLE_QML=ON）

当项目启用 QML 门控（顶层 `CMakeLists.txt` 中 `option(MEDIATOR_ENABLE_QML ... OFF)`，需显式置 ON）时，应用壳从 Widgets 切换为 QML 引擎驱动。

- 应用壳使用 `QGuiApplication`（QML 路径不依赖 Qt Widgets）；仅当 Widgets+QML 混合（例如主窗口仍是 QWidget、局部嵌入 `QQuickWidget`）时才继续使用 `QApplication`。
- 全局组件装配仍走 `Bootstrap::InstallAll(ctx)`，与 Widgets 路径完全一致，不因 QML 路径而改变。
- QML 启动阶段也必须显式设置 Logger 发布 tag；`engine.rootObjects().isEmpty()` 等启动失败分支必须先调用 `Bootstrap::Shutdown(ctx)` 再返回。
- QML 类型注册（`MEDIATOR_REGISTER_QML_VIEWMODEL` 等）**必须在 `Bootstrap::InstallAll(ctx)` 之后、`engine.load()` 之前**执行，QML 侧才能用 `import Uri Major.Minor` + `QmlName` 实例化对应类型。
- context 注入原则：`engine.rootContext()->setContextProperty()` **仅用于全局单例服务**（如 `AppContext`），不用于每 View 的 ViewModel——后者走 `qmlRegisterType` + QML 侧 `property` 声明按需实例化，避免污染全局命名空间。
- 顶层 ViewModel 由 QML 文件创建并持有（对应"ViewModel 不由启动器创建"的规则），`main.cpp` 只负责类型注册与引擎加载。

  ```cpp
  #include <QGuiApplication>
  #include <QQmlApplicationEngine>
  #include <QUrl>
  #include "AppContext.h"
  #include "Bootstrap.h"
  #include "QmlViewModelRegistration.h"
  #include "TemperatureViewModel.h"

  int main(int argc, char* argv[])
  {
      QGuiApplication app(argc, argv);

      AppContext& ctx = AppContext::instance();

      // 装配全局 Model / 服务（与 Widgets 路径一致）
      Bootstrap::InstallAll(ctx);

      // 注册 QML ViewModel：必须在 InstallAll 之后、engine.load() 之前
      MEDIATOR_REGISTER_QML_VIEWMODEL(TemperatureViewModel,
                                      "MyFramework.Qml", 1, 0,
                                      "TemperatureViewModel");

      QQmlApplicationEngine engine;

      // setContextProperty 仅用于显式注册的全局服务，不用于每 View 的 ViewModel
      engine.rootContext()->setContextProperty("appContext", &ctx);

      engine.load(QUrl(QStringLiteral("qrc:/main.qml")));
      if (engine.rootObjects().isEmpty()) {
          Bootstrap::Shutdown(ctx);
          return -1; // QML 加载失败
      }

      int result = app.exec();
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
- [ ] `InstallAll` 部分构造失败是否按致命/不可重试处理（异常向上传播，不承诺重试）。
- [ ] `Shutdown` 是否幂等、按反向依赖顺序在组件所属线程关闭资源、调用 `RemoveComponent`、清空指针/上下文以支持再次安装，且未关闭 `AppContext`/Mediator。
- [ ] `Bootstrap` 是否未创建 View/ViewModel。
- [ ] ViewModel 是否没有由 `main.cpp` 创建（由对应 View 创建）。
- [ ] 自定义类型是否早于 Subscribe/Publish 注册。
- [ ] Logger tag 是否设置清楚。
- [ ] 顶层 View 是否由 main 创建。
- [ ] （QML 路径）应用壳是否为 `QGuiApplication` + `QQmlApplicationEngine`（Widgets+QML 混合才用 `QApplication`）。
- [ ] （QML 路径）QML 类型注册是否在 `Bootstrap::InstallAll(ctx)` 之后、`engine.load()` 之前。
- [ ] （QML 路径）是否设置 Logger 发布 tag，且 QML 加载失败分支是否先调用 `Bootstrap::Shutdown(ctx)`。
- [ ] （QML 路径）`setContextProperty` 是否仅用于全局单例服务（`AppContext`），未用于每 View 的 ViewModel。

