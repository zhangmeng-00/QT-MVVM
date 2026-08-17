# Sinewave Demo — 设计规格

**日期：** 2026-06-08
**范围：** 在 MediatorMVAQt 框架中实现一个正弦波信号 Demo，展示 Model ↔ ViewModel ↔ View 完整数据流。

---

## 1. 概述

### 1.1 目标

在 `demo/sinewave/` 中实现一个完整的 M‑V‑VM Demo：

- **SineModel**（BaseModel）：QTimer 驱动，实时计算正弦波采样点
- **SineViewModel**（BaseViewModel）：维护滑动窗口缓冲区，暴露 Qt Property 给 View 绑定
- **SineView**（QWidget）：QChart 波形 + 控制面板 + 底部日志列表
- **日志链路**：走完整框架日志系统验证 — Logger → Mediator → LogModel(SQLite) → LogListViewModel → LogListView

### 1.2 文件结构

```
demo/
├── CMakeLists.txt
└── sinewave/
    ├── CMakeLists.txt
    ├── SineModel.h
    ├── SineModel.cpp
    ├── SineViewModel.h
    ├── SineViewModel.cpp
    ├── SineView.h
    └── SineView.cpp
```

`demo/sinewave/CMakeLists.txt` 链接 `MediatorCore` + `Qt5::Widgets` + `Qt5::Charts` + `MediatorLogging`（LogListView 所在的库）。父目录 `demo/CMakeLists.txt`，根 `CMakeLists.txt` 中 `add_subdirectory(demo)`。

### 1.3 数据流

```
┌──────────────────────────────────────────────────────────────────┐
│                                                                  │
│  QTimer tick          sine/cmd/* (用户调整参数)                    │
│     │                       │                                    │
│     ▼                       ▼                                    │
│  SineModel ──Publish──▶ Mediator ──▶ SineViewModel               │
│    sine/point                     │                              │
│    sine/status                    │ Qt Property                  │
│                                   ▼                              │
│                          SineView (QChart + 控制面板)             │
│                                                                  │
│  LOG_DEBUG ──▶ Logger ──Publish──▶ Mediator ──▶ LogModel        │
│    (SineModel 内部)              user/logging     (SQLite)       │
│                                                     │            │
│                                            Publish user/logList  │
│                                                     │            │
│                                                     ▼            │
│                                              Mediator ──▶        │
│                                         LogListViewModel ──▶     │
│                                           LogListView (底部嵌入)  │
└──────────────────────────────────────────────────────────────────┘
```

### 1.4 顶层组装（Demo 入口）

Demo 入口负责创建并连接所有组件：

```cpp
// 1. 创建组件
auto* sineModel = AppContext::instance().AddComponent<SineModel>(nullptr, true);
auto* logModel  = AppContext::instance().AddComponent<LogModel>(
    "user/logging", "user/logList", nullptr, true);

// 2. 创建 View（主线程）
auto* sineView = new SineView();
// sineView 内部创建 SineViewModel 和 LogListView
// SineViewModel 通过 AppContext::ConnectObserve 连接到 Mediator
// LogListView 内部已有 LogListViewModel，也需要 ConnectObserve

// 3. 初始 state
sineView->viewModel()->PublishSineParam();  // 推送默认参数
```

---

## 2. SineModel — 正弦信号生成

### 2.1 职责

- 定时器驱动，每个 tick 计算 `y = A × sin(2π × f × t + φ)` 并 Publish `sine/point`
- 订阅 `sine/cmd/*` 指令，调整运行参数和启停控制
- 所有 handler 中通过 LOG_DEBUG/LOG_INFO 记录关键操作（走完整日志链路）

### 2.2 Tag 清单

| Tag | 方向 | 类型 | 初始值 | Policy | 说明 |
|---|---|---|---|---|---|
| `sine/cmd/start` | Subscribe | bool | false | AlwaysPolicy | 启动信号生成 |
| `sine/cmd/stop` | Subscribe | bool | false | AlwaysPolicy | 停止并重置 t=0 |
| `sine/cmd/pause` | Subscribe | bool | false | AlwaysPolicy | 暂停/恢复，保持 t |
| `sine/cmd/frequency` | Subscribe | double | 100.0 | AlwaysPolicy | 频率 1–1000 Hz |
| `sine/cmd/amplitude` | Subscribe | double | 1.0 | AlwaysPolicy | 幅值 0–10 |
| `sine/cmd/phase` | Subscribe | double | 0.0 | AlwaysPolicy | 相位偏移（度） |
| `sine/cmd/sampleCount` | Subscribe | int | 100 | AlwaysPolicy | 每周期采样点数 |
| `sine/point` | **Publish** | QVariantMap | — | — | 单个采样点 `{t, y}` |
| `sine/status` | **Publish** | QString | — | — | `running/paused/stopped` |

### 2.3 核心成员变量

```cpp
double m_amplitude   = 1.0;
double m_frequency   = 100.0;  // Hz
double m_phase       = 0.0;    // degrees
int    m_sampleCount = 100;
int    m_intervalMs  = 16;     // ~60 fps
bool   m_running     = false;
bool   m_paused      = false;
double m_currentT    = 0.0;    // seconds
QTimer m_timer;
```

### 2.4 定时器逻辑

- 定时器间隔固定 16ms，t 累加 0.016
- 每个 tick 产生一个采样点：`y = m_amplitude × sin(2π × m_frequency × t + m_phase × π/180)`
- 以 QVariantMap `{t, y}` 格式 Publish 到 `sine/point`
- 定时器在 `initialize()`（目标线程）中创建

### 2.5 Handler 映射

| Tag | Handler 逻辑 |
|---|---|
| `sine/cmd/start` | m_running=true, m_paused=false, start timer, LOG_INFO, Publish status |
| `sine/cmd/stop` | m_running=false, m_paused=false, m_currentT=0, stop timer, LOG_INFO, Publish status |
| `sine/cmd/pause` | toggle m_paused, (un)pause timer, LOG_INFO, Publish status |
| `sine/cmd/frequency` | update m_frequency, LOG_DEBUG |
| `sine/cmd/amplitude` | update m_amplitude, LOG_DEBUG |
| `sine/cmd/phase` | update m_phase, LOG_DEBUG |
| `sine/cmd/sampleCount` | update m_sampleCount, LOG_DEBUG |

### 2.6 write-model 合规

- 继承 BaseModel，`Q_OBJECT`
- `ObserveData` 只有一行 `Enqueue(tag, value)`
- 使用 `RegisterHandlers({...})`
- 每个 handler 第一行 `LOG_DEBUG` 或 `LOG_INFO`
- Policy 全部 AlwaysPolicy
- 构造函数只初始化成员，`initialize()` 调 `SetupSubscriptions()`
- 线程模式：`useSeparateThread = true`，定时器在 Actor 线程运行

---

## 3. SineViewModel — 数据适配层

### 3.1 职责

- 订阅 `sine/point`，追加到滑动窗口缓冲区（最多 500 点）
- 订阅 `sine/status`，更新状态 Property
- 接收 View 触发的 `onValueChangedDouble` 等事件，Publish `sine/cmd/*` 指令
- 暴露 Qt Property 给 Binding 层

### 3.2 Qt Property 清单

| Property | 类型 | 默认值 | READ | WRITE | NOTIFY |
|---|---|---|---|---|---|
| `points` | QVariantList | `[]` | ✓ | — | ✓ |
| `amplitude` | double | 1.0 | ✓ | ✓ | ✓ |
| `frequency` | double | 100.0 | ✓ | ✓ | ✓ |
| `phase` | double | 0.0 | ✓ | ✓ | ✓ |
| `sampleCount` | int | 100 | ✓ | ✓ | ✓ |
| `status` | QString | `"stopped"` | ✓ | — | ✓ |
| `statusColor` | QColor | gray | ✓ | — | ✓ |

### 3.3 滑动窗口

- 收到 `sine/point`：解析 QVariantMap `{t, y}` → `QList<QPair<double,double>> m_buffer`
- 如果 `m_buffer.size() > 500`，`m_buffer.removeFirst()`
- 每次追加后将 m_buffer 转换为 QVariantList 并 `emit pointsChanged()`

### 3.4 View → ViewModel 输入

| 用户操作 | ViewModel 入口 | 动作 |
|---|---|---|
| 拖动频率滑块 | `onValueChangedDouble(value, "freqSlider")` | Publish `sine/cmd/frequency` |
| 拖动幅值滑块 | `onValueChangedDouble(value, "ampSlider")` | Publish `sine/cmd/amplitude` |
| 拖动相位滑块 | `onValueChangedDouble(value, "phaseSlider")` | Publish `sine/cmd/phase` |
| 拖动采样点数 | `onValueChanged(value, "sampleSlider")` | Publish `sine/cmd/sampleCount` |
| 点击启动按钮 | `onClicked("startBtn")` | Publish `sine/cmd/start(true)` |
| 点击暂停按钮 | `onClicked("pauseBtn")` | Publish `sine/cmd/pause(true)` |
| 点击停止按钮 | `onClicked("stopBtn")` | Publish `sine/cmd/stop(true)` |

### 3.5 线程

主线程，不启用独立线程。

---

## 4. SineView — 显示与控制

### 4.1 职责

- QChartView 显示正弦波形（上半部分）
- 右侧控制面板（频率/幅值/相位/采样点数滑块 + 启动/暂停/停止按钮）
- 底部嵌入 LogListView（来自 `ext/logging/`，复用框架日志组件）
- 通过 Binding 连接 ViewModel Property → View 控件
- 纯代码布局（无 .ui 文件）

### 4.2 布局

```
┌───────────────────────────────────────────┐
│ ┌──────┐  ┌──────┐  ┌──────┐              │
│ │ 启动 │  │ 暂停 │  │ 停止 │   ● 状态文字  │
├───────────────────────┬───────────────────┤
│                       │ 频率 ──●── [100]Hz │
│      QChartView       │ 幅值 ──●── [1.0]  │
│    (QLineSeries)      │ 相位 ──●── [0]°    │
│                       │ 采样点数──●──[100] │
├───────────────────────┴───────────────────┤
│ ┌─────────────────────────────────────┐   │
│ │ Time  | Source     | Level | Msg   │   │
│ │ 10:01 | SineModel  | DEBUG | ...   │   │
│ │ 10:01 | SineModel  | INFO  | ...   │   │
│ └─────────────────────────────────────┘   │
│         LogListView (嵌入)                │
└───────────────────────────────────────────┘
```

### 4.3 QChart 配置

- 一条 QLineSeries，数据来自 VM `points` Property
- X 轴：显示最近 2 秒窗口，自动滚动
- Y 轴：固定 `[-amplitude × 1.2, amplitude × 1.2]`，amplitude 变更时更新
- X 轴标题："Time (s)"，Y 轴标题："Amplitude"

### 4.4 控件规格

| 控件 | 类型 | 范围 | 默认 |
|---|---|---|---|
| 频率滑块 | QSlider(H) + QLabel | 1–1000 | 100 |
| 幅值滑块 | QSlider(H) + QLabel | 0–100（÷10 = 0–10） | 10 |
| 相位滑块 | QSlider(H) + QLabel | 0–360 | 0 |
| 采样点数 | QSlider(H) + QLabel | 10–500 | 100 |
| 启动按钮 | QPushButton | — | — |
| 暂停按钮 | QPushButton | — | — |
| 停止按钮 | QPushButton | — | — |
| 状态指示 | QLabel | — | — |

### 4.5 日志列表

- **复用框架组件**：直接嵌入 `LogListView`（来自 `ext/logging/`）
- LogListView 内部已有 `LogListViewModel`，订阅 `user/logList`
- LogModel 由 Demo 入口创建：`AppContext::AddComponent<LogModel>("user/logging", "user/logList", nullptr, true)`
- LogListViewModel 也需要通过 `AppContext::ConnectObserve` 连接到 Mediator
- 完整链路：`LOG_DEBUG(SineModel) → Logger → Mediator(user/logging) → LogModel(SQLite) → Mediator(user/logList) → LogListViewModel → LogListView(QTableView)`

### 4.6 Binding

- VM Property（`status`, `amplitude`, `frequency`, `phase`, `sampleCount`）→ View 控件 — `Binding::BindProperty()`
- View 控件值变更 → VM `onValueChangedDouble`/`onClicked` — Qt 原生信号槽

---

## 5. 边界与限制

- 高频段（> 50Hz）在 16ms 刷新率下产生视觉混叠，属正常现象
- 滑动窗口 500 点（~8 秒 @ 60fps），刷新时全量重绘
- 无持久化（正弦参数），重启恢复默认
- SineModel 使用 `useSeparateThread=true`，定时器在其 Actor 线程中运行
- ViewModel 和 View 在主线程
- LogModel 使用 SQLite (`logs.db`)，独立线程，数据库文件产生在运行目录

---

## 6. 验收标准

1. 点击「启动」→ 波形滚动，状态绿色 "running"，日志列表出现 LOG_INFO 条目
2. 点击「暂停」→ 波形冻结，状态黄色 "paused"
3. 点击「停止」→ 波形清空，状态灰色 "stopped"
4. 调整频率滑块 → 波形疏密变化，日志出现 `cmd/frequency` DEBUG 记录
5. 调整幅值滑块 → 波形 Y 轴范围变化
6. 调整相位滑块 → 波形左右平移
7. 所有 LOG_DEBUG/LOG_INFO 走完整日志链路，实时在底部 LogListView 中可见
8. 窗口关闭 → 无崩溃，无内存泄漏
