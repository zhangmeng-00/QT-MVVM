---
name: design-qml-binding
description: "Use when deciding QML binding patterns: declarative property binding, Connections signal handler, C++ ViewModel with qmlRegisterType, or QmlMediatorBridge for lightweight direct Mediator access; 用于选择 QML 数据绑定与通信模式。"
---

# Design QML Binding

## 职责

为 QML View 与数据源的连接方式做决策（绑定模式选择），在四种模式中选出最简、最符合 MVVM 分层的一种：

1. 声明式绑定（`text: vm.x`）——QML 原生，最简洁。
2. Connections + UI-only 函数——命令式刷新（如 Chart 重绘）。
3. C++ ViewModel（`qmlRegisterType` 注册）——复杂状态逻辑。
4. QmlMediatorBridge——轻量只读 UI 直接订阅系统级服务（仅系统服务，业务 Topic 必须经 ViewModel）。

## 决策矩阵

| 场景 | 推荐模式 | 理由 |
|------|---------|------|
| 单属性显示 | 声明式绑定 `text: vm.x` | 最简洁，QML 原生 |
| 需要格式化/条件 | 声明式绑定 + 表达式 | QML 绑定支持表达式 |
| 多属性联动 | 声明式绑定 + Binding on | QML 原生 |
| 事件 → 命令 | `onClicked: vm.onClicked(SineViewEventIds.startButton)` | 基类虚方法契约，虚分派到子类 |
| 状态 → UI 重绘 | Connections + UI-only 函数 | 命令式刷新（如 Chart） |
| 复杂状态机 | C++ ViewModel + qmlRegisterType | 逻辑放 C++ |
| 轻量只读（状态灯） | QmlMediatorBridge.subscribe | 免 C++ VM（仅系统服务） |
| 跨页面共享状态 | C++ ViewModel 单例注册 | 全局共享 |

## 规则

- 优先声明式绑定：能用 `text: vm.x` 就绝不引入其他机制。
- 仅命令式刷新用 Connections：需要手动重绘/重建（如 Chart、自定义绘制）时才用。
- 仅复杂状态逻辑写 C++ ViewModel：简单 UI 不写 C++ ViewModel，避免过度设计。
- 简单只读 UI 可用 Bridge，但**仅限系统级服务**。
- **QML 的 JS 不写业务逻辑**：JS 只做绑定/转发，不放业务判断、状态机、数据计算。
- **不直接 publish 业务命令**：QML 通过 `vm.onClicked(SineViewEventIds.startButton)` 等基类虚方法转发，业务命令经 ViewModel 再 publish，不直接碰 Mediator。
- **Bridge 白名单约束**：QmlMediatorBridge 仅用于系统级服务（Logger/AppContext 等）；业务 Topic 必须经 ViewModel 中转，禁止直连。
- **EventIds 必须来自 C++ 单源 QML singleton**：senderId 的唯一字符串来源是 C++ 头文件（如 `SineViewEventIds.h` 的 `inline const QString` 常量）；QML 侧通过对应只读属性的 QML singleton（`SineViewEventIds.startButton`）访问同一份常量，**禁止在 QML 或 singleton 中重写一份字符串**，防止双源漂移。裸字符串（如 `"startBtn"`）一律禁止。

## 信号连接 vs 声明式绑定对比

| 维度 | 声明式绑定 | Connections |
|------|-----------|-------------|
| 触发方式 | 属性变化自动更新 | 信号发出后执行槽函数 |
| 适用 | 数据 → 属性映射 | 命令式刷新/副作用 |
| 访问组件实例 | 不需要 | 需要（`target`、`function()` 内可访问） |
| 信号携带多参数 | 需包装成属性 | 直接取参数 |
| 典型场景 | `text`、`visible`、`model` | Chart 重绘、列表重建、动画触发 |

何时用 Connections：
- 是命令式操作（刷新/重绘），不是属性映射。
- 需要访问组件实例或控件本身。
- 信号携带多个参数，映射成单一属性不自然。

何时坚持声明式绑定：
- 仅是数据到属性的映射。
- 表达式可完成格式化/条件（`vm.x.toFixed(2)`、`vm.ok ? "是" : "否"`）。
- 希望依赖 QML 绑定引擎自动维护依赖更新。

同一系统 Tag 可以按载荷类型分别订阅。subscribe(tag, expectedValue, callback) 的类型样板应匹配发布值；unsubscribeType(tag, expectedValue) 移除该类型，unsubscribe(tag) 移除该 Tag 的各类型。

## 自查清单

- [ ] 是否优先声明式绑定，而不是一上来就写 Connections/Handler。
- [ ] 是否只在命令式刷新（重绘/重建）时才用 Connections。
- [ ] 简单 UI 是否过度设计（不必要地写了 C++ ViewModel）。
- [ ] 复杂 UI 是否把业务逻辑放进 QML JS（应放 C++ ViewModel/Model）。
- [ ] Bridge 是否仅用于系统级服务（Logger/AppContext 等），业务 Topic 是否都经 ViewModel。
- [ ] 事件是否用基类虚方法（`vm.onClicked(SineViewEventIds.startButton)`），而不是子类语义方法（`vm.start()`）。
- [ ] senderId 是否全部来自 C++ 单源 QML singleton（`SineViewEventIds`），QML 无重写字符串、无裸字面量。
- [ ] QML 中 JS 是否只做绑定/转发，没有业务判断。

## 不负责

- 不定义 tag。
- 不选 Policy。
- 不写 ViewModel 业务逻辑。
- 不写 QML View 的结构与布局。
