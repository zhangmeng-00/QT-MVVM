---
name: design-mvvm-framework
description: "Use when planning a MediatorCore/MediatorRuntime/MediatorBinding MVVM feature, new program, complex requirement, or cross-layer change; 用于拆分 Model/ViewModel/View/Bootstrapper 职责、规划 tag 流、启动关系和专项 skill 调用顺序。"
---

# Design MVVM Framework

## 职责

作为 MVVM 总纲/编排器，判断任务范围并决定后续使用哪些专项 skill。

## 何时使用

- 用户说“增加一个功能”，且尚未确认是单层小改。
- 从零创建程序、示例或完整模块。
- 功能涉及 Model、ViewModel、View、Bootstrapper 中至少两层。
- 需求存在多种架构解释。
- 需要决定后续调用哪些专项 skill。

## 输出契约

必须输出：
- 功能目标和验收标准。
- 涉及层级：Model、ViewModel、View、Bootstrapper、Message、Policy。
- 组件职责表。
- 专项 skill 调用顺序。
- 是否需要 Superpowers 规格与计划。
- **View 事件契约表**：每个页面的控件事件 → senderId（EventIds 常量，禁止裸字符串）→ 调用的 BaseViewModel 虚方法（`onClicked` / `onValueChanged` 等）→ 具体 ViewModel 子类 override 职责。
- **消息载荷类型表**：tag → 发布方 → 订阅方 → QVariant 类型（按优先级：Qt 基础类型 → `QVariantMap` → `QVariantList` → 自定义类型）→ 自定义类型准入理由与注册位置。
- **全局组件装配表**：每个全局共享组件 → 所属 target/模块（应用目标，非共享 `MediatorRuntime`）→ 显式参数/配置来源 → 安装顺序 → Shutdown 反向资源关闭与 `RemoveComponent` 顺序。装配入口为 `Bootstrap::InstallAll` / `Bootstrap::Shutdown`，关闭后清空状态并支持再次安装。
- 跨层自查清单。

## 分流规则

### View 技术栈分流（跨层功能前先决策）

跨层功能开始前，先明确 View 技术栈（QML 还是 Widgets），再选择对应 skill 序列：

- 新项目：目标平台支持则推荐 QML。声明式 UI 与 MVVM 的 ViewModel 属性绑定天然契合，减少手动绑定胶水代码。
- 现有 Widgets 项目：保持 Widgets；若需渐进迁移到 QML，走 `$refactor-to-mvvm-project` 分阶段进行，避免一次性大爆炸式重写。

决策要点：
- 声明式 UI 需求：界面含复杂列表、动画、状态切换 → 优先 QML。
- 性能要求：资源受限（嵌入式）需评估 QML 渲染开销；强实时、轻量场景 Widgets 更稳。
- 团队熟悉度：Widgets/QSS 经验为主 → Widgets；QML/JS 经验为主 → QML。
- 目标平台：桌面优先 Widgets（生态成熟稳定）；嵌入式/触摸屏优先 QML。

### 单层小改

Widgets 分支：
- 只改 View：使用 `$write-view`。
- 只改样式：使用 `$write-view-style`。

QML 分支：
- 只改 View：使用 `$write-qml-view`。
- 只改绑定：使用 `$design-qml-binding`。
- 只改样式：使用 `$write-qml-style`。

通用（与 View 技术栈无关）：
- 只改 ViewModel：使用 `$write-viewmodel`。
- 只改 Model：使用 `$write-model`。
- 只改启动顺序：使用 `$write-app-bootstrapper`。
- 只改 Policy：使用 `$design-mediator-policy`。
- 只改 tag 或自定义类型：使用 `$design-mediator-message`。

### 跨层功能推荐顺序

Widgets 路径：
1. `$design-mvvm-framework`
2. `$design-mediator-message`
3. `$design-mediator-policy`
4. `$write-app-bootstrapper`（如涉及启动或全局注册）
5. `$write-model`
6. `$write-viewmodel`
7. `$write-view`
8. `$write-view-style`
9. 验证与总结自查

QML 路径：
1. `$design-mvvm-framework`
2. `$design-mediator-message`
3. `$design-mediator-policy`
4. `$write-app-bootstrapper`（QML 引擎路径，如涉及启动或全局注册）
5. `$write-model`
6. `$write-viewmodel`（含 QML 注册指导）
7. `$write-qml-view`
8. `$design-qml-binding`
9. `$write-qml-style`
10. 验证与总结自查

## 不负责

- 不写完整 Model/ViewModel/View 模板。
- 不写完整 Policy 实现细节。
- 不写完整 tag/type 注册细节。

## 自查清单

- [ ] 是否明确 View 技术栈（QML/Widgets）并分流到对应 skill。
- [ ] 是否判断单层小改还是跨层功能。
- [ ] 是否定义可验证目标。
- [ ] 是否列出组件职责。
- [ ] 是否决定 Message/Policy 是否需要专项设计。
- [ ] 是否输出 View 事件契约表（事件/senderId/虚方法/override）。
- [ ] 是否输出消息载荷类型表（含优先级与自定义类型准入理由）。
- [ ] 是否输出全局组件装配表（组件/target 模块/显式参数与配置来源/安装顺序/Shutdown 反向关闭与移除/状态重置）。
- [ ] 是否明确专项 skill 调用顺序。
- [ ] 是否避免越级调用和逆向调用。
