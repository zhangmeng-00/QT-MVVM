---
name: project-review
description: "Use when the user asks for review, a stage is complete, merge preparation is needed, or Codex must inspect architecture risks, missing tests, behavior regressions, or MVVM layering violations."
---

# Project Review

## 职责

以代码审查姿态检查问题，优先找 bug、风险、行为回归、缺测试和分层违规。

## 必须关注

- 是否违反 MVVM 分层。
- 是否存在越级调用、逆向调用、循环依赖。
- **事件/数据通道边界**：View 事件是否只走 `BaseViewModel` 基类虚方法（未直接调具体 VM 业务方法）；数据通道是否只读具体 VM 的 Q_PROPERTY/signal（Widgets 局部 `qobject_cast` 例外是否合规）。
- **裸 senderId**：`.cpp` / `.qml` 是否散落裸事件标识字符串（应全部引用 EventIds 契约）。
- **消息类型优先级与自定义类型准入**：载荷是否优先 Qt 基础类型 / QVariantMap / QVariantList；自定义类型是否有准入理由且完成元对象注册。
- 是否存在未验证的行为变化。
- 是否缺失测试或缺少行为证据。
- 是否超出本次任务边界。

## 可配合调用

- `superpowers:requesting-code-review`
- `design-mvvm-framework`
- `project-verification`

## 输出格式

先列问题，按严重程度排序。每个问题包含：
- 文件和位置。
- 风险说明。
- 建议修复方向。

## 禁止事项

- 不得先写总结再埋问题。
- 不得用泛泛表扬代替审查。
- 不得忽略缺测试风险。

## 自查清单

- [ ] 是否问题优先。
- [ ] 是否按严重程度排序。
- [ ] 是否覆盖分层和验证风险。
- [ ] 是否检查事件/数据通道边界与裸 senderId。
- [ ] 是否检查消息载荷类型优先级与自定义类型准入。
