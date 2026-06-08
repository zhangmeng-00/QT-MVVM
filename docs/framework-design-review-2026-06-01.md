# MediatorMVAQt 框架设计审查报告

**审查日期**: 2026-06-01  
**审查范围**: core/、app/、model/、viewmodel/、view/、CMakeLists.txt、tests/  
**审查方式**: 静态源码阅读，逐文件分析  
**目的**: 发现设计不合理之处、潜在风险与可优化方向，**不修改代码**

---

## 目录

1. [架构层面的问题](#1-架构层面的问题)
2. [消息总线核心的设计缺陷](#2-消息总线核心的设计缺陷)
3. [线程模型的安全隐患](#3-线程模型的安全隐患)
4. [生命周期管理的漏洞](#4-生命周期管理的漏洞)
5. [MVVM 分层违规与职责模糊](#5-mvvm-分层违规与职责模糊)
6. [Modbus 模块的设计问题](#6-modbus-模块的设计问题)
7. [依赖注入与工厂模式的应用问题](#7-依赖注入与工厂模式的应用问题)
8. [构建与依赖问题](#8-构建与依赖问题)
9. [测试覆盖不足](#9-测试覆盖不足)
10. [代码质量与可维护性问题](#10-代码质量与可维护性问题)
11. [优化方向汇总（按优先级）](#11-优化方向汇总按优先级)

---

## 1. 架构层面的问题

### 1.1 核心框架与 UI 层的耦合过重

**问题**: `MediatorCore` 库同时包含消息框架（Mediator/Topic/Observe/ActorObserve/Policy）、UI 绑定（Binding/BindingHelper）、UI 视图（LogListView）和数据模型（LogModel/LogEntry）。  
**后果**: 如果其他项目只想复用纯消息通信能力，必须链入 QtWidgets 和 QtSql。  
**证据**: `core/CMakeLists.txt` 中 `target_link_libraries` 依赖了 `Qt5::Widgets` 和 `Qt5::Sql`。

**建议**:
- 将核心消息框架拆分为 `MediatorCore`（仅 mediator/policy/actor，依赖 Qt5::Core）
- 将 UI 绑定、LogModel/LogListView 作为可选扩展库
- 参考文档中已有说明，但尚未落地

### 1.2 依赖反向：core 依赖 app

**问题**: `core/` 下的 `LogModel.cpp` 和 `LogListViewModel.cpp` 都 `#include "Tags.h"`，而 `Tags.h` 位于 `app/` 目录下。  
**后果**: 核心库无法脱离业务层独立编译或复用，按道理应该是 app 依赖 core，而非相反。  
**证据**:
- `core/model/LogModel.cpp:5:#include "Tags.h"`
- `core/viewmodel/LogListViewModel.cpp:4:#include "Tags.h"`

**建议**: 将 `Tags.h` 移入 `core/` 中的公共定义区（如 `core/tags/Tags.h`），或者让 LogModel 将 tag 作为构造参数注入。

### 1.3 Core CMake 通过 include path 隐式依赖 app

**问题**: `core/CMakeLists.txt` 的 `target_include_directories` 包含了 `../app` 目录。  
**证据**: `core/CMakeLists.txt:49:${CMAKE_CURRENT_SOURCE_DIR}/../app`  
**建议**: 这是非常规做法，应消除此依赖关系。

### 1.4 框架中同时使用 `handleData` 和 `ObserveData` 两套命名

**问题**: `Observe` 定义纯虚函数 `handleData()`，`ActorObserve` 将其重写后转发给 `ObserveData()`。  
**后果**: 派生类需要理解两层继承结构才能确定该重写哪个函数。文档称"业务实现写在 ObserveData"，但必须通过 ActorObserve 继承链才能到达。  
**证据**:
- `Observe.h:92:virtual void handleData(...) = 0;`
- `ActorObserve.h:34:virtual void ObserveData(...) = 0;`

**建议**: 
- 考虑在 `Observe` 中提供 `virtual void ObserveData(...)` 作为默认空实现
- 去掉 `handleData` 纯虚抽象
- 或者统一命名风格，消除两个名称的混淆

---

## 2. 消息总线核心的设计缺陷

### 2.1 Topic 索引策略复杂且不一致：typeName + tag

**问题**: Mediator 使用 `value.typeName() + tag` 双层索引 Topic，但这一策略导致：
- 同一个 tag 因为发布时的 QVariant 类型不同可能产生多个 Topic
- 订阅和发布之间的 Topic 查找可能不匹配
- 退订时 (OnUnsubscribe) 因为信号不携带 QVariant 类型信息，必须遍历所有 typeName

**证据**:
- `Mediator.h:78-80`: 双层 QMap 结构
- `Mediator.cpp:59`: `QString typeName = value.typeName();`
- `Mediator.cpp:106-136`: OnUnsubscribe 遍历所有 typeName

**建议**:
- 放弃基于 typeName 的 Topic 索引，直接使用 tag 作为唯一键
- 或者保持策略一致：退订信号也要携带 typeName/样板值
- 文档已提及此问题，但未给出根本解决方向

### 2.2 State Cache 与 Sticky 的实现耦合过紧

**问题**: 
- Mediator 维护 `m_stateCache`（`Mediator.h:80`）用于 sticky replay
- Topic 内部也维护 `m_lastValue`（`Topic.h:54-55`）用于自己的 replay
- 两处缓存共存，功能重叠，容易产生不一致

**证据**:
- sticky replay 在 `Mediator::OnSubscribe` 中从 cache 读取
- Topic::AddSubscriber 中有一段被注释掉的 lastValue replay 逻辑
- Topic::Notify 中也更新了 m_lastValue，但没有任何地方消费它

**建议**:
- 明确一处缓存作为"最近值"的来源
- 消除 Topic::m_lastValue，或将 sticky 完全托管到 Topic 内部
- 当前两处缓存并存，既浪费内存又增加了维护负担

### 2.3 Policy 过滤位置有隐蔽的竞态条件

**问题**: Topic::Notify 先做快照再在快照中应用 Policy 过滤（`Topic.cpp:174`）。但快照中的 `SubscriberItem` 包含 `QPointer<Observe>`，如果在快照后、回调前 observer 被销毁，policy 函数已被跳过，但回调仍然用已为空的 `s.observer.data()` 判断是否继续，无法正确还原 Policy 语义。

**证据**: `Topic.cpp:167-189`
```cpp
for (const auto& s : snapshot) {
    Observe* obs = s.observer.data();
    if (!obs) continue;
    // ... policy 判断 ...
}
```
如果 observer 在线程 A 销毁，QPointer 变空，但 lambda 已排队到线程 B，会造成无意义的回调跳转。

**建议**: 
- 在 lambda 内部（invokeMethod 回调中）再次检查 observer 有效性
- 或重新设计 Policy 过滤时机

### 2.4 跨线程消息流缺乏错误处理和超时机制

**问题**: 所有跨线程消息都使用 `Qt::QueuedConnection` 投递。如果接收方所在线程的事件循环繁忙或阻塞，消息会无限排队。没有超时、丢弃或背压机制。

**证据**: Mediator 和 Topic 全部使用 `Qt::QueuedConnection`，无 QoS 控制。

**建议**: 
- 对于关键状态 Topic 考虑"只保留最新值"的语义（类似邮箱的覆盖策略）
- 至少文档应当明确当前无背压控制的风险

---

## 3. 线程模型的安全隐患

### 3.1 ActorObserve 析构器存在不安全性

**问题**: `ActorObserve::~ActorObserve()` 中：
1. 先对对象已迁移到的线程调用 `m_thread->quit()` 和 `m_thread->wait()`
2. 然后判断 `m_thread->thread() == QThread::currentThread()`
3. 但此时线程的 quit() 可能尚未处理完排队的跨线程事件

**证据**: `ActorObserve.cpp:29-45`

**后果**: 
- 如果跨线程 lambda 还在排队，析构时对象已被销毁，lambda 中 `this` 悬空
- `delete m_thread` 与 `m_thread->deleteLater()` 的线程判断不能保证线程已安全停止

**建议**:
- 使用更安全的退出模式：先 disconnect 所有连接，再 quit+wait
- 考虑在析构前设置一个标志位，让排队的 lambda 检测到后直接返回
- 或者使用 RAII 方式管理线程生命周期

### 3.2 AppContext 中 Mediator 线程关闭有超时风险

**问题**: `AppContext::shutdownMediatorThread()` 中使用 `wait(3000)` 超时后如果线程未退出，会进入无限等待（`wait()` 无参数），这可能在主线程中造成永久阻塞。

**证据**: `AppContext.cpp:158-161`
```cpp
if (!m_mediatorThread->wait(3000)) {
    qWarning() << "...";
    m_mediatorThread->wait();  // 可能永久阻塞
}
```

**建议**: 
- 在首次超时后应强制终止或至少再次使用有限超时
- 考虑调用 `m_mediatorThread->requestInterruption()` 并配合线程内的中断检测

### 3.3 Cross-thread setParent 被静默跳过

**问题**: `AppContext::AddComponent` 和 `Bootstrap.cpp` 中的 `SetParentIfQObject` 在跨线程时会跳过 `setParent`。这导致：
1. AppContext 析构时不会自动清理这些实例
2. 这些对象变成孤儿对象，可能泄露

**证据**: 
- `AppContext.h:55-57`: 跨线程时只打 warning
- `Bootstrap.cpp:24-28`: 同样跳过

**建议**: 
- 在 AppContext 中维护一个手动清理列表，在析构时显式释放跨线程组件
- 或考虑将所有组件集中到同一线程以简化生命周期管理

---

## 4. 生命周期管理的漏洞

### 4.1 ConnectObserve 与 Subscribe 的时序依赖

**问题**: 框架要求"必须先 ConnectObserve，再 Subscribe"，否则订阅信号会丢失。虽然文档提示要在 `SetupSubscriptions()` 中订阅，但没有编译器或运行时强制保护。构造函数中直接调用 Subscribe 的模块会静默失败。

**证据**: 
- `Observe.h:41`: `SetupSubscriptions()` 被设计为虚函数但无强制约束
- 过去 `PidPressureModule` 的构造函数中就 Subscribe 过（已在测试中发现并修复）
- `AppContext::ConnectObserve` 两步走：先连接 Mediator，再在 Observer 线程上调用 `SetupSubscriptions()`

**建议**:
- 在 `Observe` 中增加一个 `m_connected` 标志，`Subscribe()` 内部检测未连接时输出警告或断言
- 或者将 `Subscribe` 的调用在内部排入队列，待 ConnectObserve 后再处理

### 4.2 Bootstrap 与 MainWindow 的生命周期耦合

**问题**: `MainWindow` 构造函数中调用 `Bootstrap::InstallAll`，而 Bootstrap 又通过 `new UserModel(&ctx)` 等创建全局对象。MainWindow 的多次创建/析构会导致重复安装被幂等拦截，但全局静态对象 (`g_core`) 的生命周期比 MainWindow 更长。

**证据**: 
- `Bootstrap.cpp:15-16`: 全局静态变量 `g_core` 和 `g_installed`
- `MainWindow.cpp:26`: 构造中调用 InstallAll

**建议**:
- 考虑将 Bootstrap 的调用移至 `main.cpp` 中 `QApplication` 构造之后、`MainWindow` 构造之前
- 或明确 MainWindow 对 Bootstrap 的所有权，并设计清晰的 shutdown 流程

### 4.3 Logger 单例的线程安全问题

**问题**: `Logger` 使用函数静态局部变量实现单例 (`static Logger inst;`)。这是 C++11 线程安全的。但 `ActorObserve` 构造函数将 `Observe` 的 parent 设为 nullptr（`ActorObserve.cpp:8`）。Logger 被单例化后从未手动 `ConnectObserve` 到 Mediator，而是在 `Bootstrap` 中才调用 `ctx.ConnectObserve(Logger::instance())`。

**证据**:
- `app/log/Logger.h:26-29`: 静态局部变量单例
- `app/Bootstrap.cpp:64`: 才 ConnectObserve
- 如果在 Bootstrap 之前调用 `LOG_INFO(...)`，日志会发布但没有订阅者接收

**建议**:
- 考虑让 Logger 在首次构造时就自动 ConnectObserve
- 或在单例内部持有 AppContext 引用并自动注册

---

## 5. MVVM 分层违规与职责模糊

### 5.1 ViewModel 直接使用 QRandomGenerator"模拟"Model 的行为

**问题**: `UserViewModel` 和 `SensorViewModel` 在 `onClicked` 和 `ObserveData` 中直接使用 `QRandomGenerator` 生成数据并 Publish。这违反了 MVVM 模式中"ViewModel 不产生数据，只转换和分发数据"的原则。ViewModel 在扮演 Model 的角色。

**证据**:
- `UserViewModel.cpp:20`: `int score = QRandomGenerator::global()->bounded(0, 500);`
- `UserViewModel.cpp:132`: 同样的在 ObserveData 中随机生成分数
- `SensorViewModel.cpp:18`: 类似地生成随机温度
- `SensorViewModel.cpp:72`: ObserveData 中再次随机生成

**后果**: 在真实应用中，这些随机逻辑应属于 Model 层。ViewModel 不应该知道如何"生成"数据，只应知道如何"展示"和"请求"数据。

**建议**: 
- 将随机生成逻辑移到 Model 层（UserModel/SensorModel）
- ViewModel 只负责发出发布请求（Publish command tag）
- Model 监听到命令后生成数据再发布 state tag

### 5.2 ViewModel 自己订阅自己发布的内容

**问题**: ViewModel 的 Publish 和 Subscribe 路径存在环回。例如 `UserViewModel` 在 `onClicked` 中 Publish `TAG_USER_SCORE`，又在 `SetupSubscriptions` 中 Subscribe 同一 tag，然后在 `ObserveData` 中再更新 UI。这意味着 ViewModel 发出的消息经过 Mediator 后又被自己接收。

**证据**: 
- `UserViewModel.cpp:20`: `Publish(TAG_USER_SCORE, score);`
- `UserViewModel.cpp:93`: `Subscribe(TAG_USER_SCORE, ...)`
- `UserViewModel.cpp:109-112`: 在 ObserveData 中处理该 tag

**后果**: 
- 增加无意义的消息流量
- 如果处理不慎可能导致无限循环（当前因值相同不会，但架构不清晰）

**建议**:
- ViewModel 不应该订阅自己发布的内容
- 直接更新本地属性并 emit signal 即可
- 订阅 user/score 应该属于关心此数据的其他组件（如 UserModel 或其他 ViewModel）

### 5.3 ObserveData 中大量 if/else 链

**问题**: `UserViewModel::ObserveData` 和 `SensorViewModel::ObserveData` 包含长长的 if/else 链（每个 tag 一个分支）。这种模式在 3 个分支时尚可容忍，扩展到 20+ tag 时将不可维护。

**证据**:
- `UserViewModel.cpp:107-176`: 约 70 行的 if/else 链
- `SensorViewModel.cpp:60-89`: 类似的模式

**建议**:
- 使用 tag->handler 映射表（std::map/QMap<QString, HandlerFunc>）
- 或在 `BaseViewModel` 中提供 dispatch 基础设施
- 长期考虑采用状态机模式（当前已在规划中的 state machine spec）

### 5.4 Model 层基类不统一

**问题**: `UserModel` 继承 `BaseModel`（后者继承 ActorObserve + IModel），而 `SensorModel` 直接继承 `ActorObserve`。同一个应用中有两种模型基类。

**证据**:
- `model/UserModel.h:13`: `class UserModel : public BaseModel`
- `model/SensorModel.h:10`: `class SensorModel : public ActorObserve`

**建议**: 统一使用 `BaseModel` 作为所有业务模型的基类，或者明确区分"有 IModel 接口需求的模型"和"不需要 IModel 的轻量观察者"。

### 5.5 SensorModel 几乎为空

**问题**: `SensorModel` 的 `.h` 和 `.cpp` 加起来不到 10 行有效代码，`ObserveData` 的实现是空的。它在框架中作为一个存在但无功能的组件。

**证据**: 
- `model/SensorModel.h:17-24`: ObserveData 只有空壳
- `model/SensorModel.cpp`: 仅包含一个 include

**建议**: 
- 移除该桩文件，或实现其实际功能
- 或明确声明为桩/示例

### 5.6 TraceViewer 绕过 Mediator 直接访问 SQLite

**问题**: `TraceViewer` 直接打开 LogModel 的 SQLite 数据库文件（`run_trace.db`）进行读取，绕过了整个 Mediator 消息总线。且使用 500ms 定时轮询（`QTimer`）而不是订阅机制。

**证据**:
- `view/TraceViewer.cpp:27`: `m_timer->start(500);`
- `view/TraceViewer.cpp:17`: 直接 `m_model->setTable("trace");`
- `MainWindow.cpp:128`: `new TraceViewer("run_trace.db", nullptr)`

**后果**:
- 与框架的消息驱动架构矛盾
- 500ms 轮询的效率远低于事件驱动
- 硬编码数据库文件名 `run_trace.db`，与服务端 LogModel 的 `logs.db` 不一致

**建议**:
- TraceViewer 应通过订阅相关的 Topic（如 `trace/data`）接收数据
- 或通过 LogModel 提供的接口访问
- 消除数据库文件的硬编码与路径不一致

---

## 6. Modbus 模块的设计问题

### 6.1 ModbusMasterModel 不是 Observe，无法接收 Mediator 消息

**问题**: `ModbusMasterModel` 直接继承 QObject 而非 Observe/ActorObserve。因此它无法通过 Mediator 订阅或发布消息。虽然 `ModbusModuleBase` 的子类（如 PidPressureModule）继承了 ActorObserve 可以发布 state、订阅 cmd，但 Master 本身不在消息总线上。

**后果**:
- 连接状态变更（连接/断开/错误）无法通过 Mediator 广播
- 其他组件无法订阅 Master 的连接状态
- 整个 Modbus 系统与主框架的消息总线之间存在缝隙

**建议**:
- 将 ModbusMasterModel 改为继承 ActorObserve，使其能够发布连接状态
- 或至少提供一个 Observe 子类来中继 Modbus 状态

### 6.2 ModbusMasterModel 缺少连接状态机和错误处理

**问题**: `startTcp` 调用 `connectDevice()` 后不检查连接是否成功。没有连接状态机（Disconnected / Connecting / Connected / Error），也没有自动重连机制。`poll()` 在连接断开时仍会发送请求。

**证据**: 
- `ModbusMasterModel.cpp:56`: `m_client->connectDevice()` 无返回值检查
- `ModbusMasterModel.cpp:84-134`: poll 中不检查连接状态

**建议**: 
- 引入连接状态机
- 连接失败时发布错误 Topic
- 增加自动重连机制（指数退避）
- 轮询时先检查 `m_client->state()`

### 6.3 Modbus 的 reply 连接可能形成泄漏和反复连接

**问题**: `ModbusMasterModel::poll()` 中每次发送读请求都新 `connect` 一次 `QModbusReply::finished`。因为每次都创建新的 `QModbusReply` 对象且使用 `reply->deleteLater()` 释放，所以不会直接泄漏。但如果 poll 模块较多（比如 100 个），每个 interval 内会创建并销毁 100 个 reply 对象和 100 个 connection。

**证据**: `ModbusMasterModel.cpp:117-132`: lambda 内 connect reply

**建议**: 
- 考虑复用 QModbusReply 对象
- 或限制并发请求数量，避免瞬间大量请求导致 PLC 过载
- 至少添加一个 `maxConcurrentRequests` 限制

### 6.4 写操作的读-改-写不是原子的

**问题**: `writeBit` 在缓存未命中时执行"先读取当前寄存器值，在回调中修改后再写入"的操作序列。在这个时间窗口内，PLC 可能已经改变了其他 bit。

**证据**: `ModbusMasterModel.cpp:196-211`

**建议**: 
- 明确文档说明读-改-写操作的非原子性风险
- 或使用 Modbus 的 mask-write 功能（如果 PLC 支持）
- 优先依赖缓存来避免读操作

---

## 7. 依赖注入与工厂模式的应用问题

### 7.1 `app/di` 工厂未被 Bootstrap 使用

**问题**: 项目中有完整的 `IModelFactory` 接口和 `ModelFactory` 实现，但 `Bootstrap` 中仍然是直接 `new` 创建对象。工厂完全未被集成到构建流程中。

**证据**:
- `Bootstrap.cpp:49-51`: 直接 `new UserModel(&ctx)`、`new SensorModel(&ctx)`、`new LogModel(nullptr, true)`
- `app/di/` 目录下的文件没有被任何 CMakeLists 引用

**建议**:
- 将工厂集成到 Bootstrap 或 AppContext 中
- 或明确移除未使用的工厂代码，减少认知负担

### 7.2 ConfigLoader 和 AppConfig 未被组件消费

**问题**: AppConfig 定义了完善的 Modbus/Logging 配置结构体，ConfigLoader 支持 JSON/INI 加载，但没有任何组件实际消费这些配置：
- LogModel 硬编码 `m_dbPath = "./logs.db"`
- Logger 内部硬编码 `m_minLevel = LogLevel::INFO`
- ModbusMasterModel 的 `startTcp` 参数在调用处硬编码
- Bootstrap 保存了 config 副本 (`g_config`) 但没有传递给任何组件

**证据**:
- `LogModel.cpp:17`: `m_dbPath = "./logs.db"`
- `Logger.h:63`: `LogLevel m_minLevel = LogLevel::INFO;`
- `Bootstrap.cpp:43`: `g_config = config;` — 仅保存，不使用

**建议**: 
- 建立配置下发链路：Bootstrap → 各组件的 initialize(config) 调用
- 或让各组件主动从 AppContext 读取配置
- 完全消费现有的 AppConfig 结构

---

## 8. 构建与依赖问题

### 8.1 Header-only 与编译单元的混淆

**问题**: `Binding.h` 中的 `BindProperty` 是 `inline` 函数但定义在头文件中。这是必要的，但 `ConfigLoader.h` 则是一个纯头文件的类（所有方法都在头文件中实现），被标记为普通的 class 而非 `inline`。

**建议**: 
- `ConfigLoader.h` 中的所有方法定义应标记为 `inline`
- 或将 ConfigLoader 拆分为 .h 和 .cpp

### 8.2 不必要的全局 include path

**问题**: `CMakeLists.txt` 的 `target_include_directories` 为 `MediatorMVAQt` 可执行文件设置了 8 个 include 路径（行 110-119），为 `MediatorCore` 设置了 9 个 include 路径（行 44-56）。这违反了"最小权限"原则。

**建议**: 
- 减少不必要的 include path
- 用更精细的 target_include_directories 替代全局目录包含

---

## 9. 测试覆盖不足

### 9.1 当前测试覆盖范围

当前只有 6 个测试用例（2 个测试套件），覆盖范围有限：

| 测试套件 | 测试用例 | 覆盖 |
|---------|---------|------|
| TopicPolicyTests | stickySubscriberReplaysValuePublishedBeforeSubscription | Mediator sticky |
| TopicPolicyTests | unsubscribeRemovesAllTypeIndexedSubscriptionsForTag | 退订 |
| TopicPolicyTests | valueChangedPolicySkipsDuplicateValuesAfterInitialNotification | ValueChangedPolicy |
| ModbusModuleTests | pidPressureModuleRegistersCommandSubscriptionsInSetupSubscriptions | 订阅注册 |
| ModbusModuleTests | writeFloatBeforeStartTcpDoesNotCrash | 空指针防护 |
| ModbusModuleTests | writeBitBeforeStartTcpDoesNotCrash | 空指针防护 |

**缺失的关键测试**:
- ActorObserve 跨线程投递的测试
- AppContext::ConnectObserve 的时序测试
- Topic::HasSubscriber 和空 Topic 清理的测试
- OnUnsubscribe 后 Topic 状态是否正确的测试
- 并发场景下的 Mediator 线程安全测试
- 生命周期测试（observer 析构后自动清理）
- 状态机架构的测试（如果状态机已经实现）

**建议**:
- 按功能模块建立测试分类
- 对核心消息链路添加线程安全的并发测试

---

## 10. 代码质量与可维护性问题

### 10.1 Magic Number 和硬编码

**问题**: 散布在各处的字面量：

| 位置 | 硬编码值 | 问题 |
|------|---------|------|
| `LogModel.cpp:17` | `"./logs.db"` | 数据库路径硬编码 |
| `ModbusMasterModel.cpp:63` | `m_pollTimer.start(200)` | 轮询间隔硬编码 |
| `LogModel.cpp:226` | `LIMIT 100` | 查询条数硬编码 |
| `TraceViewer.cpp:27` | `m_timer->start(500)` | 刷新间隔硬编码 |
| `TraceViewer.cpp:17` | `setTable("trace")` | 表名硬编码 |
| `MainWindow.cpp:128` | `"run_trace.db"` | 与 LogModel 的 `logs.db` 不一致 |

**建议**: 这些都应通过 AppConfig 或组件构造函数参数注入。

### 10.2 日志级别不一致

**问题**: 
- `Logger.h` 中的枚举是 `Debug, INFO, WARN, ERROR, FATAL`
- `AppConfig.h` 中 `minLevel` 的默认值是字符串 `"Info"`（带了引号）
- 两者类型不匹配，无法直接比较或赋值

**建议**: 统一使用 `LogLevel` 枚举类型。

### 10.3 日志条目时间戳的格式不统一

**问题**: `Logger::emitLog` 中使用 `"yyyy-MM-dd HH:mm:ss"` 格式，但 LogModel 的 SQLite 插入语句使用 `datetime('now','localtime')` SQL 函数生成时间戳（行 119）。两套时间戳格式可能混用。

**证据**: `Logger.cpp:45` vs `LogModel.cpp:119`

**建议**: 统一时间戳生成策略，建议由 Logger 生成时间戳并通过 LogEntry 传递，LogModel 不应重新生成。

### 10.4 注释与代码不一致

**问题**: 多处注释与实际代码操作不符或存在过时注释。框架 README 经过上次整理虽已更新，但一些代码内注释仍存在过时描述。

**建议**: 在跟进功能开发时同步清理代码内注释。

### 10.5 Tags.h 使用宏定义而非常量

**问题**: `app/Tags.h` 中所有 tag 使用 `#define` 宏，而非 `constexpr` 或 `const QString`。

**证据**: 
```cpp
#define TAG_USER_SCORE "user/score"
```

**建议**: 使用 `constexpr const char*` 或 `const QString`，以获得更好的类型安全。

---

## 11. 优化方向汇总（按优先级）

### P0 — 安全问题（可能导致 crash 或数据不一致）

| # | 问题 | 影响 |
|---|------|------|
| 1 | ActorObserve 析构时可能产生 dangling lambda | 跨线程消息可能导致 use-after-free |
| 2 | Modbus 读-改-写操作非原子 | 多线程修改同一寄存器可能丢失数据 |
| 3 | Topic 快照+QPointer 策略下 observer 销毁后的回调 | 无效的消息投递 |
| 4 | AppContext 关闭线程的超时后无限 wait | 主线程可能永久阻塞 |

### P1 — 架构缺陷（需要重构或重新设计）

| # | 问题 | 方向 |
|---|------|------|
| 1 | core 依赖 app (Tags.h) | 移入 core/ 或注入方式解耦 |
| 2 | Topic 双索引 (typeName+tag) 策略 | 简化，消除退订不精确问题 |
| 3 | ViewModel 自己发布又订阅自己 | 消除环回消息路径 |
| 4 | ViewModel 生成数据 (QRandomGenerator) | 将数据生成移到 Model 层 |
| 5 | 两套缓存状态 (Mediator cache + Topic m_lastValue) | 合并为一套 |
| 6 | ModbusMasterModel 不是 Observe | 改为 ActorObserve，接入消息总线 |
| 7 | 框架核心与 UI 库耦合 | 拆分 MediatorCore |

### P2 — 设计一致性（需对齐）

| # | 问题 |
|---|------|
| 1 | `handleData` vs `ObserveData` 两套命名 |
| 2 | `UserModel` 继承 `BaseModel` vs `SensorModel` 继承 `ActorObserve` |
| 3 | Tags 使用 `#define` 宏而非 `constexpr` |
| 4 | `ConfigLoader.h` 纯头文件资源未标记 `inline` |
| 5 | 日志级别 `LogLevel` 枚举 vs 字符串 "Info" |

### P3 — 缺失功能（可降级为后续需求）

| # | 问题 |
|---|------|
| 1 | Mediator 无错误处理/背压/超时机制 |
| 2 | Modbus 无连接状态机/自动重连 |
| 3 | ConfigLoader 和 AppConfig 未被消费 |
| 4 | IModelFactory/ModelFactory 未被使用 |
| 5 | TraceViewer 使用轮询而非订阅 |
| 6 | 测试覆盖不完整（缺线程安全/生命周期/并发测试） |
| 7 | 各组件配置硬编码（路径、超时、数量限制等） |

---

## 总结

MediatorMVAQt 框架的总体架构思想清晰——以 Mediator 为中心的消息总线、Actor 模式的线程隔离、Policy 驱动的消息过滤——这些设计都是合理的。框架在概念层面正确地将"消息通信"、"业务逻辑"和"UI 展示"进行了分层。

当前最主要的改进方向是：

1. **核心框架的纯净度**：核心库不应依赖 app 层的 Tags.h 和 Qt Widgets/Sql
2. **生命周期安全**：跨线程对象的析构和清理策略需要加固
3. **MVVM 分层纪律**：ViewModel 不应生成数据或订阅自己的发布
4. **Topic 索引策略**：typeName+tag 双索引增加了复杂性且带来退订不精确问题
5. **配置下发链路**：现有的 AppConfig/ConfigLoader/DI 工厂需要真正接入使用

优先解决 P0 安全问题和 P1 架构缺陷，P2/P3 可以根据项目节奏分期推进。建议将重构与功能开发交替进行，避免积压过多技术债务。
