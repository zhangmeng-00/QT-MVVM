---
name: write-model
description: "Use when implementing a MediatorCore BaseModel subclass for backend business logic, devices, data sources, timers, external APIs, tag-to-private-handler mapping, Publish output, child Model startup, lifecycle, and logging."
---

# Write Model

## 职责

编写 `BaseModel` 子类，负责后台业务、设备、数据源、定时器、外部接口和发布状态。

## 规则

- 继承 `BaseModel`，不要直接继承 `ActorObserve`。
- 构造函数只做成员初始化。
- 订阅和 handler 注册放在 `SetupSubscriptions()`。
- `SetupSubscriptions()` 只表达 `Subscribe(...)` 和 `RegisterHandlers({...})`。
- `RegisterHandlers({...})` 推荐只保留 `tag -> 私有成员函数` 映射。
- lambda 只做转发，不写业务分支。
- `ObserveData()` 尽量只有一行 `Enqueue(tag, value);` 或等价 dispatch。
- handler 不直接调用 View/ViewModel/其他 Model。
- Model 可以启动子 Model，但必须通过 `AppContext` 或等价容器托管，并传递显式启动参数。
- **全局共享 Model 只由 `Bootstrap::InstallAll` 通过 `AppContext::AddComponent<T>(显式参数)` 创建**，绝不由 View/ViewModel 创建或获取。
- **生命周期 shutdown 必须在组件所属线程内调用**：同线程对象直接调用；独立线程对象经 `QMetaObject::invokeMethod(..., Qt::BlockingQueuedConnection)` 投递到组件线程。
- `shutdown()` 必须关闭线程绑定资源（例如 `QSqlDatabase`、定时器、设备句柄），且资源关闭完成后由 Bootstrap 调用 `AppContext::RemoveComponent()` 销毁全局组件；不得只停资源却把跨线程对象遗留到进程退出。
- 遵循 `$design-mediator-message` 输出的 tag/type 契约。
- 遵循 `$design-mediator-policy` 输出的 Policy 决策。
- **Publish 载荷按类型优先级选择**：Qt 基础类型（`bool` / `int` / `double` / `QString` 等）→ `QVariantMap` → `QVariantList` → 自定义类型；示例优先用 `QVariant(false)`、`QVariant("running")`、`QVariantMap` 等通用类型，仅在契约明确要求时用自定义类型。

## 推荐输出

- Model 头文件和实现文件。
- `SetupSubscriptions()`。
- handler 映射。
- 每个 tag 对应的私有 handler 函数。
- `initialize()` / `shutdown()`。
- 必要测试建议。

## 推荐模式

`SetupSubscriptions()` 保持短小，只表达订阅和映射：

```cpp
void SineModel::SetupSubscriptions()
{
    Subscribe("sine/cmd/start", QVariant(false),
              std::make_shared<AlwaysPolicy>());
    Subscribe("sine/cmd/stop", QVariant(false),
              std::make_shared<AlwaysPolicy>());

    RegisterHandlers({
        {"sine/cmd/start", [this](const QVariant& v) { handleStartCommand(v); }},
        {"sine/cmd/stop",  [this](const QVariant& v) { handleStopCommand(v); }},
    });
}
```

业务逻辑放到私有函数：

```cpp
void SineModel::handleStartCommand(const QVariant& value)
{
if (!value.toBool()) {
        return;
    }

    m_running = true;
    m_paused = false;
    startTimer();
    Publish("sine/status", QVariant("running"));
}
```

日志是可选扩展。只有应用明确启用 `MediatorLoggingCore` 并向 Model 注入
`Logger*` 时才记录日志；禁止使用 `Logger::instance()` 或 `LOG_*` 宏。

## 不负责

- 不创建 View/ViewModel。
- 不设计 UI。
- 不选择或设计 Policy。
- 不定义 tag/type 契约。

## 自查清单

- [ ] 是否继承 `BaseModel`。
- [ ] 构造函数是否只做成员初始化。
- [ ] 订阅和 handler 是否在 `SetupSubscriptions()`。
- [ ] `RegisterHandlers()` 是否只做 tag 到私有函数的映射。
- [ ] `ObserveData()` 是否只有一行入队/dispatch。
- [ ] 是否没有直接调用 View/ViewModel/其他 Model。
- [ ] 子 Model 是否由 `AppContext` 托管并接收显式参数。
- [ ] 是否未强制依赖可选 Logger、全局单例或日志宏。
- [ ] 全局共享 Model 是否只由 `Bootstrap::InstallAll` 经 `AddComponent` 创建，未在 View/VM 中创建或获取。
- [ ] `shutdown()` 是否可在组件所属线程内调用（独立线程对象经 `invokeMethod` 投递）。
- [ ] `shutdown()` 是否关闭线程绑定资源，并由 Bootstrap 在关闭后调用 `RemoveComponent()` 销毁全局组件。

