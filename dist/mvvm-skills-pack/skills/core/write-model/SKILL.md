---
name: write-model
description: "Use when implementing a MediatorCore BaseModel subclass for backend business logic, devices, data sources, timers, external APIs, tag-to-private-handler mapping, Publish output, child Model startup, lifecycle, and logging."
---

# Write Model

示例使用生成工程 `demo/sinewave/` 中同名应用头文件。成员定义放入对应类的 .cpp；应用自己的 `app/Tags.h` 与事件 ID 头均在该示例目录内。

## 职责

编写 `BaseModel` 子类，负责后台业务、设备、数据源、定时器、外部接口和发布状态。

## 规则

- 继承 `BaseModel`，不要直接继承 `ActorObserve`。
- 构造函数只做成员初始化。
- 订阅和 handler 注册放在 `SetupSubscriptions()`。
- `SetupSubscriptions()` 可在所属线程准备定时器，然后执行 `Subscribe(...)` 和 `RegisterHandlers({...})`。
- `RegisterHandlers({...})` 推荐只保留 `tag -> 私有成员函数` 映射。
- lambda 只做转发，不写业务分支。
- BaseModel 已实现 ObserveData 入队及按 tag 分发，派生类实现 SetupSubscriptions。
- handler 不直接调用 View/ViewModel/其他 Model。
- Model 可以启动子 Model，但必须通过 `AppContext` 或等价容器托管，并传递显式启动参数。
- **全局共享 Model 只由 `Bootstrap::InstallAll` 通过 `AppContext::AddComponent<T>(显式参数)` 创建**，绝不由 View/ViewModel 创建或获取。
- 在 Bootstrap 中调用 ctx.RemoveComponent(model, [model] { model->shutdown(); })，停止投递后在组件所属线程关闭资源并析构。
- shutdown 中停止定时器、关闭设备或释放数据库连接；RemoveComponent 成功后清空装配指针。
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

`SetupSubscriptions()` 在所属线程准备定时器，防止重复登记订阅和映射：

```cpp
#include "SineModel.h"
#include "AlwaysPolicy.h"
#include "app/Tags.h"

void SineModel::SetupSubscriptions()
{
    setupTimer();

    if (m_subscriptionsConfigured) {
        return;
    }
    m_subscriptionsConfigured = true;

    Subscribe(SineTags::Start, QVariant(false),
              std::make_shared<AlwaysPolicy>());
    Subscribe(SineTags::Stop, QVariant(false),
              std::make_shared<AlwaysPolicy>());
    Subscribe(SineTags::Pause, QVariant(false),
              std::make_shared<AlwaysPolicy>());
    Subscribe(SineTags::Frequency, QVariant(1.0),
              std::make_shared<AlwaysPolicy>());
    Subscribe(SineTags::Amplitude, QVariant(1.0),
              std::make_shared<AlwaysPolicy>());
    Subscribe(SineTags::Phase, QVariant(0.0),
              std::make_shared<AlwaysPolicy>());

    // 纯转发：lambda 只调用私有 handler，业务逻辑在 handler 内。
    RegisterHandlers({
        {SineTags::Start,      [this](const QVariant& v) { handleStartCommand(v); }},
        {SineTags::Stop,       [this](const QVariant& v) { handleStopCommand(v); }},
        {SineTags::Pause,      [this](const QVariant& v) { handlePauseCommand(v); }},
        {SineTags::Frequency,  [this](const QVariant& v) { handleFrequencyCommand(v); }},
        {SineTags::Amplitude,  [this](const QVariant& v) { handleAmplitudeCommand(v); }},
        {SineTags::Phase,      [this](const QVariant& v) { handlePhaseCommand(v); }},
    });
}
```

业务逻辑放到私有函数：

```cpp
#include "SineModel.h"
#include "app/Tags.h"

void SineModel::handleStartCommand(const QVariant& value)
{

    if (!value.toBool()) {
        return;
    }
    m_running = true;
    m_paused = false;
    startTimer();
    Publish(SineTags::Status, QVariant("running"));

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
- [ ] 是否复用基类的 ObserveData 分发。
- [ ] 是否没有直接调用 View/ViewModel/其他 Model。
- [ ] 子 Model 是否由 `AppContext` 托管并接收显式参数。
- [ ] 是否未强制依赖可选 Logger、全局单例或日志宏。
- [ ] 全局共享 Model 是否只由 `Bootstrap::InstallAll` 经 `AddComponent` 创建，未在 View/VM 中创建或获取。
- [ ] `shutdown()` 是否可在组件所属线程内调用（托管组件使用 RemoveComponent 的关闭钩子）。
- [ ] `shutdown()` 是否关闭线程绑定资源，并由 Bootstrap 在关闭后调用 `RemoveComponent()` 销毁全局组件。

