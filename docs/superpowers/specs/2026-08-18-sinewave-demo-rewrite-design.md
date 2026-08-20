# Sinewave Demo 覆盖式重写设计

**创建日期**：2026-08-18
**状态**：待用户审阅
**方式**：覆盖式重写（删除现有 `demo/sinewave/` 实现，按当前 Skills 规范从零重写）
**范围**：Widgets + QML + 双视图三路径，保留完整日志链路

---

## 1. 目标与验收标准

### 1.1 目标

以当前 MVVM Skills（design-mvvm-framework / design-mediator-message / design-mediator-policy / write-model / write-viewmodel / write-view / write-qml-view / design-qml-binding / write-app-bootstrapper / project-mvvm-contract）为唯一规范，重新实现 Sinewave Demo，作为框架双轨（Widgets + QML）能力的权威示例。

### 1.2 验收标准

- [ ] Model / ViewModel / View / Bootstrapper 职责严格符合 Skills 边界，无越级调用。
- [ ] View 只依赖 `BaseViewModel` 虚方法契约（事件通道），数据通道保留子类 Q_PROPERTY。
- [ ] senderId 全部来自 EventIds 单源常量，无裸字符串。
- [ ] Mediator 载荷全部为 Qt 基础类型 / QVariantMap / QVariantList，无自定义类型。
- [ ] Widgets、纯 QML、双视图三个入口均可构建运行。
- [ ] 同一 `SineViewModel` 可同时服务 Widgets 与 QML 两个 View（双视图验证）。
- [ ] `ctest` 全量通过；Skills/模板校验通过；两套模板同步。

---

## 2. 消息契约（design-mediator-message）

### 2.1 Tag 表

| Tag | 发布方 | 订阅方 | 载荷类型 | Policy |
|---|---|---|---|---|
| `sine/cmd/start` | ViewModel | SineModel | `bool` | AlwaysPolicy |
| `sine/cmd/pause` | ViewModel | SineModel | `bool` | AlwaysPolicy |
| `sine/cmd/stop` | ViewModel | SineModel | `bool` | AlwaysPolicy |
| `sine/cmd/frequency` | ViewModel | SineModel | `double` | AlwaysPolicy |
| `sine/cmd/amplitude` | ViewModel | SineModel | `double` | AlwaysPolicy |
| `sine/cmd/phase` | ViewModel | SineModel | `double` | AlwaysPolicy |
| `sine/cmd/sampleCount` | ViewModel | SineModel | `int` | AlwaysPolicy |
| `sine/point` | SineModel | SineViewModel | `QVariantMap {t,y}` | AlwaysPolicy |
| `sine/status` | SineModel | SineViewModel | `QString` | AlwaysPolicy(true) |
| `user/logging` | Logger | LogModel | `LogEntry`（自定义，系统级） | AlwaysPolicy |
| `user/logList` | LogModel | LogListViewModel | `QList<LogEntry>`（自定义，系统级） | AlwaysPolicy(true) |

### 2.2 类型原则

- 业务正弦波消息（sine/*）全部使用 Qt 基础类型与 QVariantMap，无自定义类型。
- `LogEntry` / `QList<LogEntry>` 属框架既有系统级自定义类型，仅在日志链路使用；已在 `LogEntry.h` 声明并注册，QML/Widgets 均可用。
- `senderId` 不是 Mediator tag；它是 View 内部事件来源标识，经 EventIds 单源定义。

---

## 3. Policy 决策（design-mediator-policy）

| 订阅 | Policy | 理由 |
|---|---|---|
| sine/cmd/* | AlwaysPolicy | 命令每次触发都必须处理 |
| sine/point | AlwaysPolicy | 实时采样点每次更新都刷新图表 |
| sine/status | AlwaysPolicy(true) | 晚订阅 ViewModel 需要立即得到当前运行状态 |
| user/logList | AlwaysPolicy(true) | 日志列表晚订阅需要回放当前缓冲 |

---

## 4. 组件职责（design-mvvm-framework）

### 4.1 SineModel（BaseModel）

- 独立线程运行（`useSeparateThread=true`）。
- 内部 QTimer 驱动采样，计算 `y = A * sin(2π f t + φ)`。
- `SetupSubscriptions()`：`Subscribe(sine/cmd/*)` + `RegisterHandlers({...})`，handler 只转发到私有方法。
- 私有方法：`handleStartCommand` / `handleStopCommand` / `handlePauseCommand` / `handleFrequencyCommand` / `handleAmplitudeCommand` / `handlePhaseCommand` / `handleSampleCountCommand`。
- 发布 `sine/point`（QVariantMap）与 `sine/status`（QString）。
- 生命周期：`initialize()` / `shutdown()` 停止定时器。

### 4.2 SineViewModel（BaseViewModel）

- 主线程运行。
- `Q_PROPERTY`（数据通道）：`points`、`amplitude`、`frequency`、`phase`、`sampleCount`、`status`、`statusColor`，均带 NOTIFY。
- `SetupSubscriptions()`：只做 `Subscribe(sine/point, sine/status)`。
- `ObserveData()`：按 tag 分派到私有 handler：
  - `handlePoint`：更新缓冲并 `emit pointsChanged()`
  - `handleStatus`：更新状态与颜色
- 事件虚方法 override（事件通道）：
  - `onClicked(senderId)`：比较 `SineViewEventIds`，发布对应 sine/cmd/* 命令
  - `onValueChangedDouble(value, senderId)`：频率/幅值/相位
  - `onValueChanged(value, senderId)`：采样点数
- 不调用 Model，不创建 View。

### 4.3 SineView（Widgets，write-view）

- 成员 `BaseViewModel* m_viewModel`。
- 构造：创建自己的 `SineViewModel`，`AppContext::ConnectObserve`，`setupUI / setupChart / setupControls / setupBindings / setupConnections`。
- 事件：控件回调只调用 `m_viewModel->onClicked(SineViewEventIds::StartButton)` 等基类虚方法。
- 数据：`Binding::BindProperty`；子类特有信号经局部 `qobject_cast<SineViewModel*>`。
- 嵌入 `LogListView`（系统级日志 UI，框架组件）。
- 预留 `setStyleSheetPath` / `setCustomStyleSheet`。

### 4.4 SineView.qml（QML，write-qml-view）

- `property BaseViewModel vm: SineViewModel {}`。
- 事件：`vm.onClicked(SineViewEventIds.startButton)` 等。
- 数据：声明式绑定 `vm.status` / `vm.statusColor`；`Connections` 刷新 ChartView。
- 日志：QML 页内系统级 `QmlMediatorBridge` 订阅 `user/logList` 展示简化日志列表（业务 Topic 不经 Bridge）。
- 样式：Material 主题 / Palette。

### 4.5 EventIds（C++ 单源 + QML singleton）

`SineViewEventIds.h`：

```cpp
namespace SineViewEventIds {
inline const QString StartButton = QStringLiteral("sine/start");
inline const QString PauseButton = QStringLiteral("sine/pause");
inline const QString StopButton = QStringLiteral("sine/stop");
inline const QString FrequencySlider = QStringLiteral("sine/frequency");
inline const QString AmplitudeSlider = QStringLiteral("sine/amplitude");
inline const QString PhaseSlider = QStringLiteral("sine/phase");
inline const QString SampleCountSlider = QStringLiteral("sine/sampleCount");
}
```

`SineViewEventIdsQml`：QObject singleton，只读属性直接返回 C++ 常量，不重复字符串。

### 4.6 Bootstrapper（write-app-bootstrapper）

- `main.cpp`：`QApplication` + `AppContext` + `SineModel` + `SineView` + `LogListView` 注册 + Logger。
- `main_qml.cpp`：`QApplication`（QtCharts QML 需 Widgets 基座）+ `AppContext` + `SineModel` + `registerSineQmlTypes()` + `QQmlApplicationEngine` + 取出 QML vm ConnectObserve。
- `main_dual.cpp`：一个共享 `SineViewModel`，同时驱动 Widgets `SineView` 与 QQuickWidget 内嵌 `SineView.qml`，附自动验证时间线。
- `SineQmlRegistration`：统一注册 BaseViewModel / SineViewModel / EventIds，供 QML 与 Dual 复用。

---

## 5. 分层红线（project-mvvm-contract）

- View 不直接调用 Model；不直接访问 Mediator（除 QmlMediatorBridge 系统级白名单）。
- ViewModel 不持有 View 指针；不调用 Model 方法，只经 Mediator tag。
- Model 不知道 View / ViewModel 存在。
- QML JS 只做绑定与事件转发，不写业务逻辑。
- QmlMediatorBridge 仅限系统级服务（`user/logList`、`user/logging`、`sys/*`）。

---

## 6. Skills 调用顺序（重写实施时按序执行）

1. `$design-mvvm-framework`（本规格）
2. `$design-mediator-message`（§2 tag/type）
3. `$design-mediator-policy`（§3）
4. `$write-app-bootstrapper`（main / main_qml / main_dual / SineQmlRegistration）
5. `$write-model`（SineModel）
6. `$write-viewmodel`（SineViewModel）
7. `$write-view`（SineView Widgets）
8. `$write-qml-view`（SineView.qml）
9. `$design-qml-binding`（声明式绑定 / Connections / Bridge 分工）
10. 验证与总结自查

---

## 7. 测试

- `SinewaveDemoTests`：SineModel 收到 start 命令后发布 sine/point。
- `BaseViewModelTests`：基类指针 invokeMethod 虚分派到 SineViewModel override。
- `SineViewEventIdsQmlTests`：QML singleton 与 C++ 常量单源一致；统一注册后可创建 `property BaseViewModel vm: SineViewModel {}`。
- 双视图 harness 自动验证：`running points=14` → `stopped points=29`。
- `ctest` 10/10；`verify_skill_templates.py`、`verify_template_sync.py` 通过。

---

## 8. 不负责

- 不重写框架核心（core/app/ext/model 不动）。
- 不新增消息类型或 Policy。
- 不引入 Qt6 特性。
- 不改动现有 Skills 包目录结构（仅同步两套模板的 demo 部分）。
