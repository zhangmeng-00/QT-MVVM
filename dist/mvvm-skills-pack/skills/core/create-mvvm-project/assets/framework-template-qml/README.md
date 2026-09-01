# MediatorCore (QML 变体) — 基于 Mediator 模式的 C++/Qt 消息框架

> **本模板是 `framework-template/`（Widgets 版）的 QML 变体**，供 `create-mvvm-project` 的 `--qml` 选项（T15）使用：View 层用 **Qt Quick（QML 声明式界面）** 而非 QWidget，ViewModel 经 `qmlRegisterType` 暴露给 QML 引擎。

## 0. 与 Widgets 模板的差异清单

| 项目 | Widgets 模板 (`framework-template/`) | QML 变体 (本模板) |
| --- | --- | --- |
| 应用壳 main.cpp | `QApplication` + `QWidget::show()` | `QGuiApplication` + `QQmlApplicationEngine` + `engine.load(qrc:/main.qml)` |
| 属性绑定 | `ext/binding/`（MediatorBinding，C++ 单向绑定） | **不含** —— QML 声明式绑定取代（`viewModel.frequency = x`） |
| 日志 | `ext/logging/`（LogModel + LogListView） | **仅保留 LogModel** —— Bootstrap 装配 SQLite 持久化，日志展示走 `QmlMediatorBridge` 白名单订阅（`sys/`、`user/logging`、`user/logList`） |
| QML 桥 | 无 | **含 `ext/qml/`**：`QmlViewModelRegistration.h`（注册宏）+ `QmlMediatorBridge.h/.cpp`（QML↔Mediator 桥，白名单限制系统级 Topic） |
| CMake 组件 | `find_package(Qt5 ... Widgets Sql ...)` | `find_package(Qt5 ... Qml Quick Sql ...)`，无 Widgets |
| QML 门控 | 无 | `MEDIATOR_ENABLE_QML`（本变体默认 `ON`；OFF 时退回纯 Core 构建） |
| demo | `demo/sinewave/SineView.cpp/.h`（QWidget + QChartView） | `demo/sinewave/SineView.qml`（ChartView + LineSeries）+ QML 版 `main.cpp` |
| SineViewModel | 受保护 `onClicked/onValueChanged*`（senderId 转发） | 与 Widgets 模板一致（事件虚方法契约 + `SineViewEventIds` 单源常量）；`connectToAppContext` 由 C++ 启动器在 `engine.load()` 后执行 |

**移除项结论**：`ext/binding/` 与日志 Widgets UI 不包含在本变体；`ext/logging/` 仅保留无 UI 的 `LogModel`，应用壳仍使用 `QGuiApplication`。

## 1. 概述

MediatorCore 是一个基于 Qt5 的 **MVVM 消息通信框架库**，核心采用 **Mediator（中介者）** + **Observer（观察者）** + **Actor 模式** 实现组件间的解耦通信。QML 变体的差异仅在 **View 层**：UI 用 QML 声明式界面，ViewModel 经 QML 类型注册暴露，其余（core / app / model/modbus / tests）与 Widgets 模板一致。

### 1.1 设计目标

- **低耦合**：组件间通过 Mediator 通信，避免直接依赖
- **线程安全**：Mediator 运行在独立线程，Topic 以互斥锁 + 订阅者快照保护分发；ActorObserve 通过 Qt 事件循环把消息投递回对象所属线程
- **类型感知路由**：Topic 以 `typeName + tag` 双层索引，订阅时绑定期望的数据类型
- **可复用**：核心消息链路只依赖 `Qt5::Core`，可跨项目独立复用

---

## 2. 库结构

```
MediatorCore (Qt5::Core)
├── actor/          ActorObserve — Actor 模式线程隔离
├── mediator/       Mediator, Observe, Topic — 消息总线核心
├── policy/         ISubscriptionPolicy, AlwaysPolicy, ValueChangedPolicy
├── model/          IModel, BaseModel, LogEntry
└── viewmodel/      BaseViewModel

MediatorRuntime (Qt5::Core + MediatorCore)
└── app/
    ├── AppContext  — Mediator 线程管理、组件注册与跨线程安全移除
    └── log/Logger  — 结构化日志（单例，通过 Mediator 发布）

MediatorQml (Qt5::Qml + MediatorCore + MediatorRuntime)   ← QML 变体新增
└── ext/qml/
    ├── QmlViewModelRegistration.h — MEDIATOR_REGISTER_QML_VIEWMODEL 注册宏（header-only）
    └── QmlMediatorBridge.h/.cpp   — QML↔Mediator 消息桥（白名单限制系统级 Topic）

MediatorLogging (Qt5::Sql + MediatorCore)
└── ext/logging/LogModel — SQLite 日志持久化（无 Widgets View/Binding）

MediatorModbus (Qt5::Network + Qt5::SerialBus + MediatorCore)
└── model/modbus/   ModbusMasterModel, ModbusModuleBase, PidPressureModule, PointDef
```

> 相比 Widgets 模板：**无 MediatorBinding、无日志 Widgets UI**；保留 Bootstrap 所需的无 UI `LogModel`（见差异清单）。

---

## 3. 核心架构

```
┌──────────────────────────────────────────────────────┐
│                   Core Framework                      │
│                                                      │
│  ┌─────────┐   ┌──────────┐   ┌────────┐            │
│  │ Observe │──►│ Mediator │──►│ Topic  │──► Policy  │
│  │(观察者)  │   │ (中介者)  │   │ (主题)  │   (策略)  │
│  └─────────┘   └──────────┘   └────────┘            │
│       │                                          │
│       ▼                                          │
│  ┌──────────────┐                                 │
│  │ ActorObserve │ — 线程隔离 + Mailbox 串行处理    │
│  └──────────────┘                                 │
└──────────────────────────────────────────────────────┘
```

### 3.1 Mediator（中介者）

- 管理 Topic（按 `value.typeName() + tag` 双层索引）
- 处理订阅：将 (observer + policy) 加入 Topic
- 处理发布：转发到 Topic→Notify()
- 维护 sticky state cache，支持晚创建订阅者 replay 最近值
- 线程安全（QMutex 保护）

### 3.2 Topic（主题）

- 保存订阅者列表（QPointer 自动清理已析构 observer）
- 应用 Policy 过滤（ValueChangedPolicy 依赖 Topic 级缓存的上次值做比较）
- 快照后回调，避免回调内修改订阅者列表导致迭代器失效

### 3.3 Observe / ActorObserve

**Observe** 是所有消息参与者的基类：
- `Subscribe(tag, value, policy)` — 向 Mediator 请求订阅
- `Unsubscribe(tag)` / `Unsubscribe(tag, value)` — 退订（带 value 参数可精确匹配类型）
- `Publish(tag, value)` — 发布消息
- `SetupSubscriptions()` — 接入 Mediator 后的初始化钩子（在此订阅，而非构造函数）
- `ObserveData(tag, value)` — 统一的业务处理入口（子类重写）

**ActorObserve** 继承 Observe，增加线程隔离：
- 通过 `handleData()` 重写拦截消息入口
- 当投递线程 ≠ 对象所属线程时，使用 `Qt::QueuedConnection` 投递
- 确保 `ObserveData` 始终在对象所属线程串行执行

### 3.4 Policy（订阅策略）

| Policy | 行为 |
|--------|------|
| `AlwaysPolicy` | 每次发布都通知，支持 `replayLastValue`（sticky） |
| `ValueChangedPolicy` | 仅在值变化时通知 |

### 3.5 BaseModel / BaseViewModel

- **BaseModel**：继承 `ActorObserve + IModel`，提供 `initialize()` / `shutdown()` / `modelName()` 生命周期接口
- **BaseViewModel**：继承 `ActorObserve`，提供 UI 事件处理方法，通过 `Q_PROPERTY` + signal 驱动 View 绑定（QML 侧为声明式绑定）

---

## 4. 目录结构

```
MediatorMVAQt/                         （QML 变体）
├── core/                    # MediatorCore 库（与 Widgets 模板一致）
├── app/                     # MediatorRuntime 库（与 Widgets 模板一致）
├── ext/                     # QML 变体扩展
│   ├── logging/             MediatorLogging（仅 LogModel，无 Widgets UI）
│   └── qml/                 MediatorQml（QmlViewModelRegistration + QmlMediatorBridge）
├── model/modbus/            MediatorModbus 库（Modbus TCP 通信）
├── demo/sinewave/           QML demo（SineView.qml + QML main.cpp）
├── tests/                   测试（需 MEDIATOR_BUILD_TESTS=ON）
├── CMakeLists.txt           （find_package 含 Qml/Quick，MEDIATOR_ENABLE_QML=ON）
├── CMakePresets.json
└── README.md
```

---

## 5. 使用指南（QML 变体特有）

### 5.1 把 ViewModel 暴露给 QML（main.cpp）

```cpp
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include "Bootstrap.h"
#include "Logger.h"
#include "SineQmlRegistration.h"

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);

    AppContext& ctx = AppContext::instance();
    Bootstrap::InstallAll(ctx);
    Logger::instance()->setPublishTag(QStringLiteral("user/logging"));

    // 统一注册 BaseViewModel / SineViewModel / EventIds，避免多个入口漂移。
    registerSineQmlTypes();

    QQmlApplicationEngine engine;
    engine.load(QUrl(QStringLiteral("qrc:/main.qml")));

    if (engine.rootObjects().isEmpty()) {
        Bootstrap::Shutdown(ctx);
        return -1;
    }

    // QML 中实例化的 vm 需在此接入 Mediator（ConnectObserve → SetupSubscriptions）
    QObject* vm = engine.rootObjects().first()->property("vm").value<QObject*>();
    if (auto* obs = dynamic_cast<Observe*>(vm)) {
        ctx.ConnectObserve(obs);
    }
    const int result = app.exec();
    Bootstrap::Shutdown(ctx);
    return result;
}
```

> 约束：`Bootstrap::InstallAll`、Logger tag 与 QML 类型注册必须在 `engine.load()` **之前**完成；加载失败先调用 `Bootstrap::Shutdown`。正常退出时 Shutdown 在各组件所属线程反向关闭资源、调用 `AppContext::RemoveComponent()` 并清空装配状态以支持再次安装；AppContext 会把跨线程组件迁移到调用线程后删除。Bootstrap 位于应用 target，只管理全局 Model，不创建 View/ViewModel。QML 变体只保留无 UI 的 `LogModel`，日志持久化仍依赖 Qt Sql。

### 5.2 事件通道（BaseViewModel 虚方法 + SineViewEventIds 单例）

QML View 只调用 `BaseViewModel` 基类的 `Q_INVOKABLE virtual` 事件方法，
senderId 一律取 `SineViewEventIds` 单例属性（与 C++ 常量同源，禁止散落裸字符串）：

```qml
property BaseViewModel vm: SineViewModel {}

Button {
    text: "启动"
    onClicked: vm.onClicked(SineViewEventIds.startButton)
}
Slider {
    onMoved: vm.onValueChangedDouble(value, SineViewEventIds.frequencySlider)
}
```

### 5.3 声明式绑定（取代 C++ Binding 库）

```qml
// VM 只读 Q_PROPERTY → 文本/颜色（数据通道）：
Label { text: vm.status }           // 只读属性 → 文本
Rectangle { color: vm.statusColor } // QColor 属性 → 颜色

// VM 信号 → 刷新 View：
Connections {
    target: vm
    function onPointsChanged() { /* 重绘 LineSeries */ }
}
```

### 5.4 QML 按钮命令

Widgets 与 QML 模板统一使用 **BaseViewModel 虚方法 + SineViewEventIds 常量** 转发事件（虚分派到具体 VM 的 override）：

```cpp
// SineViewModel.cpp
void SineViewModel::onClicked(const QString& senderId)
{
    if (senderId == SineViewEventIds::StartButton) {
        Publish("sine/cmd/start", QVariant(true));
    }
}
```

```qml
Button { text: qsTr("启动"); onClicked: root.vm.onClicked(SineViewEventIds.startButton) }
```

### 5.5 QML 直接访问系统级服务（QmlMediatorBridge）

业务 Topic 一律经 C++ ViewModel 处理（MVVM 红线）；**系统级服务**（Logger / LogList）可由 QML 页面经 `QmlMediatorBridge` 直接订阅/发布（白名单前缀 `sys/`、`user/logging`、`user/logList`，可用 `setAllowedPrefixes` 覆盖）：

```qml
QmlMediatorBridge {
    id: bridge
    property QtObject engine: null
    Component.onCompleted: {
        bridge.connectToAppContext()
        bridge.subscribe("sys/status", "", function(tag, value) {
            // 收到系统状态消息
        })
    }
}
```

### 5.6 创建 Model / ViewModel / Logger / 应用初始化

与 Widgets 模板一致（Model 继承 `BaseModel`，ViewModel 继承 `BaseViewModel`，日志用 `LOG_INFO` 等宏，全局 Model 由应用层 Bootstrap 调用 `AppContext::AddComponent` 装配），唯一区别是 **View 层为 QML**、**绑定为声明式**。参见 `demo/sinewave/` 完整示例。

---

## 6. 线程模型

```
Main Thread                  Mediator Thread          Worker Thread (可选)
    │                            │                        │
    ├─ QML Engine / View         ├─ Mediator              ├─ Model
    ├─ ViewModel                 ├─ Topic                 │  (ActorObserve,
    │  (ActorObserve,            │  (消息分发)             │   useSeparateThread=true)
    │   useSeparateThread=false) │                        │
    │                            │                        │
    │  Qt::QueuedConnection ←————┼—— Qt::QueuedConnection │
    │                            │                        │
```

- Mediator 运行在独立 QThread
- ActorObserve 默认在主线程，可选独立线程
- 所有跨线程消息通过 `Qt::QueuedConnection` 投递
- **QML 约束**：`QmlMediatorBridge` 与 QML 实例化的 ViewModel 必须创建在 QQmlEngine 所在线程（默认主线程）

---

## 7. Tag 命名约定

```
# 状态数据 (state/*)
sensor/temperature
pid_pressure/0/state/pv

# 控制命令 (cmd/*)
cmd/reset
pid_pressure/0/cmd/set_sp

# 日志系统
user/logging        # 日志发布
user/logList        # 日志列表

# Modbus 模块 (模块名/实例/...)
{moduleName}/{instanceId}/state/{key}
{moduleName}/{instanceId}/cmd/{command}
```

---

## 8. Policy 选择指南

| 场景 | 推荐 Policy |
|------|------------|
| 实时状态显示 | `AlwaysPolicy` |
| 节省资源、只在值变化时更新 | `ValueChangedPolicy` |
| 新界面需要显示当前状态 | `AlwaysPolicy(true)` |

---

## 9. 构建（需要 Qt 的 Qml / Quick / Charts 模块）

```bash
# 配置（仅库；QML demo 随 MEDIATOR_ENABLE_QML=ON 默认构建）
cmake --preset vs2019-x64

# 构建
cmake --build --preset vs2019-x64-release

# 构建并运行测试（SinewaveDemoTests 仅测 SineModel，无需 QML 运行环境）
cmake --preset vs2019-x64 -DMEDIATOR_BUILD_TESTS=ON
cmake --build --preset vs2019-x64-debug
ctest --test-dir build/vs2019-x64 -C Debug --output-on-failure
```

> 依赖：Qt 5.15 需安装 **Qt Qml、Qt Quick、Qt Charts、Qt Sql** 模块（`msvc2019_64` 完整安装默认包含）。若置 `-DMEDIATOR_ENABLE_QML=OFF`，将退回纯 Core 构建（不依赖 Qml/Quick，demo 跳过）。

---

*模板版本: 2.0-qml*
*最后更新: 2026-08-14*
