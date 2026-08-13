---
name: write-app-bootstrapper
description: "Use when writing or adjusting MediatorRuntime startup code: main.cpp, AppContext::AddComponent<T>() component registration order, Logger tags, qRegisterMetaType<T>(), top-level View creation, and keeping ViewModels owned by Views."
---

# Write App Bootstrapper

## 职责

编写 `main.cpp`，通过 `AppContext::AddComponent<T>()` 集中注册顶层 Model 和后台服务。

## 规则

- `main.cpp` 只做应用壳：`QApplication`、`AppContext::instance()`、组件注册（`AddComponent<T>()`）、顶层 View、`app.exec()`。
- 顶层 Model 通过 `AppContext::AddComponent<T>()` 托管（自动 ConnectObserve + 触发 `SetupSubscriptions()`，生命周期由 AppContext 统一托管）。
- ViewModel 不由启动器创建，必须由对应 View 创建。
- 全局自定义类型注册必须早于第一次 `Subscribe()` / `Publish()`。
- Logger tag 在启动阶段设置清楚。

## 推荐输出

- `main.cpp`，其中通过 `AppContext::AddComponent<T>()` 注册组件，例如：

  ```cpp
  #include <QApplication>
  #include "AppContext.h"

  int main(int argc, char* argv[])
  {
      QApplication app(argc, argv);

      auto& ctx = AppContext::instance();

      // 注册顶层 Model / 服务（自动 ConnectObserve + SetupSubscriptions）
      auto* logModel = ctx.AddComponent<LogModel>(/* ... */);
      auto* sensorModel = ctx.AddComponent<SensorModel>(/* ... */);

      // Logger 等非 QObject 托管对象需显式 ConnectObserve
      ctx.ConnectObserve(Logger::instance());

      // 顶层 View（内部创建自己的 ViewModel）
      auto* view = new MainView();
      view->show();

      int result = app.exec();
      delete view;
      return result;
  }
  ```

- `RegisterCustomMetaTypes()` 或等价入口。
- 启动顺序说明。

## 不负责

- 不创建 ViewModel。
- 不创建子 View。
- 不编写 Model 业务逻辑。
- 不选择 Policy。

## 自查清单

- [ ] `main.cpp` 是否只做应用壳（`QApplication`、`AppContext::instance()`、`AddComponent<T>()`、顶层 View、`app.exec()`）。
- [ ] 顶层 Model 是否通过 `AppContext::AddComponent<T>()` 托管。
- [ ] ViewModel 是否没有由 `main.cpp` 创建（由对应 View 创建）。
- [ ] 自定义类型是否早于 Subscribe/Publish 注册。
- [ ] Logger tag 是否设置清楚。
- [ ] 顶层 View 是否由 main 创建。
