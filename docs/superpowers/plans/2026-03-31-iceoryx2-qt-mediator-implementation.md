# iceoryx2 Qt Mediator Integration Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 在尽量保持现有 `Observe / Topic / Mediator / Policy / ActorObserve` 用法不变的前提下，为 `MediatorMVAQt` 建立可测试的 transport 抽象，并落地首版 `iceoryx2` 跨进程 `publish-subscribe` 通路。

**Architecture:** 先用测试锁住现有本地 `publish/subscribe` 行为，再把 `Mediator -> Topic -> Observe` 重构成“控制面 + transport backend”两层。`TopicRegistry` 负责 `tag -> typed message / backend / QoS` 绑定，`Topic` 保留 sticky、policy、observer 语义，`Iceoryx2TransportBackend` 只负责跨进程样本传输与回流。

**Tech Stack:** Qt 5.15, C++17, CMake, Qt Test, optional local `iceoryx2-cxx` upstream at `.cache/iceoryx2-upstream`

---

## 文件结构

### 现有文件修改

- Modify: `CMakeLists.txt`
  - 增加测试开关、`enable_testing()`、可选 `iceoryx2` 构建开关。
- Modify: `core/CMakeLists.txt`
  - 把新目录和新源文件加入 `MediatorCore`，并为 `iceoryx2` 可选链接预留入口。
- Modify: `core/mediator/Mediator.h`
  - 注入 `TopicRegistry` 和 backend factory 所需依赖，去掉当前按 `typeName/tag` 双层 map 的实现细节泄漏。
- Modify: `core/mediator/Mediator.cpp`
  - 改成按 descriptor 路由、按 backend 创建 `Topic` 运行时对象。
- Modify: `core/mediator/Topic.h`
  - 拆出控制面职责，增加 transport 回流入口。
- Modify: `core/mediator/Topic.cpp`
  - 保留 sticky/policy/observer 分发，改成通过 backend 发布并处理 transport 回流。
- Modify: `app/AppContext.h`
  - 增加 `TopicRegistry`、`Iceoryx2NodeManager`、transport bootstrap 持有关系。
- Modify: `app/AppContext.cpp`
  - 初始化 registry、optional `iceoryx2` node manager，并在退出时统一释放。
- Modify: `app/Bootstrap.cpp`
  - 从“仅创建对象”扩展为“对象创建 + topic 注册 + transport 装配”。
- Modify: `app/Tags.h`
  - 如有必要补齐首个 typed topic 试点所需的稳定 tag 常量。
- Modify: `model/SensorModel.h`
  - 把 `sensor/*` 试点 topic 的 payload 改为显式 typed message 包装。
- Modify: `model/SensorModel.cpp`
  - 实现 typed publish 或 typed-to-variant 适配后的 publish 路径。

### 新增框架文件

- Create: `core/topic/TopicDescriptor.h`
  - 定义 `tag`、backend kind、typed message id、QoS、fallback 策略。
- Create: `core/topic/TopicRegistry.h`
  - 声明注册/查询 API。
- Create: `core/topic/TopicRegistry.cpp`
  - 实现 descriptor 注册、重复校验、默认本地 descriptor 解析。
- Create: `core/message/TopicTypeTraits.h`
  - 声明哪些消息允许跨进程、是否零拷贝友好。
- Create: `core/message/VariantAdapter.h`
  - 统一 `QVariant <-> typed message` 适配接口。
- Create: `core/transport/TransportStatus.h`
  - 统一 transport 成功、不可用、类型错误、队列满等状态。
- Create: `core/transport/ITransportBackend.h`
  - 声明 publish、attach、detach、status 查询等接口。
- Create: `core/transport/LocalTransportBackend.h`
  - 本地 loopback backend，保证所有数据仍回流到 `Topic` 控制面。
- Create: `core/transport/LocalTransportBackend.cpp`
  - 实现本地 loopback 行为。
- Create: `core/transport/TransportBackendFactory.h`
  - 根据 descriptor 决定创建本地 backend 还是 `iceoryx2` backend。
- Create: `core/transport/TransportBackendFactory.cpp`
  - 实现 backend 构造与依赖装配。
- Create: `core/transport/iceoryx2/Iceoryx2NodeManager.h`
  - 管理进程级 `Node` 生命周期。
- Create: `core/transport/iceoryx2/Iceoryx2NodeManager.cpp`
  - 实现 node 初始化、关闭、重连。
- Create: `core/transport/iceoryx2/Iceoryx2ServiceRegistry.h`
  - 按 topic 缓存 service / publisher / subscriber。
- Create: `core/transport/iceoryx2/Iceoryx2ServiceRegistry.cpp`
  - 实现 service 创建、查询、释放。
- Create: `core/transport/iceoryx2/Iceoryx2TransportBackend.h`
  - 声明 `iceoryx2` publish/subscribe backend。
- Create: `core/transport/iceoryx2/Iceoryx2TransportBackend.cpp`
  - 实现 sample loan/send、subscriber receive/release、transport 回流。

### 新增应用层文件

- Create: `app/TopicRegistration.h`
  - 声明应用层 topic 注册入口。
- Create: `app/TopicRegistration.cpp`
  - 注册默认本地 topic 和首个 `sensor/*` typed topic descriptor。
- Create: `app/messages/SensorSample.h`
  - 首个 typed topic 试点消息结构体。

### 新增测试文件

- Create: `tests/CMakeLists.txt`
  - 统一测试构建入口。
- Create: `tests/support/TestObserve.h`
  - 轻量测试 observer，记录接收顺序和值。
- Create: `tests/support/TestMessages.h`
  - 测试用 typed message / `Q_DECLARE_METATYPE`。
- Create: `tests/core/mediator/MediatorSmokeTests.cpp`
  - 锁定当前 publish/subscribe 基本行为。
- Create: `tests/core/mediator/TopicRoutingTests.cpp`
  - 锁定 sticky、policy、transport 回流后本地分发行为。
- Create: `tests/core/topic/TopicRegistryTests.cpp`
  - 覆盖 descriptor 注册、重复 tag、防错策略。
- Create: `tests/core/transport/LocalTransportBackendTests.cpp`
  - 验证本地 backend loopback 到 `Topic` 控制面。
- Create: `tests/core/message/VariantAdapterTests.cpp`
  - 验证 typed message 和 `QVariant` 转换。
- Create: `tests/core/transport/iceoryx2/Iceoryx2TransportBackendTests.cpp`
  - 覆盖 backend 构造、disabled 路径、enabled smoke path。
- Create: `tests/app/AppContextTransportTests.cpp`
  - 验证 registry/node manager/bootstrap 装配。

### 构建辅助文件

- Create: `cmake/Iceoryx2Config.cmake`
  - 封装本地 `.cache/iceoryx2-upstream` 或系统安装 `iceoryx2` 的查找逻辑。

## 任务拆解

### Task 1: 建立测试骨架并锁定现有本地消息链

**Files:**
- Modify: `CMakeLists.txt`
- Modify: `core/CMakeLists.txt`
- Create: `tests/CMakeLists.txt`
- Create: `tests/support/TestObserve.h`
- Create: `tests/core/mediator/MediatorSmokeTests.cpp`

- [ ] **Step 1: 写最小 smoke test，锁定当前基础行为**

```cpp
void publish_reaches_subscriber()
{
    Mediator mediator;
    TestObserve publisher;
    TestObserve subscriber;

    mediator.ConnectObserve(&publisher);
    mediator.ConnectObserve(&subscriber);

    subscriber.Subscribe("smoke/topic", QVariant(0), std::make_shared<AlwaysPolicy>());
    publisher.Publish("smoke/topic", QVariant(42));

    QTRY_COMPARE(subscriber.received().size(), 1);
    QCOMPARE(subscriber.received().front().value, QVariant(42));
}
```

- [ ] **Step 2: 运行测试，确认当前仓库还没有测试入口**

Run: `cmake --build build --config Debug --target MediatorSmokeTests`
Expected: FAIL with target not found or test target missing

- [ ] **Step 3: 增加测试 CMake 骨架和测试辅助类型**

```cmake
option(MEDIATOR_BUILD_TESTS "Build MediatorMVAQt tests" ON)

if (MEDIATOR_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
```

```cmake
add_executable(MediatorSmokeTests
    support/TestObserve.h
    core/mediator/MediatorSmokeTests.cpp
)
target_link_libraries(MediatorSmokeTests PRIVATE MediatorCore Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME MediatorSmokeTests COMMAND MediatorSmokeTests)
```

- [ ] **Step 4: 运行 smoke test，确认绿灯**

Run: `ctest --test-dir build -C Debug -R '^MediatorSmokeTests$' --output-on-failure`
Expected: PASS, `1/1 Test #... MediatorSmokeTests ... Passed`

- [ ] **Step 5: 提交**

```bash
git add CMakeLists.txt core/CMakeLists.txt tests/CMakeLists.txt tests/support/TestObserve.h tests/core/mediator/MediatorSmokeTests.cpp
git commit -m "test: add mediator smoke test harness"
```

### Task 2: 引入 TopicDescriptor 和 TopicRegistry

**Files:**
- Create: `core/topic/TopicDescriptor.h`
- Create: `core/topic/TopicRegistry.h`
- Create: `core/topic/TopicRegistry.cpp`
- Create: `tests/core/topic/TopicRegistryTests.cpp`
- Modify: `core/CMakeLists.txt`

- [ ] **Step 1: 写 registry 红灯测试**

```cpp
void duplicate_tag_registration_is_rejected()
{
    TopicRegistry registry;
    registry.registerTopic(makeLocalDescriptor("sensor/temperature"));

    const auto result = registry.registerTopic(makeLocalDescriptor("sensor/temperature"));
    QCOMPARE(result, TopicRegistry::Result::DuplicateTag);
}
```

- [ ] **Step 2: 运行定向测试，确认因缺少类型而失败**

Run: `cmake --build build --config Debug --target TopicRegistryTests`
Expected: FAIL with missing `TopicRegistry` / `TopicDescriptor`

- [ ] **Step 3: 实现 descriptor 和 registry 的最小闭环**

```cpp
enum class BackendKind { Local, Iceoryx2 };

struct TopicDescriptor {
    QString tag;
    BackendKind backend{BackendKind::Local};
    QByteArray typeId;
    bool crossProcess{false};
    bool allowLocalFallback{false};
};
```

```cpp
class TopicRegistry {
public:
    enum class Result { Ok, DuplicateTag, InvalidDescriptor };
    Result registerTopic(const TopicDescriptor& descriptor);
    std::optional<TopicDescriptor> find(const QString& tag) const;
};
```

- [ ] **Step 4: 运行定向测试，确认 registry 通过**

Run: `ctest --test-dir build -C Debug -R '^TopicRegistryTests$' --output-on-failure`
Expected: PASS, duplicate / lookup / invalid descriptor cases all green

- [ ] **Step 5: 提交**

```bash
git add core/CMakeLists.txt core/topic/TopicDescriptor.h core/topic/TopicRegistry.h core/topic/TopicRegistry.cpp tests/core/topic/TopicRegistryTests.cpp
git commit -m "feat: add topic descriptor registry"
```

### Task 3: 建立 transport 抽象和本地 loopback backend

**Files:**
- Create: `core/transport/TransportStatus.h`
- Create: `core/transport/ITransportBackend.h`
- Create: `core/transport/LocalTransportBackend.h`
- Create: `core/transport/LocalTransportBackend.cpp`
- Create: `tests/core/transport/LocalTransportBackendTests.cpp`
- Modify: `core/CMakeLists.txt`

- [ ] **Step 1: 写 backend loopback 红灯测试**

```cpp
void local_backend_loops_sample_back_to_topic_callback()
{
    QVariant delivered;
    LocalTransportBackend backend([&](const QString& tag, const QVariant& value) {
        delivered = value;
    });

    const auto status = backend.publish("sensor/temperature", QVariant(36.5));

    QCOMPARE(status.code, TransportStatusCode::Ok);
    QCOMPARE(delivered, QVariant(36.5));
}
```

- [ ] **Step 2: 运行测试，确认缺少 backend 类型**

Run: `cmake --build build --config Debug --target LocalTransportBackendTests`
Expected: FAIL with missing `LocalTransportBackend` / `TransportStatus`

- [ ] **Step 3: 实现 transport 状态和本地 backend**

```cpp
enum class TransportStatusCode {
    Ok,
    Unavailable,
    InvalidPayload,
    QueueFull,
    InternalError
};
```

```cpp
class ITransportBackend {
public:
    using DeliveryFn = std::function<void(const QString&, const QVariant&)>;
    virtual ~ITransportBackend() = default;
    virtual TransportStatus publish(const QString& tag, const QVariant& value) = 0;
};
```

- [ ] **Step 4: 运行定向测试，确认本地 backend 通过**

Run: `ctest --test-dir build -C Debug -R '^LocalTransportBackendTests$' --output-on-failure`
Expected: PASS, publish 后立即回流到 callback

- [ ] **Step 5: 提交**

```bash
git add core/CMakeLists.txt core/transport/TransportStatus.h core/transport/ITransportBackend.h core/transport/LocalTransportBackend.h core/transport/LocalTransportBackend.cpp tests/core/transport/LocalTransportBackendTests.cpp
git commit -m "feat: add local transport backend"
```

### Task 4: 重构 Topic 为“控制面 + transport 回流入口”

**Files:**
- Modify: `core/mediator/Topic.h`
- Modify: `core/mediator/Topic.cpp`
- Create: `tests/core/mediator/TopicRoutingTests.cpp`

- [ ] **Step 1: 写 Topic 红灯测试，覆盖 sticky、value-changed 和 transport 回流**

```cpp
void sticky_subscriber_replays_last_transport_value()
{
    Topic topic("sensor/temperature", std::make_unique<LocalTransportBackend>(...));
    TestObserve observer;

    topic.publishLocal(QVariant(10));
    topic.addSubscriber(&observer, std::make_shared<AlwaysPolicy>(true));

    QTRY_COMPARE(observer.received().size(), 1);
    QCOMPARE(observer.received().front().value, QVariant(10));
}
```

```cpp
void duplicate_value_is_filtered_after_transport_loopback()
{
    Topic topic("sensor/temperature", std::make_unique<LocalTransportBackend>(...));
    TestObserve observer;

    topic.addSubscriber(&observer, std::make_shared<ValueChangedPolicy>());
    topic.publishLocal(QVariant(10));
    topic.publishLocal(QVariant(10));

    QTRY_COMPARE(observer.received().size(), 1);
}
```

- [ ] **Step 2: 运行测试，确认 `Topic` 还没有 transport 入口**

Run: `cmake --build build --config Debug --target TopicRoutingTests`
Expected: FAIL with missing `publishLocal` / transport callback seam

- [ ] **Step 3: 最小重构 `Topic`**

```cpp
class Topic : public QObject {
public:
    void publishLocal(const QVariant& value);
    void onTransportSample(const QString& tag, const QVariant& value);
private:
    void deliverToSubscribers(const QVariant& oldValue, const QVariant& newValue, bool hadLast);
};
```

实现要求：
- `publishLocal()` 只负责把样本交给 backend
- `onTransportSample()` 统一更新 sticky cache 和 observer 分发
- policy 只在本地 observer 分发阶段执行

- [ ] **Step 4: 运行定向测试，确认 Topic 新语义保持稳定**

Run: `ctest --test-dir build -C Debug -R '^TopicRoutingTests$' --output-on-failure`
Expected: PASS, sticky/value-changed/observer cleanup 全部通过

- [ ] **Step 5: 提交**

```bash
git add core/mediator/Topic.h core/mediator/Topic.cpp tests/core/mediator/TopicRoutingTests.cpp
git commit -m "refactor: split topic control plane from transport"
```

### Task 5: 重构 Mediator 为 descriptor 驱动路由

**Files:**
- Modify: `core/mediator/Mediator.h`
- Modify: `core/mediator/Mediator.cpp`
- Create: `core/transport/TransportBackendFactory.h`
- Create: `core/transport/TransportBackendFactory.cpp`
- Create: `tests/core/mediator/MediatorRoutingTests.cpp`
- Modify: `core/CMakeLists.txt`

- [ ] **Step 1: 写 Mediator 红灯测试，锁定“按 tag 查 descriptor”**

```cpp
void mediator_uses_descriptor_backend_instead_of_value_type_map()
{
    TopicRegistry registry;
    registry.registerTopic(makeLocalDescriptor("sensor/temperature"));
    Mediator mediator(&registry, /*factory=*/...);

    TestObserve publisher;
    TestObserve subscriber;
    mediator.ConnectObserve(&publisher);
    mediator.ConnectObserve(&subscriber);

    subscriber.Subscribe("sensor/temperature", QVariant(), std::make_shared<AlwaysPolicy>());
    publisher.Publish("sensor/temperature", QVariant(12));

    QTRY_COMPARE(subscriber.received().size(), 1);
}
```

- [ ] **Step 2: 运行测试，确认 `Mediator` 构造和路由接口还未切换**

Run: `cmake --build build --config Debug --target MediatorRoutingTests`
Expected: FAIL with missing `Mediator(TopicRegistry*, ...)` or missing backend factory

- [ ] **Step 3: 实现最小 descriptor 驱动路由**

```cpp
class Mediator : public QObject {
public:
    explicit Mediator(TopicRegistry* registry,
                      TransportBackendFactory* backendFactory,
                      QObject* parent = nullptr);
};
```

实现要求：
- 去掉当前按 `value.typeName()` 建 `m_topics[type][tag]` 的主逻辑
- 改成按 `tag` 查 descriptor
- 若未注册，创建默认本地 descriptor
- `Topic` 构造时注入对应 backend

- [ ] **Step 4: 运行定向测试，确认 Mediator 路由通过**

Run: `ctest --test-dir build -C Debug -R '^MediatorRoutingTests$' --output-on-failure`
Expected: PASS, 默认本地 topic 和显式 descriptor topic 都能工作

- [ ] **Step 5: 提交**

```bash
git add core/CMakeLists.txt core/mediator/Mediator.h core/mediator/Mediator.cpp core/transport/TransportBackendFactory.h core/transport/TransportBackendFactory.cpp tests/core/mediator/MediatorRoutingTests.cpp
git commit -m "refactor: route mediator by topic descriptors"
```

### Task 6: 建立 typed message 边界和 `sensor/*` 试点

**Files:**
- Create: `core/message/TopicTypeTraits.h`
- Create: `core/message/VariantAdapter.h`
- Create: `app/messages/SensorSample.h`
- Create: `app/TopicRegistration.h`
- Create: `app/TopicRegistration.cpp`
- Create: `tests/core/message/VariantAdapterTests.cpp`
- Modify: `app/Bootstrap.cpp`
- Modify: `model/SensorModel.h`
- Modify: `model/SensorModel.cpp`

- [ ] **Step 1: 写 typed message 红灯测试**

```cpp
void sensor_sample_round_trips_through_variant_adapter()
{
    SensorSample sample{36.5, 123456u};
    auto variant = SensorSampleAdapter::toVariant(sample);
    auto result = SensorSampleAdapter::fromVariant(variant);

    QVERIFY(result.has_value());
    QCOMPARE(result->temperature, 36.5);
}
```

```cpp
void mismatched_variant_is_rejected()
{
    auto result = SensorSampleAdapter::fromVariant(QVariant(QString("bad")));
    QVERIFY(!result.has_value());
}
```

- [ ] **Step 2: 运行测试，确认 adapter 和 typed message 还不存在**

Run: `cmake --build build --config Debug --target VariantAdapterTests`
Expected: FAIL with missing `SensorSample` / `VariantAdapter`

- [ ] **Step 3: 实现 traits、adapter 和应用层注册**

```cpp
struct SensorSample {
    double temperature{0.0};
    quint64 monotonicTimestamp{0};
};
Q_DECLARE_METATYPE(SensorSample)
```

```cpp
template<typename T>
struct TopicTypeTraits {
    static constexpr bool kCrossProcessCapable = false;
};

template<>
struct TopicTypeTraits<SensorSample> {
    static constexpr bool kCrossProcessCapable = true;
};
```

实现要求：
- `app/TopicRegistration.cpp` 中显式注册 `TAG_SENSOR_TEMPERATURE`
- descriptor 指定 backend 为 `Iceoryx2`，并允许配置化 fallback
- `SensorModel` 发布 `QVariant::fromValue(SensorSample{...})`

- [ ] **Step 4: 运行定向测试，确认 typed message 边界稳定**

Run: `ctest --test-dir build -C Debug -R '^VariantAdapterTests$' --output-on-failure`
Expected: PASS, 合法 `SensorSample` 转换通过，非法类型被拒绝

- [ ] **Step 5: 提交**

```bash
git add core/message/TopicTypeTraits.h core/message/VariantAdapter.h app/messages/SensorSample.h app/TopicRegistration.h app/TopicRegistration.cpp app/Bootstrap.cpp model/SensorModel.h model/SensorModel.cpp tests/core/message/VariantAdapterTests.cpp
git commit -m "feat: add typed sensor topic registration"
```

### Task 7: 接入可选 `iceoryx2` 构建开关和依赖发现

**Files:**
- Modify: `CMakeLists.txt`
- Modify: `core/CMakeLists.txt`
- Create: `cmake/Iceoryx2Config.cmake`

- [ ] **Step 1: 写构建层红灯检查**

```cmake
if (MEDIATOR_ENABLE_ICEORYX2)
    message(STATUS "iceoryx2 requested")
endif()
```

目标：
- 当开关开启但找不到依赖时，配置阶段明确失败
- 当开关关闭时，框架仍能纯本地编译通过

- [ ] **Step 2: 运行 configure，确认当前还没有 `iceoryx2` 配置逻辑**

Run: `cmake -S . -B build -DMEDIATOR_ENABLE_ICEORYX2=ON -DCMAKE_PREFIX_PATH="C:/Qt/5.15.2/msvc2019"`
Expected: FAIL with missing `iceoryx2` package or missing include/link settings

- [ ] **Step 3: 增加可选配置模块**

```cmake
option(MEDIATOR_ENABLE_ICEORYX2 "Enable iceoryx2 transport backend" OFF)
set(MEDIATOR_ICEORYX2_SOURCE_DIR "${CMAKE_SOURCE_DIR}/.cache/iceoryx2-upstream" CACHE PATH "")

if (MEDIATOR_ENABLE_ICEORYX2)
    include(cmake/Iceoryx2Config.cmake)
endif()
```

`cmake/Iceoryx2Config.cmake` 要求：
- 先尝试系统安装包
- 找不到时回退到 `.cache/iceoryx2-upstream`
- 两者都找不到时 `message(FATAL_ERROR ...)`

- [ ] **Step 4: 重新 configure，确认开关行为正确**

Run: `cmake -S . -B build -DMEDIATOR_ENABLE_ICEORYX2=ON -DMEDIATOR_ICEORYX2_SOURCE_DIR="D:/3_Source Code/31_QT/MediatorMVAQt/.cache/iceoryx2-upstream" -DCMAKE_PREFIX_PATH="C:/Qt/5.15.2/msvc2019"`
Expected: PASS, configure 日志显示找到本地 upstream 或系统包

- [ ] **Step 5: 提交**

```bash
git add CMakeLists.txt core/CMakeLists.txt cmake/Iceoryx2Config.cmake
git commit -m "build: add optional iceoryx2 configuration"
```

### Task 8: 实现 `Iceoryx2NodeManager`、`ServiceRegistry` 和 backend

**Files:**
- Create: `core/transport/iceoryx2/Iceoryx2NodeManager.h`
- Create: `core/transport/iceoryx2/Iceoryx2NodeManager.cpp`
- Create: `core/transport/iceoryx2/Iceoryx2ServiceRegistry.h`
- Create: `core/transport/iceoryx2/Iceoryx2ServiceRegistry.cpp`
- Create: `core/transport/iceoryx2/Iceoryx2TransportBackend.h`
- Create: `core/transport/iceoryx2/Iceoryx2TransportBackend.cpp`
- Create: `tests/core/transport/iceoryx2/Iceoryx2TransportBackendTests.cpp`
- Modify: `core/transport/TransportBackendFactory.cpp`
- Modify: `core/CMakeLists.txt`

- [ ] **Step 1: 写 backend 红灯测试**

```cpp
void disabled_backend_reports_unavailable()
{
    Iceoryx2TransportBackend backend(/*disabled config*/);
    const auto status = backend.publish("sensor/temperature", QVariant::fromValue(SensorSample{}));
    QCOMPARE(status.code, TransportStatusCode::Unavailable);
}
```

```cpp
void enabled_backend_delivers_sample_to_loopback_subscriber()
{
    // 单进程 smoke test: publisher/subscriber 共享同一个本地 node manager
    // 验证 publish -> receive -> Topic callback
}
```

- [ ] **Step 2: 运行测试，确认 backend 尚未实现**

Run: `cmake --build build --config Debug --target Iceoryx2TransportBackendTests`
Expected: FAIL with missing `Iceoryx2TransportBackend`

- [ ] **Step 3: 实现最小可运行 backend**

```cpp
class Iceoryx2TransportBackend : public ITransportBackend {
public:
    Iceoryx2TransportBackend(const TopicDescriptor& descriptor,
                             Iceoryx2NodeManager* nodeManager,
                             Iceoryx2ServiceRegistry* serviceRegistry,
                             DeliveryFn deliveryFn);
    TransportStatus publish(const QString& tag, const QVariant& value) override;
};
```

实现要求：
- `NodeManager` 进程级单例化
- `ServiceRegistry` 按 tag 惰性创建 service / port
- `publish()` 先做 `VariantAdapter` 校验，再写入 `iceoryx2`
- subscriber 收到 sample 后调用 `deliveryFn(tag, QVariant::fromValue(sample))`
- `MEDIATOR_ENABLE_ICEORYX2=OFF` 时 backend 返回 `Unavailable`，不崩溃

- [ ] **Step 4: 运行定向测试，确认 disabled/enabled 两条路径都工作**

Run: `ctest --test-dir build -C Debug -R '^Iceoryx2TransportBackendTests$' --output-on-failure`
Expected: PASS, disabled path 明确返回 unavailable，enabled smoke path 能收到 1 条样本

- [ ] **Step 5: 提交**

```bash
git add core/CMakeLists.txt core/transport/TransportBackendFactory.cpp core/transport/iceoryx2/Iceoryx2NodeManager.h core/transport/iceoryx2/Iceoryx2NodeManager.cpp core/transport/iceoryx2/Iceoryx2ServiceRegistry.h core/transport/iceoryx2/Iceoryx2ServiceRegistry.cpp core/transport/iceoryx2/Iceoryx2TransportBackend.h core/transport/iceoryx2/Iceoryx2TransportBackend.cpp tests/core/transport/iceoryx2/Iceoryx2TransportBackendTests.cpp
git commit -m "feat: add iceoryx2 transport backend"
```

### Task 9: 连接 AppContext / Bootstrap 生命周期与 transport 状态

**Files:**
- Modify: `app/AppContext.h`
- Modify: `app/AppContext.cpp`
- Modify: `app/Bootstrap.cpp`
- Create: `tests/app/AppContextTransportTests.cpp`

- [ ] **Step 1: 写 AppContext 装配红灯测试**

```cpp
void bootstrap_registers_topics_before_models_publish()
{
    AppContext context;
    Bootstrap::InstallAll(context);

    QVERIFY(context.topicRegistry()->find(TAG_SENSOR_TEMPERATURE).has_value());
}
```

```cpp
void shutdown_releases_transport_singletons()
{
    AppContext context;
    Bootstrap::InstallAll(context);
    // 析构或显式 shutdown 后不应悬挂 node manager/service registry
}
```

- [ ] **Step 2: 运行测试，确认 AppContext 还未暴露 registry / transport 持有关系**

Run: `cmake --build build --config Debug --target AppContextTransportTests`
Expected: FAIL with missing `topicRegistry()` or missing transport bootstrap

- [ ] **Step 3: 实现生命周期装配**

```cpp
class AppContext : public QObject {
public:
    TopicRegistry* topicRegistry() const;
private:
    std::unique_ptr<TopicRegistry> m_topicRegistry;
    std::unique_ptr<Iceoryx2NodeManager> m_nodeManager;
};
```

实现要求：
- 在 `AppContext` 构造期创建 registry 和 optional node manager
- `Bootstrap::InstallAll()` 先注册 topics，再连接 models
- 退出时先停 transport，再停 mediator 线程
- transport 失败状态保存在 `TransportStatus`，不要让控制面崩溃

- [ ] **Step 4: 运行定向测试，确认装配和析构通过**

Run: `ctest --test-dir build -C Debug -R '^AppContextTransportTests$' --output-on-failure`
Expected: PASS, registry 可查到 descriptor，shutdown 无悬挂对象

- [ ] **Step 5: 提交**

```bash
git add app/AppContext.h app/AppContext.cpp app/Bootstrap.cpp tests/app/AppContextTransportTests.cpp
git commit -m "feat: wire app context transport lifecycle"
```

### Task 10: 端到端验证和文档回填

**Files:**
- Modify: `docs/CHANGELOG.md`
- Modify: `docs/superpowers/specs/2026-03-31-iceoryx2-qt-mediator-design.md`

- [ ] **Step 1: 写验证清单并补一条端到端手工验证记录**

最少验证项：
- 本地 backend 下现有 `user/*`、`sensor/*` 行为不回退
- `ValueChangedPolicy` 和 sticky 在新架构下保持原语义
- `MEDIATOR_ENABLE_ICEORYX2=OFF` 时应用正常启动
- `MEDIATOR_ENABLE_ICEORYX2=ON` 时 `sensor/temperature` 能跨 backend 回流到 `ActorObserve`

- [ ] **Step 2: 运行完整验证**

Run: `ctest --test-dir build -C Debug --output-on-failure`
Expected: PASS, 所有新增测试通过

Run: `cmake --build build --config Debug --target MediatorMVAQt`
Expected: PASS, 主程序可构建

- [ ] **Step 3: 更新设计文档和变更日志**

```markdown
- 已落地: TopicRegistry / LocalTransportBackend / optional Iceoryx2 backend
- 首版范围: publish-subscribe only
- 已知限制: 仅 `sensor/*` typed topic 试点；event/request-response/blackboard 未接入
```

- [ ] **Step 4: 复跑核心定向测试**

Run: `ctest --test-dir build -C Debug -R '^(MediatorSmokeTests|TopicRoutingTests|MediatorRoutingTests|VariantAdapterTests|Iceoryx2TransportBackendTests|AppContextTransportTests)$' --output-on-failure`
Expected: PASS, 核心控制面与数据面测试均为绿色

- [ ] **Step 5: 提交**

```bash
git add docs/CHANGELOG.md docs/superpowers/specs/2026-03-31-iceoryx2-qt-mediator-design.md
git commit -m "docs: record iceoryx2 mediator integration"
```

## 执行顺序约束

- 必须先做 Task 1，再做任何重构；没有测试保护不要修改 `Mediator`/`Topic` 主链路。
- Task 2 到 Task 5 完成前，不要开始 `iceoryx2` 依赖集成；先把纯本地 transport 抽象稳定。
- Task 6 完成前，不要让任意 `QVariant` 自动进入 `iceoryx2` backend。
- Task 8 必须在 Task 7 的构建开关稳定后开始，否则难以区分代码错误和依赖错误。
- Task 9 之前不要把 `NodeManager` 生命周期分散到 `Topic` 或 `Observe`。

## 风险点

- `iceoryx2` 是 Rust core + C/C++ bindings，构建集成复杂度高于普通 C++ 头文件库；必须把 Task 7 单独切开。
- 当前 `Mediator` 依赖 `value.typeName()` 和双层 map，重构时最容易引入 sticky/policy 回归；必须依赖 Task 1 和 Task 4 的测试。
- `ActorObserve` 的线程语义不能被 transport backend 绕开；所有远端样本都必须回流 `Topic -> Observe::OnDataReceived()`.
- 现有仓库没有测试基础，第一次建 test harness 时要避免把 UI 组件和 Qt Widgets 全量拖入所有测试目标。

## 完成定义

- 所有新增测试目标都能在 `ctest --test-dir build -C Debug --output-on-failure` 下通过。
- 关闭 `iceoryx2` 开关时，应用行为与当前版本保持兼容。
- 开启 `iceoryx2` 开关时，`sensor/temperature` 至少作为一个 typed topic 试点可用。
- `Mediator`、`Topic`、`ActorObserve` 的外部 API 没有强迫业务层重写为 `iceoryx2` 原生接口。
