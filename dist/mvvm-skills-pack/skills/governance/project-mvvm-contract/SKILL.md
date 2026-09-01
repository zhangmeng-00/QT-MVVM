---
name: project-mvvm-contract
description: "Use when checking Qt MVVM layering, Model/ViewModel/View responsibilities, UI/business separation, cross-layer calls, existing-project MVVM migration, or new feature boundary design."
---

# Project MVVM Contract

## 职责

约束 MVVM 分层和调用方向，避免越级调用、逆向调用和 UI/业务混杂。

## 必须调用

- 总体分层：`design-mvvm-framework`。
- 现有项目重构：`refactor-to-mvvm-project`。
- 写 Model：`write-model`。
- 写 ViewModel：`write-viewmodel`。
- 写 Widgets View：`write-view`。
- 写 QML View：`write-qml-view`（配合 `design-qml-binding` 决策绑定模式）。
- 写 QSS 样式：`write-view-style`。
- 写 QML 样式：`write-qml-style`。

## 分层红线

- View 只负责控件、布局、绑定、用户事件转发和样式接口。
- ViewModel 只负责 UI 状态、属性、命令转换和订阅 Model 状态。
- Model 只负责业务、设备、数据源、算法、后台任务和外部接口。
- Bootstrapper/main 只负责启动、注册和顶层 View 创建。

## 禁止事项

- View 不得直接调用 Model。
- Model 不得知道 View 或 ViewModel。
- ViewModel 不得持有 View 指针。
- Bootstrapper 不得创建 ViewModel。
- 不得用公共工具类偷偷承载业务规则。
- **View 不得调用具体 ViewModel 子类的业务语义方法**（`start()` / `stop()` 等）：事件一律走 `BaseViewModel` 基类 `Q_INVOKABLE virtual` 虚方法，由子类 override 处理。
- **禁止裸 senderId 字符串**：事件来源标识必须集中定义在 EventIds 契约中（C++ `SineViewEventIds::StartButton` / QML `SineViewEventIds.startButton`），不得在 `.cpp` / `.qml` 散落 `"startBtn"` 之类字面量；senderId 不是 Mediator tag。
- **Bootstrap 不得创建 View/ViewModel**：`Bootstrap::InstallAll` 只装配全局 Model/服务，不创建 View 或 ViewModel。
- **View/ViewModel 不得使用 Bootstrap**：不得调用 `Bootstrap` getter 获取全局 Model 并跨层直接调用；跨层协作必须经 Mediator tag。
- **禁止手动三段式组装**：不得用 `new + SetParentIfQObject + ConnectObserve` 手动组装全局组件，必须走 `Bootstrap::InstallAll` 内的 `AppContext::AddComponent<T>()`。
- **Shutdown 不得触碰私有 Mediator 关闭流程**：`Bootstrap::Shutdown` 按安装逆序关闭资源并调用 `AppContext::RemoveComponent()` 销毁组件，清空静态装配状态以支持再次安装；不关闭 `AppContext` 或 Mediator 线程（由 `AppContext` 析构函数负责）。

## QML 分层红线

QML 路径与 Widgets 同源，额外三条红线：

- QML View 不得直接调用 Model：与 Widgets 一致，QML 只经 C++ ViewModel（Q_PROPERTY / 信号 / 命令）或 QmlMediatorBridge 间接访问数据，不得直接 import Model。
- QML 的 JS 不写业务逻辑：QML/JS 只做属性绑定与事件转发，业务逻辑（计算、状态转换、数据访问）必须落在 Model 或 C++ ViewModel。
- QmlMediatorBridge 例外：仅限系统级服务（Logger / AppContext），白名单前缀 `sys/`、`user/logging`、`user/logList`；业务 Topic 一律拒绝，必须经 ViewModel 转发，防止 Bridge 成为永久越层通道。

检查时机：审查 QML 文件时核对：

- Component 是否直接 import Model（禁止）。
- JS 中是否混入业务逻辑（只允许绑定与事件转发）。
- QmlMediatorBridge 是否订阅/发布业务 Topic（只允许系统级白名单前缀）。

## 自查清单

- [ ] 是否列出每个组件职责。
- [ ] 是否检查越级调用和逆向调用。
- [ ] 是否把用户事件经 ViewModel 转成命令。
- [ ] 是否把业务逻辑从 View 移出。
- [ ] 是否保持 Model 与 UI 无关。
- [ ] 是否检查 View 未调用具体 VM 业务语义方法（只调 BaseViewModel 虚方法）。
- [ ] 是否检查 senderId 未散落裸字符串（全部来自 EventIds 契约）。
- [ ] 是否检查 Bootstrap 未创建 View/ViewModel。
- [ ] 是否检查 View/ViewModel 未调用 Bootstrap getter 获取全局 Model。
- [ ] 是否检查全局组件未用手动 `new + parent + ConnectObserve` 三段式组装（应走 `Bootstrap::InstallAll` 的 `AddComponent`）。
- [ ] 是否检查 `Bootstrap::Shutdown` 反向关闭并移除组件、清空静态状态且未触碰 `AppContext`/Mediator 私有关闭流程。
- [ ] 是否检查 QML Component 直接调用 Model。
- [ ] 是否检查 QML/JS 承载业务逻辑。
- [ ] 是否检查 QmlMediatorBridge 订阅业务 Topic。
