---
name: refactor-to-mvvm-project
description: "Use when auditing and refactoring an existing Qt/C++ project into MediatorCore/MediatorRuntime/MediatorBinding MVVM; requires staged migration, UI/business separation, tag/policy planning, and no big-bang rewrite."
---

# Refactor To MVVM Project

## 职责

阅读现有 Qt/C++ 项目，将旧项目按阶段重构到 MediatorCore MVVM 架构。此 skill 是“已有项目改造入口”，与 `create-mvvm-project` 的“从零创建入口”并列。

## 适用场景

- 用户要求把现有项目改成 MVVM 架构。
- 现有 View 中混有业务逻辑、设备访问、数据处理或跨模块调用。
- 现有 Model/服务类直接操作 UI。
- 旧项目依赖复杂信号槽链路，需要迁移到 Mediator tag 流。
- 需要把已有功能逐步拆成 Model、ViewModel、View 和 Bootstrapper。
- 现有 Widgets 项目想逐步获得 QML 能力（见下方「Widgets → QML 渐进迁移」）。

## 强制流程

### 1. 现状审计

先阅读项目，不直接改代码。至少输出：
- 项目入口和启动流程。
- UI/View 类清单。
- 业务逻辑、设备访问、数据源、定时器和外部接口清单。
- 当前信号槽、回调、全局变量、单例和跨对象调用关系。
- 违反 MVVM 的位置。
- 可保留的旧代码和必须迁移的旧代码。

### 2. 目标架构设计

根据审计结果设计目标结构：
- 哪些类成为 Model。
- 哪些 UI 状态进入 ViewModel。
- 哪些控件和布局保留在 View。
- 哪些启动逻辑进入 `main.cpp` 或 `AppContext::AddComponent<T>()` 组件注册。
- 哪些消息需要通过 Mediator tag 传递。
- 哪些自定义类型需要 Qt 元对象注册。
- 哪些订阅需要 Policy 或新增 Policy。

跨层或复杂迁移必须先进入 Superpowers 规格与计划流程。

### 3. 迁移切片

禁止一次性大爆炸式重写。按功能闭环拆分迁移：
- 每次只迁移一个页面、一个业务流程或一条数据链路。
- 每个切片都要定义旧行为、目标行为和验证方式。
- 优先迁移“View 直接执行业务”的位置。
- 能保留旧接口的阶段先保留，等新链路验证后再删除旧路径。

推荐迁移顺序：
1. 建立启动结构：调用 `write-app-bootstrapper`。
2. 设计 tag/type：调用 `design-mediator-message`。
3. 设计 Policy：调用 `design-mediator-policy`。
4. 抽出业务 Model：调用 `write-model`。
5. 抽出 UI 状态 ViewModel：调用 `write-viewmodel`。
6. 瘦身 View 并建立绑定：调用 `write-view`。
7. 如需 UI 样式迁移或优化：调用 `write-view-style`。

## 阶段：Widgets → QML 渐进迁移（可选）

完成 Widgets MVVM 迁移后，若想逐步获得 QML 能力，按本节继续，不要从头重写项目。

### 适用场景

- 现有 Widgets 项目已完成或正在推进 MVVM 迁移，希望逐步引入 QML 页面。
- 页面复杂度高、动效或触摸交互需求强，QML 比 Widgets 更合适。
- 想以低风险方式试点 QML，而不是一次性把整个 UI 重写成 QML。

### 核心原则

- 使用 **QQuickWidget 逐页嵌入**：一次只把一个子页面嵌入 QML，其余页面保持 Widgets。
- **不重写 `main.cpp` 入口**：保留 `QApplication`，保留现有 `AppContext::AddComponent<T>()` 启动链路，只新增 QQuickWidget 宿主。
- ViewModel 与 Model 完全复用，QML 页面只换 View 层，不改业务层。

### 阶段划分

1. **建立 QML 基础设施**：
   - CMake 的 QQuickWidget 宿主链接 `Qt5::QuickWidgets`、`Qt5::Qml` 与 `Qt5::Quick`（使用 Qt Charts 的页面还需 Charts），打开 `MEDIATOR_ENABLE_QML` 选项，引入 `core/qml` 的 MediatorQml 库。
   - 对要暴露给 QML 的 ViewModel 使用 `MEDIATOR_REGISTER_QML_VIEWMODEL(ClassName, Uri, Major, Minor, QmlName)` 宏注册为 QML 类型。

2. **选一个页面做试点**：
   - 复用现有 ViewModel，只补上 QML 类型注册。
   - 调用 `write-qml-view` 编写 `XxxView.qml`，调用 `design-qml-binding` 选择绑定模式（声明式属性绑定 / Connections / QML 内绑定），调用 `write-qml-style` 处理 QML 样式。
   - 在 QMainWindow 中放置 QQuickWidget，setSource() 加载以 Item 为根的页面。若两种 View 共享 VM，参照框架 demo/sinewave/main_dual.cpp：由组合入口 AddComponent 一次，Widgets 借用同一指针，页面加载后用 rootObject()->setProperty("vm", ...) 注入，验证指针一致。两个 View 销毁后由所有者 RemoveComponent。独立 QML 窗口则由页面实例化 VM。

3. **验证行为一致性**：对同一个 ViewModel，对比 Widgets 版页面与 QML 版页面的行为，确认消息收发、状态显示、交互结果一致后再推广。

4. **逐页迁移 + 清理旧 View**：按功能闭环逐个页面迁移；每个页面验证通过后，再删除对应的旧 Widgets View 和旧绑定代码。

### QQuickWidget 限制警告（来自 Qt 官方限制）

- **禁用线程化渲染**：QQuickWidget 不支持 `QQuickWindow::setRenderTarget` 之外的线程化渲染路径，渲染发生在 GUI 线程，复杂场景会挤占主线程。
- **winId 禁用**：不能调用 `winId()` 获取原生窗口句柄，涉及原生窗口集成（如注入、叠加）的功能不可用。
- **透明层叠限制**：QQuickWidget 不支持在窗口上做任意透明层叠与混色，涉及透明/半透明覆盖层的设计需要改用别的方案。
- 计划使用这些能力前先评估，无法满足时保留 Widgets 页面，不要强行嵌入。

### 混合架构

- `QMainWindow + QQuickWidget` 长期共存是官方认可的混搭模式（Qt Creator 即此场景），不需要追求 100% QML。
- 每次迁移都保持可编译、可运行、可验证，禁止一次性把所有页面切换为 QML。

## 输出契约

首次审计后必须输出：
- 现状架构摘要。
- MVVM 违规点清单。
- 目标组件拆分表。
- tag/type 初稿。
- Policy 初稿。
- 分阶段迁移计划。
- 第一阶段可验证目标。

每次实现后必须输出：
- 当前阶段迁移范围。
- 调用过的专项 skill。
- 构建、测试、日志或行为验证证据。
- 剩余迁移清单。

## 不负责

- 不从零复制框架模板；从零创建用 `create-mvvm-project`。
- 不跳过审计直接重写项目。
- 不一次性重写所有页面和业务。
- 不删除未验证的旧逻辑。
- 不让 View 直接调用 Model。
- 不让 Model 或启动器创建 ViewModel。

## 自查清单

- [ ] 是否先审计现有项目而不是直接改代码。
- [ ] 是否识别 View、ViewModel、Model、Bootstrapper 的目标职责。
- [ ] 是否列出旧信号槽/回调到 Mediator tag 的迁移映射。
- [ ] 是否调用或准备调用 `design-mediator-message` 和 `design-mediator-policy`。
- [ ] 是否按功能闭环拆分迁移切片。
- [ ] 是否避免大爆炸式重写。
- [ ] 是否每个阶段都有验证方式。
- [ ] 是否保留旧行为对照并记录剩余风险。
- [ ] （QML 迁移时）是否用 QQuickWidget 逐页嵌入，而不是重写 main.cpp 入口。
- [ ] （QML 迁移时）是否核对了 QQuickWidget 限制（线程化渲染 / winId / 透明层叠），并逐页验证行为一致性后再清理旧 View。
