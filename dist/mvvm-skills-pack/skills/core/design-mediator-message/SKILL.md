---
name: design-mediator-message
description: "Use when designing MediatorCore tags, Publish/Subscribe contracts, QVariant payload types, custom Qt metatypes, Q_DECLARE_METATYPE, and matching Subscribe payload prototypes."
---

# Design Mediator Message

## 职责

设计 Mediator 消息契约：tag、发布方、订阅方、数据类型、自定义类型注册。

## 类型选择原则（优先 Qt 通用类型）

**传输的数据类型优先使用 Qt 通用类型，除非必要否则不新注册自定义类型。**

理由：
- 通用类型免元对象注册（无需 `Q_DECLARE_METATYPE` / `qRegisterMetaType`），跨线程安全、零样板
- QML/Widgets 双轨 View 可直接消费通用类型（`QVariantList` 可绑 `model`、`QColor` 可绑颜色、`QVariantMap` 可做轻量结构化载荷）
- 自定义类型增加注册点、跨线程传递风险与 QML 桥接成本（需显式转换）

### Qt 通用类型清单（消息载荷首选）

| 类型 | 适用场景 |
|------|---------|
| `bool` | 开关、命令标志 |
| `int` / `double` | 数值状态、参数 |
| `QString` | 文本状态、标签、消息 |
| `QColor` | UI 颜色状态（QML 直接消费） |
| `QVariantList` | 列表数据（可作 QML model） |
| `QVariantMap` | 轻量结构化载荷（多字段聚合） |
| `QVariantList`（元素为 QVariantMap） | 结构化列表（如曲线点 `{t, y}`） |

### 何时才需要自定义类型（例外）

仅在以下情况**必须**用自定义类型：
- 结构复杂且字段多，`QVariantMap` 嵌套导致可读性与类型安全严重受损（如 `LogEntry` 日志条目）
- 需要强类型安全（编译期检查）、多处复用同一结构体
- 类型承载**业务语义**，通用类型无法表达（如设备点表 `PointDef`）

自定义类型准入条件：
- 结构体（非类）优先，避免方法污染载荷
- 定义位置集中（如 `model/` 下与业务相邻处）
- 必须 `Q_DECLARE_METATYPE(TypeName)`
- 跨线程传递前必须 `qRegisterMetaType<TypeName>("TypeName")`
- 新类型注册必须在第一次 `Subscribe()` / `Publish()` 之前完成

## 输出契约

必须输出：
- tag 名称。
- 发布方。
- 订阅方。
- QVariant 类型（**优先列通用类型；确需自定义类型时说明理由**）。
- 自定义类型定义位置（仅自定义类型时需要）。
- `Q_DECLARE_METATYPE` 位置（仅自定义类型时需要）。
- `qRegisterMetaType<T>()` 注册位置（仅自定义类型且跨线程时需要）。
- `Subscribe()` 样板值示例。
- `Publish()` 示例。

## 规则

- 在应用自己的 `app/Tags.h` 集中定义业务 Tag。订阅的第二个参数是类型样板，Mediator 按 tag 与 userType 路由；初始 UI 值由 VM 设置。启动命令为 bool，采样点为含 t、y 的 QVariantMap，状态为 QString。
- tag 命名优先使用 `{domain}/{resource}[/{action}]`。
- 命令类 tag 推荐包含 `cmd`。
- 状态类 tag 推荐包含 `state` 或清晰的业务资源名。
- **载荷类型优先 Qt 通用类型**（见类型选择原则清单）。
- 确需自定义类型：`QVariant::fromValue()` 发布前必须 `Q_DECLARE_METATYPE(TypeName)`。
- 确需自定义类型且跨线程：必须调用 `qRegisterMetaType<TypeName>("TypeName")`。
- `Subscribe()` 样板值类型必须与 `Publish()` 实际类型一致。

## 不负责

- 不选择 Policy。
- 不编写 Model/ViewModel/View。
- 不设计业务 handler。

## 自查清单

- [ ] tag 命名是否清晰。
- [ ] 发布方和订阅方是否明确。
- [ ] **载荷类型是否优先使用 Qt 通用类型（bool/int/double/QString/QColor/QVariantList/QVariantMap）。**
- [ ] 自定义类型是否有充分的必要性（字段多/强类型/业务语义），而非能用通用类型硬造。
- [ ] `Subscribe()` 样板值类型是否与 `Publish()` 实际类型一致。
- [ ] 自定义类型是否 `Q_DECLARE_METATYPE`。
- [ ] 自定义类型跨线程前是否 `qRegisterMetaType<T>()`。
- [ ] 是否避免用错误 QVariant 类型占位。
