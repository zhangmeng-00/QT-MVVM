# MediatorMVAQt Widgets Template

这是 MediatorMVAQt 的 Qt Widgets 项目模板。核心消息链只依赖 Qt Core；属性绑定和日志能力均为可选扩展。

## 模块

- `MediatorCore`：Mediator、Topic、Policy、Observe、ActorObserve、BaseModel 和 BaseViewModel。
- `MediatorRuntime`：AppContext 及组件装配、线程和生命周期管理。
- `MediatorBinding`：可选的 Widgets 属性绑定。
- `MediatorLoggingCore`：可选的 Logger 与 LogEntry，只依赖 Qt Core 和 MediatorCore。
- `MediatorLoggingUi`：可选的日志持久化和 Widgets 列表界面，依赖 Qt Sql、MediatorBinding 和 MediatorLoggingCore。
- QML 注册与受限消息桥随 --qml 变体分发。

日志不属于标准框架基础。启用后，Logger 由 AppContext 管理并显式注入使用者；不要使用 Logger 单例或日志宏。

## Model 与 ViewModel 分发

BaseModel 和 BaseViewModel 使用相同的注册式队列分发链：

```text
ObserveData -> Enqueue -> Drain -> RegisterHandler(s) -> private handler
```

派生类在 `SetupSubscriptions()` 中声明 `Subscribe(...)` 和 `RegisterHandler(s)`。注册 lambda 只负责转发，业务处理或 UI 状态更新放在私有 handler 中。ViewModel 不重写 `ObserveData()`。

## 构建开关

- `MEDIATOR_BUILD_DEMOS`：构建示例。
- `MEDIATOR_BUILD_TESTS`：构建测试。
- `MEDIATOR_ENABLE_BINDING`：启用 Widgets 属性绑定。
- `MEDIATOR_ENABLE_LOGGING_CORE`：启用无界面的日志核心。
- `MEDIATOR_ENABLE_LOGGING_UI`：启用日志持久化和 Widgets UI，并自动要求日志核心与 Binding。
- `MEDIATOR_ENABLE_QML`：本 Widgets 模板未分发 core/qml，保持 OFF。

## 应用装配

应用层 Bootstrap 通过 `AppContext::AddComponent<T>()` 按依赖顺序安装全局 Model 和可选服务。ViewModel 由对应 View 创建，不放入 Bootstrap。

Bootstrap 逆序调用 RemoveComponent(component, beforeDestroy)，关闭钩子在组件所属线程执行；成功后清空装配状态。

## 快速构建

```bash
cmake -S . -B build -DMEDIATOR_BUILD_DEMOS=ON -DMEDIATOR_BUILD_TESTS=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

日志核心示例：

```bash
cmake -S . -B build-logging -DMEDIATOR_ENABLE_LOGGING_CORE=ON
cmake --build build-logging
```

日志 UI 示例：

```bash
cmake -S . -B build-logging-ui -DMEDIATOR_ENABLE_LOGGING_UI=ON
cmake --build build-logging-ui
```
