# iceoryx2 接入 Qt Mediator 框架设计文档

## 1. 概述

本文档定义 `iceoryx2` 接入 `MediatorMVAQt` 的总体架构设计。

本次设计的前提约束已经确认：

- 保留现有上层 `Observe / Topic / Mediator / Policy / ActorObserve` API 语义
- 首版按跨进程可用来设计，而不是只做进程内抽象
- 对外统一使用方式，内部分级 topic
- 首版只覆盖 `publish-subscribe`，不把 `event / request-response / blackboard` 一起纳入

设计目标不是把业务层直接改写成 `iceoryx2` API，而是在不破坏现有 Qt MVVM + Mediator 交互模型的前提下，引入可插拔的跨进程零拷贝数据通路。

## 2. 设计目标

### 2.1 目标

- 保持业务层 `Publish/Subscribe` 用法尽量不变
- 为高频、大 payload、跨进程数据流提供 `iceoryx2` 后端
- 保留现有 `ActorObserve` 线程归属与 Qt 回调模型
- 将控制面与数据面解耦，避免 `iceoryx2` 直接侵入业务对象
- 支持按 topic 家族逐步迁移，而不是一次性整体切换

### 2.2 非目标

- 不在首版支持任意 `QVariant` 自动跨进程零拷贝
- 不在首版统一所有 topic 到单一 transport 语义
- 不在首版覆盖 `event`、`request-response`、`blackboard`
- 不在首版引入任意类型自动序列化为 `iceoryx2` payload

## 3. 总体原则

### 3.1 控制面 / 数据面分离

框架拆成两面：

- 控制面：`Mediator / Topic / Policy / Observe / ActorObserve`
- 数据面：`TransportBackend / iceoryx2 / typed message / shared memory`

控制面负责：

- topic 生命周期
- 订阅关系
- sticky 语义
- policy 过滤
- 本地线程投递
- UI 回调一致性

数据面负责：

- 样本跨进程传输
- 共享内存生命周期
- 零拷贝 loan / send / receive / release
- history / buffer / overflow 等 QoS

### 3.2 保留上层 API，替换下层能力

业务层继续以 `Observe::Publish()` 和 `Subscribe()` 为入口。

`iceoryx2` 不直接暴露给 `Model / ViewModel / View`，而是放在新的 transport 后端层中，通过框架内部 descriptor、registry、adapter 和 backend 组合接入。

### 3.3 对外统一，内部分级

业务层看到的是统一的 topic 使用方式。

框架内部必须对 topic 分级：

- 本地控制型 topic
- 跨进程数据型 topic
- 混合型 topic

只有被显式注册为跨进程 typed topic 的消息，才允许进入 `iceoryx2` 数据面。

## 4. 目标分层与核心角色

### 4.1 现有层保留

- `Observe / ActorObserve / BaseModel / BaseViewModel`
- `Mediator`
- `Topic`
- `Policy`
- `AppContext`

这些对象继续作为业务框架主体存在。

### 4.2 新增层

#### 4.2.1 TopicDescriptor / TopicRuntimeDescriptor

定义 topic 静态描述信息：

- `tag`
- typed message type id
- backend kind
- cross-process flag
- QoS
- fallback 规则
- adapter / type trait 绑定

#### 4.2.2 TopicRegistry

启动阶段集中注册所有 typed topic 和其 transport 配置。

绑定关系不放在 `Observe` 调用点，也不放在 `Topic` 构造期，而是放在 registry 中统一声明。

#### 4.2.3 TransportBackend

统一底层传输抽象，至少包括：

- `LocalTransportBackend`
- `Iceoryx2TransportBackend`

#### 4.2.4 MessageTypeTraits / VariantAdapter

负责：

- 判定某类型是否允许跨进程传输
- `QVariant <-> typed message` 双向适配
- 决定是否允许 fallback

#### 4.2.5 Iceoryx2NodeManager

负责：

- 进程级 `Node` 生命周期
- 初始化与关闭
- 重连与资源回收入口

#### 4.2.6 Iceoryx2ServiceRegistry

负责：

- 按 topic descriptor 创建 service
- 缓存 publisher / subscriber 端口
- 统一命名规则和资源查找

## 5. 统一发布 / 订阅数据流

### 5.1 发布路径

业务层调用：

```cpp
Publish(tag, QVariant);
```

运行时路径：

1. `Observe::Publish()`
2. `Mediator::OnPublish()`
3. `Mediator` 按 `tag` 查询 `TopicRegistry`
4. 定位或创建对应 `Topic`
5. `Topic` 完成控制面动作：
   - sticky cache 更新
   - 当前状态更新
   - policy 上下文准备
6. `Topic` 根据 descriptor 选择 backend
7. backend 执行真正投递：
   - 本地：直接本地分发
   - 跨进程：转换为 typed message 后写入 `iceoryx2`

### 5.2 订阅路径

业务层调用：

```cpp
Subscribe(tag, defaultValue, policy);
```

运行时路径：

1. `Observe::Subscribe()`
2. `Mediator::OnSubscribe()`
3. `Topic` 保存 observer 与 policy 关系
4. 若 topic 启用 sticky，本地立即 replay 最近值
5. 若 topic 绑定 `Iceoryx2TransportBackend`，框架内部创建 transport 适配订阅者
6. 远端 sample 到达后，经 adapter 回流到本地 `Topic`
7. `Topic` 再按照本地 policy 和线程模型投递给 observer

### 5.3 核心约束

- 本地 observer 不直接接触 `iceoryx2 subscriber`
- `Topic` 仍是 observer 分发中心
- 远端数据必须先回到框架控制面，再进入 `ActorObserve`

## 6. Topic 分级策略

### 6.1 本地控制型 topic

仅走 `LocalTransportBackend`。

特点：

- UI 驱动
- 消息小
- 更依赖 Qt / `QVariant` 语义
- 更关心线程切换而不是跨进程吞吐

### 6.2 跨进程数据型 topic

走 `Iceoryx2TransportBackend`。

特点：

- typed message 明确
- 高频或大 payload
- 有跨进程共享需求
- 值对象语义稳定

### 6.3 混合型 topic

原始 typed 数据走 `iceoryx2`，本地派生摘要状态供 UI 使用。

例如：

- 数据流：`sensor/raw`
- 展示流：`sensor/status`

### 6.4 框架规则

- 默认 topic 都是本地控制型
- 只有显式注册为跨进程 topic 的 tag 才允许绑定 `iceoryx2`

## 7. 消息类型边界

### 7.1 三层表示

#### 7.1.1 业务输入层

继续使用 `QVariant` 作为业务层统一入口。

#### 7.1.2 框架内部类型层

为跨进程 topic 定义 typed message，例如：

- `SensorSample`
- `ModbusSnapshot`
- `TelemetryFrame`

这层类型必须避免依赖复杂 Qt 对象图。

#### 7.1.3 传输层

`Iceoryx2TransportBackend` 只接受可安全跨进程传输的 typed message。

### 7.2 推荐规则

首版只允许以下数据进入 `iceoryx2`：

- POD 或近似 POD 的固定布局结构体
- 受控长度的连续内存数据块

### 7.3 设计结论

`iceoryx2` 接入不是“让现有 QVariant 自动跨进程”，而是“在保留上层 API 的同时，为可跨进程 topic 建立 typed 边界”。

## 8. Topic 与 typed message 的绑定位置

绑定发生在注册层，不发生在业务调用点。

### 8.1 推荐位置

`TopicRegistry / TopicRuntimeDescriptorRegistry`

绑定内容包括：

- topic tag
- typed message type
- backend kind
- QoS
- fallback 规则
- `VariantAdapter`

### 8.2 为什么放在 registry

- 避免 transport 类型泄漏到 `Observe::Publish/Subscribe`
- 避免 `Topic` 同时承担配置定义与运行时状态
- 避免依赖 `QVariant` 元信息做隐式猜测

### 8.3 生命周期

- 绑定发生在框架启动时
- 查询发生在 `Mediator` 路由时
- 执行发生在 adapter / backend 层

## 9. 错误处理与退化策略

### 9.1 配置期错误

例如：

- 缺少 adapter
- 重复注册同一 tag 为不同 typed message
- QoS 非法

处理：

- 启动阶段失败
- 不允许运行时静默兜底

### 9.2 发布期类型错误

例如：

- `QVariant` 中的值与 descriptor 指定类型不匹配

处理：

- 默认记录错误并拒绝发布
- 仅在 descriptor 明确声明允许 fallback 时，退回本地后端

### 9.3 运行期传输错误

例如：

- service 打开失败
- port 创建失败
- buffer 满
- QoS 不兼容

处理：

- 统一映射为框架内部 `TransportStatus`
- 可通过系统 topic 上报，例如 `sys/transport/status/<tag>`

### 9.4 生命周期错误

例如：

- 远端进程退出
- 共享内存资源丢失
- 节点重启

处理：

- 由 `Iceoryx2NodeManager` 和 backend 尝试自愈
- 自愈失败时只让该数据 topic 不可用，不影响整个控制面

### 9.5 总体原则

- 控制面永不崩
- 数据面允许失败，但必须可观测
- fallback 必须是显式 per-topic 配置

## 10. 线程模型与生命周期管理

### 10.1 线程模型

`ActorObserve` 保持现有职责：

- 将消息投递到对象所属线程
- 保证业务处理仍在 Qt 线程模型内完成

`Iceoryx2TransportBackend` 不直接调用业务 observer。

远端 sample 进入后流程为：

1. backend 接收 typed sample
2. adapter 转为框架内部事件
3. 回流到 `Topic`
4. `Topic -> Observe::OnDataReceived()`
5. `ActorObserve::handleData()` 将其投递到对象线程

### 10.2 生命周期

推荐持有关系：

- `AppContext`
  - `TopicRegistry`
  - `TransportBootstrap`
  - `Iceoryx2NodeManager`
- `Iceoryx2NodeManager`
  - 进程级 `Node`
- `Iceoryx2ServiceRegistry`
  - 按 topic 缓存 service / publisher / subscriber

### 10.3 推荐策略

- `Node` 进程级单例
- `Service` 按 topic 惰性创建
- backend 持有 publisher / subscriber
- topic 首次使用时初始化对应 transport

## 11. QoS 与现有 Policy 的关系

### 11.1 Policy 的职责

本地 observer 分发策略：

- `AlwaysPolicy`
- `ValueChangedPolicy`
- sticky replay

这些都是控制面逻辑，继续保留在 `Topic` 层。

### 11.2 QoS 的职责

数据面传输规则：

- `history_size`
- `subscriber_max_buffer_size`
- `max_borrowed_samples`
- `enable_safe_overflow`

这些属于 descriptor 中的 transport 配置。

### 11.3 明确边界

- `Policy` 决定本地 observer 是否收到通知
- `QoS` 决定 sample 在 transport 中如何存储与传输

### 11.4 具体结论

- `ValueChangedPolicy` 不映射成 `iceoryx2` 过滤能力
- `AlwaysPolicy(true)` 不直接等价于 `history_size(1)`
- `sticky replay` 留在框架层
- `history` 作用于跨进程 transport

二者可以同时存在，但不应混淆。

## 12. 目标模块图

建议新增以下模块：

- `core/topic/TopicDescriptor.h`
- `core/topic/TopicRegistry.h`
- `core/transport/ITransportBackend.h`
- `core/transport/LocalTransportBackend.*`
- `core/transport/iceoryx2/Iceoryx2TransportBackend.*`
- `core/transport/iceoryx2/Iceoryx2NodeManager.*`
- `core/transport/iceoryx2/Iceoryx2ServiceRegistry.*`
- `core/message/VariantAdapter.h`
- `core/message/TopicTypeTraits.h`

建议修改以下模块：

- `core/mediator/Mediator.*`
- `core/mediator/Topic.*`
- `app/AppContext` 或等价初始化入口

## 13. 分阶段落地路线

### 13.1 第一阶段

引入：

- descriptor
- registry
- backend 抽象

但先不接 `iceoryx2`，只让本地 transport 也走统一后端接口。

### 13.2 第二阶段

接入：

- `Iceoryx2NodeManager`
- `Iceoryx2ServiceRegistry`

仅支持一个 typed topic 家族，例如 `sensor/*`。

### 13.3 第三阶段

完成远端 sample 回流本地 `Topic` 的链路，打通：

- 远端 -> backend -> adapter -> topic -> actor observe

### 13.4 第四阶段

补齐：

- transport 状态
- 错误上报
- 自愈与重连

### 13.5 第五阶段

再考虑：

- mixed topic
- blackboard 风格状态同步
- 更复杂的 history / status 镜像

## 14. 首版范围建议

首版仅落地 `publish-subscribe`。

首批迁移对象优先考虑：

- `sensor/*`
- `modbus/*`
- `telemetry/*`

不建议首版直接迁移：

- `user/logList`
- UI 绑定列表模型
- 复杂 `QVariant` 聚合对象

## 15. 最终结论

推荐方案为：

- 对外统一 API
- 内部分级 topic
- 控制面 / 数据面分离
- `TopicRegistry` 负责 topic 与 typed message 绑定
- `Topic` 保留 observer / policy / sticky 语义
- `iceoryx2` 仅承担跨进程 typed 数据通路
- 首版先做 `publish-subscribe`

这套方案在迁移风险、可维护性、与现有 Qt 线程模型兼容性之间取得了最稳妥的平衡。
