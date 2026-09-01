# 框架架构说明

## 模块边界

`MediatorCore` 是唯一核心库，只包含消息路由、线程投递、订阅策略以及 Model/ViewModel 基类，且只依赖 Qt Core。

```text
MediatorCore
├── mediator/   Mediator、Topic、Observe
├── actor/      ActorObserve
├── policy/     ISubscriptionPolicy、AlwaysPolicy、ValueChangedPolicy
├── model/      IModel、BaseModel
└── viewmodel/  BaseViewModel

MediatorRuntime -> AppContext
MediatorBinding -> Widgets 属性绑定（可选）
MediatorQml     -> QML 系统服务桥（可选）
MediatorLoggingCore -> Logger、LogEntry（可选）
MediatorLoggingUi   -> SQLite、日志 ViewModel、Widgets View（可选）
```

日志和 Modbus 都不是核心组成。Modbus 已从活动源码与构建目标中移除。

## 消息链

发布者调用 `Observe::Publish(tag, value)`，Mediator 根据 `value.typeName() + tag` 定位 Topic。Topic 对订阅者应用 Policy 后调用 `OnDataReceived()`。`ActorObserve` 把跨线程消息投递回观察者所属线程。

```text
Publish -> Mediator -> Topic -> Policy -> ActorObserve -> ObserveData
```

`SetupSubscriptions()` 必须在对象接入 Mediator 后执行，不能在构造函数中订阅，否则订阅信号可能在连接建立前丢失。

## Model 与 ViewModel 队列

`BaseModel` 和 `BaseViewModel` 都先把收到的数据放入线程安全队列，再通过 Qt 事件循环批量 Drain。业务处理因此始终在对象所属线程串行执行。

- `BaseModel::ObserveData()` 固定入队，Drain 后根据 tag 调用已注册 handler。
- `BaseViewModel::ObserveData()` 固定入队，Drain 后根据 tag 调用 `RegisterHandler(s)` 注册的私有 handler。
- View 事件不走数据队列，而是调用 `BaseViewModel` 的虚事件方法，如 `onClicked(senderId)`，由具体 ViewModel override。

## 线程与生命周期

`AppContext` 创建独立 Mediator 线程，并通过 `AddComponent<T>()` 托管全局组件。Bootstrap 属于应用层，负责按依赖顺序安装全局 Model/服务；关闭时在组件所属线程停止资源，再按安装逆序调用 `RemoveComponent()`。

View 创建并持有自己的 ViewModel。View/ViewModel 不通过 Bootstrap 获取 Model，跨层协作只使用 Mediator tag。

## 扩展规则

新能力只有满足以下条件才进入 Core：不依赖 UI、数据库或业务协议；能服务多数应用；接口长期稳定。Widgets、QML、日志、设备协议和业务模块都应作为可选扩展或应用代码。

日志扩展分两层：`MediatorLoggingCore` 只依赖 Qt Core；`MediatorLoggingUi` 才依赖 Widgets、SQL 和 Binding。Logger 不使用单例和宏，由 Bootstrap 按需创建并显式注入。

## 测试边界

- Core 测试不得引用 Logger、LogEntry、Widgets 或 SQL。
- LoggingCore 测试验证结构化消息发布，不加载 UI。
- LoggingUi 测试验证 SQLite、列表发布和 ViewModel 增量更新。
- QML 测试在 `MEDIATOR_ENABLE_QML=ON` 时运行，业务 Topic 仍必须经过 ViewModel。
