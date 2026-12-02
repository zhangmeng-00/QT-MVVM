# MediatorCore - Qt 5 MVVM 消息框架

MediatorCore 使用 Mediator、Observer 和 Actor 投递模型，让 Model、ViewModel 与 View 通过类型感知的 tag 消息解耦。标准核心只依赖 Qt Core。

从[可运行的正弦波示例](demo/README.md)开始，跟随一次按钮点击观察命令、状态和曲线更新。

## 框架组成

- `MediatorCore`：Mediator、Topic、Policy、Observe、ActorObserve、BaseModel 和 BaseViewModel。
- `MediatorRuntime`：AppContext 及组件装配、线程和生命周期管理。
- `MediatorBinding`：可选的 Qt Widgets 属性绑定。
- `MediatorQml`：可选的 QML 类型注册和受限系统消息桥。
- `MediatorLoggingCore`：可选的 Logger 与 LogEntry。
- `MediatorLoggingUi`：可选的 SQLite 持久化和 Widgets 日志界面。

日志不是标准框架基础，Modbus 也不属于本框架。日志启用后由 AppContext 托管 Logger，并向需要日志的组件显式注入；框架不使用 Logger 单例或日志宏。

## 消息与线程模型

Mediator 按 `QVariant` 类型和 tag 路由消息，Topic 通过 Policy 决定是否通知订阅者。ActorObserve 将跨线程消息投递回对象所属线程，保证回调串行执行。

BaseModel 和 BaseViewModel 使用同一条注册式队列分发链：

```text
ObserveData -> Enqueue -> Drain -> RegisterHandler(s) -> private handler
```

派生类在 `SetupSubscriptions()` 中声明 `Subscribe(...)` 和 `RegisterHandler(s)`。映射 lambda 只转发到私有 handler；业务逻辑或 UI 状态更新不写在映射中，ViewModel 也不重写 `ObserveData()`。

## 分层职责

- Model 负责业务、设备、数据源和外部接口，通过 tag 发布状态。
- ViewModel 订阅 Model 状态，维护 `Q_PROPERTY`，并把用户事件转换为命令 tag。
- View 只负责控件、布局、绑定与事件转发，不直接调用 Model。
- Bootstrap 只装配全局 Model 和可选服务，不创建 View 或 ViewModel。

View 事件统一调用 BaseViewModel 的 `Q_INVOKABLE virtual` 方法，并使用集中定义的 EventIds 标识来源。Widgets 属性使用 MediatorBinding 单向绑定；QML 使用声明式绑定。

## 生命周期

```cpp
auto& context = AppContext::instance();
Bootstrap::InstallAll(context);

MainView view;
view.show();
const int result = app.exec();

Bootstrap::Shutdown(context);
return result;
```

在 AppContext 所属线程调用 `AddComponent<T>()` 和 `RemoveComponent()`。`AddComponent<T>()` 返回非空指针、`ConnectObserve(obs)` 返回 true 时，订阅已就绪，可以立即发布首条命令。跨线程调用需要目标线程能处理事件。Mediator 线程尝试同步接入其他线程的对象会返回 false。

外部对象在其所属线程销毁，所有者可提前调用 `DisconnectObserve(obs)` 停止投递。Bootstrap 反向调用 `RemoveComponent(component, close)`，使关闭钩子和析构在组件所属线程连续执行。QML 加载失败也要执行 Bootstrap::Shutdown。

## 构建开关

```text
MEDIATOR_ENABLE_BINDING=ON
MEDIATOR_ENABLE_QML=OFF
MEDIATOR_ENABLE_LOGGING_CORE=OFF
MEDIATOR_ENABLE_LOGGING_UI=OFF
MEDIATOR_BUILD_DEMOS=ON
MEDIATOR_BUILD_TESTS=OFF
```

启用 LoggingUi 会自动启用 LoggingCore 和 Binding。QML 模板默认启用 QML、关闭 Binding，且不包含 LoggingUi。

## 构建

```bash
cmake --preset vs2019-x86 -DMEDIATOR_BUILD_TESTS=ON
cmake --build --preset vs2019-x86-debug
ctest --test-dir build/vs2019-x86 -C Debug --output-on-failure
```

第一次接入请按[中文使用说明](docs/使用说明.md)运行正弦波 Widgets 示例，再用安装包构建独立程序。内部模块和依赖关系见 [框架架构说明](docs/framework-architecture.md)。

## 配套技能包

[下载本版本的技能包 ZIP](dist/mvvm-skills-pack.zip) · [安装、生成工程与测试命令](dist/mvvm-skills-pack/README.md)
