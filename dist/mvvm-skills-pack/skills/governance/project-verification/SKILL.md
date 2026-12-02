---
name: project-verification
description: "Use when a feature, bug fix, refactor stage, commit, or completion claim needs build, test, log, or behavior evidence before saying the Qt/MVVM task is done."
---

# Project Verification

## 职责

在完成声明前强制验证。此 skill 应配合 `superpowers:verification-before-completion`。

## 验证要求

- 优先运行相关测试。
- 没有测试时，提供可复现行为验证。
- 检查构建、日志或错误输出。
- 检查本次修改是否符合 MVVM 分层。
- 更新 `docs/todo.md` 的评审与验证证据。

## 事件契约与类型规则验证

涉及 View 事件或 Mediator 消息时，额外检查：

- **虚分派验证**：View 事件是否经 `BaseViewModel*` / QML `BaseViewModel` 属性调用虚方法，能否虚分派到具体 ViewModel 子类 override（Widgets 用基类指针调用，QML 用元对象调用）。
- **EventIds 裸字符串扫描**：`.cpp` / `.qml` 中是否散落裸 senderId 字面量（应全部引用 EventIds 契约常量）；senderId 改名是否同步 View 与 override 并加测试。
- **模板同步**：`create-mvvm-project` 的 `framework-template/` 与 `framework-template-qml/` 两变体的 EventIds / 虚方法契约是否与本次修改保持一致。
- **两种生成模板**：变更生成器时分别生成 Widgets 和 QML 工程。在包含 demo/tests 的配置中运行 CTest，并启动实际窗口操作一次按钮、观察状态或点列；只带 tests 的配置应仍可独立构建。
- **生命周期验证**：全局组件是否在所属线程关闭资源、按反向顺序经 `RemoveComponent` 销毁，`QPointer` 是否变空，以及 `Shutdown` 后能否再次 `InstallAll`。
- **QML 路径**：本次修改涉及 QML 文件或 QML 模板时，必须执行 QML 相关构建（`MEDIATOR_ENABLE_QML=ON`）与必要测试，验证声明式绑定、`qmlRegisterType` 注册和 QML 单例可用。

## 完成前必须输出

- 执行的命令。
- 结果摘要。
- 失败项或未验证项。
- 剩余风险。

## 禁止事项

- 未验证不得声称完成。
- 不得把“没有运行测试”包装成已验证。
- 不得忽略失败测试。
- 不得只凭主观判断说“应该没问题”。

## 自查清单

- [ ] 是否运行了相关验证命令。
- [ ] 是否读取并理解验证输出。
- [ ] 是否记录失败和剩余风险。
- [ ] 是否验证了事件虚分派（View 只调 BaseViewModel 虚方法）。
- [ ] 是否扫描了裸 senderId 字面量并确认无散落。
- [ ] 是否检查了模板与本次修改的 EventIds/契约同步。
- [ ] 是否验证全局组件反向关闭/移除、`QPointer` 失效和关闭后重装。
- [ ] QML 路径修改时是否执行了 QML 构建与必要测试。
- [ ] 是否更新 `docs/todo.md`。
