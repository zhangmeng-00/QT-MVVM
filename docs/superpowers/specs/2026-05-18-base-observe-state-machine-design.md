# Base Observe State Machine Design

## 目标

在 `BaseModel` 与 `BaseViewModel` 中提供一套可选使用的队列驱动型状态机能力，让具体 Model/ViewModel 可以在 `ObserveData(tag, value)` 收到数据后，把数据显式转换为状态机事件，并在当前状态对应的处理函数中编写业务逻辑。

本设计采用 opt-in 方案：框架提供统一工具与约束，但不强制接管所有现有 `ObserveData()`，避免一次性重写既有 Model/ViewModel。

## 背景

当前消息链路为：

1. 业务对象通过 `SetupSubscriptions()` 订阅 Topic。
2. `Mediator/Topic` 根据 tag、value 类型与 Policy 分发数据。
3. `ActorObserve::handleData()` 将数据投递回观察者所属线程。
4. 派生类在 `ObserveData(tag, value)` 中用 `if/else` 编写逻辑。

这条链路已经具备线程切换与串行执行能力。新增状态机不应重复创建线程，也不应绕过 `Mediator` 或改变 MVVM 调用方向。

## 设计决策

采用“基类提供工具，派生类显式接入”的方式：

- `BaseModel` 与 `BaseViewModel` 暴露受保护的状态机 API。
- 派生类仍然可以继续 override `ObserveData()`。
- 派生类需要状态机时，在 `ObserveData()` 中调用 `EnqueueStateEvent(tag, value)`。
- 状态机按 FIFO 顺序处理事件。
- 事件处理函数只在对象所属线程执行。
- 当前状态决定事件如何处理；没有匹配 handler 时默认忽略并记录调试信息。

这个方案优先解决重复 `if/else` 与流程状态散落的问题，同时保留现有代码的稳定性。

## 非目标

- 不把 `ObserveData()` 改成 final。
- 不强制迁移 `UserModel`、`UserViewModel`、`SensorViewModel` 等既有类。
- 不引入第三方状态机库。
- 不新增跨 Model/ViewModel 的直接调用能力。
- 不在第一版支持层级状态、并行状态、超时状态或持久化状态。
- 不把状态机事件替代 `Mediator` 的 Topic/Policy 机制。

## 核心概念

### 状态

状态使用轻量标识表示，第一版建议使用 `QString`：

- 默认状态：`"default"`。
- 业务可定义 `"idle"`、`"connecting"`、`"running"`、`"error"` 等状态。
- 状态只描述当前对象内部流程，不代表全局系统状态。

### 事件

状态机事件由 Observe 数据转换而来：

- `tag`：原始 Topic tag。
- `value`：原始 `QVariant` 数据。

第一版事件结构保持简单，不额外引入事件 ID、时间戳或来源对象。若后续复杂模块需要，可以在扩展状态机中追加。

### Handler

Handler 是当前状态下某个 tag 的处理函数：

```cpp
RegisterStateHandler("idle", TAG_USER_SCORE, [this](const QString&, const QVariant& value) {
    // 状态中的业务逻辑
});
```

Handler 可以：

- 更新对象内部状态。
- 调用 `SetState()` 切换状态。
- 调用 `Publish()` 发布状态变化。
- 调用 `EnqueueStateEvent()` 派生新事件。

Handler 不应：

- 直接调用 View、Model 或其它层对象。
- 阻塞事件循环执行长耗时任务。
- 在 ViewModel 中直接访问 Model。

## API 草案

`BaseModel` 与 `BaseViewModel` 提供一致的 protected API：

```cpp
using StateId = QString;
using StateEventHandler = std::function<void(const QString& tag, const QVariant& value)>;

void SetInitialState(const StateId& state);
void SetState(const StateId& state);
StateId CurrentState() const;

void RegisterStateHandler(const StateId& state,
                          const QString& tag,
                          StateEventHandler handler);

bool EnqueueStateEvent(const QString& tag,
                       const QVariant& value);
```

可选增强 API：

```cpp
void RegisterStateEntryHandler(const StateId& state,
                               std::function<void()> handler);

void RegisterStateExitHandler(const StateId& state,
                              std::function<void()> handler);
```

第一版可以先实现基础 API，入口/退出 handler 作为第二阶段实现项。

## 执行语义

### 入队

`EnqueueStateEvent(tag, value)` 将事件追加到状态机内部队列。

如果当前没有处理中的事件，状态机会立即开始 drain 队列；如果正在处理事件，新事件排在当前事件之后。

### 出队

状态机每次取队首事件，根据 `CurrentState() + tag` 查找 handler。

查找顺序：

1. 当前状态下该 tag 的 handler。
2. `"*"` 通配状态下该 tag 的 handler。
3. 当前状态下 `"*"` 通配 tag 的 handler。
4. 未命中则忽略并记录调试信息。

通配能力可降低重复注册，但第一版必须保持明确优先级，避免 handler 命中不可预测。

### 重入

Handler 内部再次调用 `EnqueueStateEvent()` 时，不允许递归执行新事件；新事件必须排队，等当前 handler 返回后再处理。

这能避免状态逻辑出现隐式递归和难以调试的调用栈。

### 线程

状态机不创建新线程。

正常路径下，`ObserveData()` 已经由 `ActorObserve` 投递回对象线程，因此状态机事件也在对象线程执行。

若未来公开 API 允许对象外部调用 `EnqueueStateEvent()`，该 API 必须检测线程归属：非对象线程调用时用 `QMetaObject::invokeMethod(..., Qt::QueuedConnection)` 投递回对象线程。

第一版 API 保持 protected，优先服务派生类内部调用。

## 与 MVVM 的关系

状态机只改变单个对象内部的逻辑组织方式，不改变层间通信规则：

- View 仍通过 Binding 或 ViewModel 的 `Q_INVOKABLE` 入口触发行为。
- ViewModel 仍通过 `Publish()` 向 Mediator 发布意图或 UI 状态。
- Model 仍通过订阅 Topic 接收业务命令或数据。
- Model 与 ViewModel 不直接互相调用。
- 状态机 handler 中的跨对象协作必须通过 `Publish()` 和订阅完成。

## 使用示例

派生类可以选择只把部分 tag 接入状态机：

```cpp
void UserModel::SetupSubscriptions()
{
    Subscribe(TAG_USER_SCORE, QVariant(0), std::make_shared<AlwaysPolicy>());

    SetInitialState("idle");
    RegisterStateHandler("idle", TAG_USER_SCORE,
        [this](const QString&, const QVariant& value) {
            const int newLevel = value.toInt() / 100;
            if (newLevel == m_level) {
                return;
            }

            m_level = newLevel;
            Publish(TAG_USER_LEVEL, QVariant::fromValue(m_level));
        });
}

void UserModel::ObserveData(const QString& tag, const QVariant& value)
{
    EnqueueStateEvent(tag, value);
}
```

也可以混合使用：

```cpp
void SomeViewModel::ObserveData(const QString& tag, const QVariant& value)
{
    if (tag == TAG_SIMPLE_DISPLAY) {
        updateSimpleProperty(value);
        return;
    }

    EnqueueStateEvent(tag, value);
}
```

## 文件边界

建议新增独立核心组件：

- `core/statemachine/QueuedStateMachine.h`
- `core/statemachine/QueuedStateMachine.cpp`

职责：

- 保存当前状态。
- 保存 handler 表。
- 保存事件队列。
- 执行 FIFO drain。
- 处理重入保护。

建议修改：

- `core/model/BaseModel.h`
- `core/model/BaseModel.cpp`
- `core/viewmodel/BaseViewModel.h`
- 如实现非 inline 构造或析构，可新增 `core/viewmodel/BaseViewModel.cpp`
- `core/CMakeLists.txt`

`QueuedStateMachine` 不依赖具体 Model/ViewModel，不包含 `Publish()`，不认识业务 tag。业务副作用由 handler 闭包调用宿主对象方法完成。

## 错误处理

第一版不使用异常。

错误策略：

- 重复注册同一 `state + tag`：返回失败或覆盖行为必须明确。建议默认覆盖并输出 debug 日志，便于测试中重配 handler。
- 未设置初始状态：第一次注册或入队前自动使用 `"default"`。
- 未命中 handler：不视为错误，输出 debug 日志。
- handler 为空：拒绝注册。

## 测试验收

新增 Qt Test 覆盖状态机核心行为：

- 注册 handler 后，事件入队能触发当前状态 handler。
- 未命中 handler 时不崩溃。
- handler 内切换状态后，后续事件按新状态分发。
- handler 内入队新事件时，新事件不会递归执行，而是在当前 handler 返回后执行。
- 多个事件按 FIFO 顺序执行。

新增 Base 集成测试：

- 测试派生 `BaseModel` 在 `ObserveData()` 中调用 `EnqueueStateEvent()` 后，handler 能被调用。
- 测试派生 `BaseViewModel` 能注册 handler 并更新属性或测试计数。
- 验证不使用状态机的既有派生类不受影响。

构建验证：

- `cmake --preset vs2019-x86 -DMEDIATOR_BUILD_TESTS=ON`
- `cmake --build --preset vs2019-x86-debug --target <新增测试目标>`
- `ctest --test-dir build/vs2019-x86 -C Debug --output-on-failure`

## 迁移策略

第一阶段只实现框架能力与测试，不迁移业务类。

第二阶段选择一个小型类验证迁移，例如 `UserModel`：

- 保留订阅逻辑。
- 将 `ObserveData(TAG_USER_SCORE)` 中的业务逻辑迁入 `"idle" + TAG_USER_SCORE` handler。
- `ObserveData()` 只调用 `EnqueueStateEvent(tag, value)`。
- 用测试或现有行为验证 `TAG_USER_SCORE -> TAG_USER_LEVEL` 不变。

第三阶段再考虑复杂模块，例如 Modbus 连接状态：

- `idle`
- `connecting`
- `connected`
- `polling`
- `error`

复杂模块若需要超时、延迟事件或进入/退出动作，再扩展 `QueuedStateMachine`，避免第一版过度设计。

## 风险与约束

- opt-in 方案不能强制所有 `ObserveData()` 进入状态机，团队需要约定新代码优先使用状态机。
- Handler 闭包捕获 `this`，必须依赖宿主对象生命周期；状态机作为宿主成员时不应越过宿主析构。
- 状态机 handler 中如果执行耗时逻辑，会阻塞对象线程，尤其是 ViewModel 会影响 UI 响应。
- 通配 handler 虽方便，但过度使用会让状态行为变隐式，应在代码审查中限制。

## 成功标准

- `BaseModel` 与 `BaseViewModel` 都具备同名状态机 API。
- 未使用状态机的现有类无需修改即可继续构建。
- 使用状态机的派生类可以在 `ObserveData()` 中一行入队并触发当前状态 handler。
- 状态机核心行为具备自动化测试。
- MVVM 分层、Mediator 通信和 ActorObserve 线程模型不被破坏。
