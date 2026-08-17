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

## QML 应用启动（可选，MEDIATOR_ENABLE_QML=ON）

当项目启用 QML 门控（顶层 `CMakeLists.txt` 中 `option(MEDIATOR_ENABLE_QML ... OFF)`，需显式置 ON）时，应用壳从 Widgets 切换为 QML 引擎驱动。

- 应用壳使用 `QGuiApplication`（QML 路径不依赖 Qt Widgets）；仅当 Widgets+QML 混合（例如主窗口仍是 QWidget、局部嵌入 `QQuickWidget`）时才继续使用 `QApplication`。
- ViewModel 通过 `MEDIATOR_REGISTER_QML_VIEWMODEL(ClassName, Uri, Major, Minor, QmlName)` 宏注册（`ext/qml/QmlViewModelRegistration.h`），**必须早于 `engine.load()`**，QML 侧才能用 `import Uri Major.Minor` + `QmlName` 实例化对应类型。
- context 注入原则：`engine.rootContext()->setContextProperty()` **仅用于全局单例服务**（如 `AppContext`），不用于每 View 的 ViewModel——后者走 `qmlRegisterType` + QML 侧 `property` 声明按需实例化，避免污染全局命名空间。
- `AppContext` 组件注册仍走 `ctx.AddComponent<T>()`，与 Widgets 路径完全一致，不因 QML 路径而改变。
- 顶层 ViewModel 由 QML 文件创建并持有（对应"ViewModel 不由启动器创建"的规则），`main.cpp` 只负责类型注册与引擎加载。

  ```cpp
  #include <QGuiApplication>
  #include <QQmlApplicationEngine>
  #include <QUrl>
  #include "AppContext.h"
  #include "QmlViewModelRegistration.h"
  #include "TemperatureViewModel.h"

  int main(int argc, char* argv[])
  {
      QGuiApplication app(argc, argv);

      auto& ctx = AppContext::instance();

      // 注册顶层 Model / 服务（与 Widgets 路径一致）
      auto* logModel = ctx.AddComponent<LogModel>(/* ... */);
      auto* sensorModel = ctx.AddComponent<SensorModel>(/* ... */);

      // 注册 QML ViewModel：必须早于 engine.load()
      MEDIATOR_REGISTER_QML_VIEWMODEL(TemperatureViewModel,
                                      "MyFramework.Qml", 1, 0,
                                      "TemperatureViewModel");

      QQmlApplicationEngine engine;

      // setContextProperty 仅用于全局单例服务，不用于每 View 的 ViewModel
      engine.rootContext()->setContextProperty("appContext", &ctx);

      engine.load(QUrl(QStringLiteral("qrc:/main.qml")));
      if (engine.rootObjects().isEmpty())
          return -1; // QML 加载失败

      return app.exec();
  }
  ```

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
- [ ] （QML 路径）应用壳是否为 `QGuiApplication` + `QQmlApplicationEngine`（Widgets+QML 混合才用 `QApplication`）。
- [ ] （QML 路径）ViewModel 是否通过 `MEDIATOR_REGISTER_QML_VIEWMODEL` 注册且早于 `engine.load()`。
- [ ] （QML 路径）`setContextProperty` 是否仅用于全局单例服务（`AppContext`），未用于每 View 的 ViewModel。
