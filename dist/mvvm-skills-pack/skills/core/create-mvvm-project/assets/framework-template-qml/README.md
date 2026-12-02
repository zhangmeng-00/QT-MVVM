# MediatorMVAQt QML Template

这是 MediatorMVAQt 的 Qt Quick/QML 项目模板。Qt Charts 示例窗口使用 `QApplication` 和 `QQmlApplicationEngine`，ViewModel 通过运行时类型注册暴露给 QML。

## 默认边界

- `MediatorCore` 和 `MediatorRuntime` 提供消息通信、队列分发与组件生命周期。
- `MediatorQml` 默认启用，提供 ViewModel 注册和受限消息桥。
- `MediatorBinding` 默认关闭；QML 使用声明式属性绑定。
- Widgets 日志 UI 不包含在此模板中。
- `MediatorLoggingCore` 可选，默认 Demo 不依赖 Logger。

日志不属于标准框架基础。启用日志核心后，Logger 由 AppContext 管理并显式注入使用者；不要使用 Logger 单例或日志宏。

## Model 与 ViewModel 分发

BaseModel 和 BaseViewModel 使用相同的注册式队列分发链：

```text
ObserveData -> Enqueue -> Drain -> RegisterHandler(s) -> private handler
```

派生类在 `SetupSubscriptions()` 中声明 `Subscribe(...)` 和 `RegisterHandler(s)`。注册 lambda 只转发到私有 handler；ViewModel 不重写 `ObserveData()`，handler 只维护 UI 状态并发出属性通知。

## QML 约束

- 在 `QQmlApplicationEngine::load()` 前注册 BaseViewModel、具体 ViewModel 和 EventIds。
- QML View 通过 BaseViewModel 的 `Q_INVOKABLE virtual` 事件入口发送用户事件。
- senderId 使用集中定义的 EventIds，不在 QML 中散落字符串。
- 业务 Topic 由具体 ViewModel 订阅；消息桥只用于明确允许的系统级 Topic。
- `engine.rootObjects().isEmpty()` 时必须调用 `Bootstrap::Shutdown()` 后退出。

## 构建开关

- `MEDIATOR_ENABLE_QML`：默认 `ON`。
- `MEDIATOR_ENABLE_BINDING`：默认 `OFF`。
- `MEDIATOR_ENABLE_LOGGING_CORE`：启用可选日志核心。
- `MEDIATOR_ENABLE_LOGGING_UI`：此模板未分发 logging-ui 源目录，保持 OFF。
- `MEDIATOR_BUILD_DEMOS`：构建 QML 示例。
- `MEDIATOR_BUILD_TESTS`：构建测试。

## 应用装配

应用层 Bootstrap 通过 `AppContext::AddComponent<T>()` 安装全局 Model 和可选服务。QML 创建的 ViewModel 在引擎加载后连接 AppContext；Bootstrap 不创建 View 或 ViewModel。

关闭时，Bootstrap 在组件所属线程内释放资源，按安装的反向顺序移除组件，并清空状态以支持再次安装。

## 快速构建

Qt 5.15 环境需要 Core、Gui、Widgets、Qml、Quick、Quick Controls 2 和 Charts 模块；测试还需要 Qt Test：

```bash
cmake -S . -B build -DMEDIATOR_BUILD_DEMOS=ON -DMEDIATOR_BUILD_TESTS=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

启用可选日志核心：

```bash
cmake -S . -B build-logging -DMEDIATOR_ENABLE_LOGGING_CORE=ON
cmake --build build-logging
```
