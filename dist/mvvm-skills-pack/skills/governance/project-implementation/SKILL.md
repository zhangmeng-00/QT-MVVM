---
name: project-implementation
description: "Use when implementing planned Qt/MVVM code, feature work, bug fixes, refactors, Model/ViewModel/View integration, or startup changes after specification and staged planning are complete."
---

# Project Implementation

## 职责

约束代码阶段小步实现、最小影响面、遵守 MVVM 分层和项目注释规则。

## 实施前检查

- `docs/todo.md` 已有当前任务计划。
- 架构相关内容已有规格或明确设计。
- 已确认本次修改边界。
- 已决定需要调用哪些专项 skills。

## 必须调用

- 启动结构：`write-app-bootstrapper`。
- Model：`write-model`。
- ViewModel：`write-viewmodel`。
- Widgets View：`write-view`。
- QML View：`write-qml-view`（配合 `design-qml-binding` 决策绑定模式）。
- QSS：`write-view-style`。
- QML 样式：`write-qml-style`。

## 编码规则

- 只修改当前目标必需文件。
- 匹配现有项目风格。
- 不顺手重构无关代码。
- 新增或主动重写的类、函数、接口使用中文块注释。
- 修 bug 必须追根因。
- **事件一律走 `BaseViewModel` 基类虚方法**：View 不得直接调用具体 ViewModel 子类的业务方法（`start()` / `stop()` 等）。
- **senderId 使用 EventIds 契约**：集中定义的常量（C++ `SineViewEventIds::StartButton` / QML `SineViewEventIds.startButton`），禁止在 `.cpp` / `.qml` 散落裸字符串。
- **新增全局组件时必须同步更新装配**：在 `Bootstrap::CoreObjects` 增加成员、在 `Bootstrap::InstallAll` 按依赖顺序 `AddComponent`、在 `Bootstrap::Shutdown` 按反向顺序关闭线程绑定资源并 `RemoveComponent`，随后清空指针/上下文状态以支持再次安装，并补充/更新对应测试。

## 禁止事项

- 不得跳过计划直接编码。
- 不得扩大修改范围。
- 不得新增未要求的抽象层或配置项。
- 不得用硬编码掩盖架构问题。

## 自查清单

- [ ] 是否有可验证目标。
- [ ] 是否只实现当前切片。
- [ ] 是否调用了正确的专项 skill（含 QML 路径的 `write-qml-view` / `design-qml-binding`）。
- [ ] 是否未在 View 中调用具体 VM 业务方法、未散落裸 senderId。
- [ ] 新增全局组件时是否同步更新 `Bootstrap::CoreObjects` / `InstallAll` 安装顺序 / `Shutdown` 反向关闭与移除 / 状态清理与重装测试。
- [ ] 是否更新 `docs/todo.md` 进度。
