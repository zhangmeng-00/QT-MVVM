# QML 扩展项目最终验证文档

- 文档日期：2026-08-14
- 关联提交：`9ed017c`（P0 修复）
- 适用范围：审核框架 + QML 扩展全量交付（Phase 1 ~ Phase 4）

---

## 1. 概述

### 1.1 项目目标

本次 QML 扩展项目围绕两个目标展开：

1. **P0 修复**：消除 MVVM Skills 包中的契约破坏问题（write-viewmodel 残留 `Enqueue/RegisterHandlers`、`ModelBootstrapper` 残留、sticky replay 语义错误），保证既有 Widgets 路径可用。
2. **QML 扩展**：在框架层（`core/qml`）与 Skills 层（write-qml-view、design-qml-binding、write-qml-style 等）为 QML 视图路径提供一等支持，并以 demo 冒烟验证闭环。

### 1.2 范围

| 维度 | 范围 |
|------|------|
| 框架代码 | `core/qml/QmlViewModelRegistration.h`、`core/qml/QmlMediatorBridge.h`、`LogListTableModel`、`BaseViewModel` |
| Skills | 新增 3 个（write-qml-view、design-qml-binding、write-qml-style）、修改 6 个（create-mvvm-project、refactor-to-mvvm-project、design-mvvm-framework、write-viewmodel、write-app-bootstrapper、project-mvvm-contract）、新增模板变体 framework-template-qml |
| Demo | SineView.qml（QML 单视图）、main_dual.cpp（QWidget + QQuickWidget 双视图） |
| 构建门控 | `MEDIATOR_ENABLE_QML`（OFF 零影响 / ON 构建 MediatorQml） |
| 不在范围 | 31 个历史未提交文件（用户此前工作）、Qt6 升级、QML 性能基准 |

### 1.3 关键决策摘要

| 决策 | 内容 | 依据 |
|------|------|------|
| P0 提交策略 | 仅提交 P0 修复（`9ed017c`），31 个历史文件保持不动 | 用户决策，避免混入无关改动 |
| QML 注册路径 | Qt 5.15 下不可用 `QML_ELEMENT`，采用 `qmlRegisterType` | Qt 5.15 能力边界 |
| 跨线程边界 | QmlMediatorBridge 回调强制回到引擎线程 | 保证 QML 线程安全 |
| Bridge 白名单 | 拒绝业务 Topic，仅放行预定义的白名单 | 防止 QML 路径越层访问业务逻辑 |
| 模板同步 | 以 verify_template_sync.py 锁定同步状态，内容差异为 0 | 防止模板漂移 |

---

## 2. 验证证据汇总（按 Phase）

### 2.1 Phase 1 — P0 修复（提交 `9ed017c`）

| 任务 | 证据 | 结果 |
|------|------|------|
| T1 write-viewmodel 契约修复 | `Enqueue`/`RegisterHandlers` 残留清零（grep 验证） | 通过 |
| T2 write-app-bootstrapper 残留清除 | `ModelBootstrapper` 共 5 处残留全部清除 | 通过 |
| T3 模板注入测试脚本 | `scripts/verify_skill_templates.py`：注入假 `Enqueue` 被编译器捕获 `error C3861`，进程退出码 1 | 通过（测试按预期失败） |
| T4 sticky replay 修复 | RED 5 pass / 1 fail → GREEN 6/6；全量回归 4/4 通过 | 通过 |
| T5 提交策略 | 按用户决策仅提交 P0（`9ed017c`），31 个历史文件保持不动 | 完成 |

### 2.2 Phase 2 — 框架 QML 增强（Wave 1+2）

| 任务 | 证据 | 结果 |
|------|------|------|
| T6 LogListTableModel roleNames() | 注册 display/foreground/font 角色，LogListViewModelTests 通过 | 通过 |
| T7 增量插入 | 3 条增量路径；reset 仅用于全量重建；9 个测试通过 | 通过 |
| T8 QmlViewModelRegistration.h | MSVC 编译 + moc 双重验证宏展开 | 通过 |
| T9 BaseViewModel start()/stop() | 语义方法落地，BaseViewModelTests 新增 3 个用例 | 通过 |
| T10 QmlMediatorBridge | 570 行（含测试）；白名单拒绝业务 Topic、callback 引擎线程、析构清理；QmlMediatorBridgeTests 9/9 | 通过 |
| T11 CMake 门控 | `MEDIATOR_ENABLE_QML` OFF 对现有构建零影响；ON 构建 MediatorQml | 通过 |

### 2.3 Phase 3 — Skills QML 化（Wave 2-4）

| 任务 | 证据 | 结果 |
|------|------|------|
| T12 write-qml-view skill | 位于 core/，11 节 | 通过 |
| T13 design-qml-binding skill | 位于 core/，8 行决策矩阵 | 通过 |
| T14 write-qml-style skill | 位于 core/，与 write-view-style 对称；9 节，verify 脚本校验通过 | 通过 |
| T15 create-mvvm-project --qml | 默认 Widgets；diff 验证两个模板差异符合预期 | 通过 |
| T16 refactor-to-mvvm-project | QML 渐进迁移路径（QQuickWidget 承载） | 通过 |
| T17 design-mvvm-framework | QML/Widgets 分流指导 | 通过 |
| T18 write-viewmodel | 补充 QML 注册指导 | 通过 |
| T19 write-app-bootstrapper | 补充 QML 引擎注册 | 通过 |
| T20 project-mvvm-contract | 3 条 QML 红线 + Bridge 白名单例外 | 通过 |
| T21 framework-template-qml 变体 | 13 移除 / 7 新增 / 8 替换；CMake 配置 + 构建 + 12s 冒烟通过 | 通过 |
| T22 模板同步脚本 | `scripts/verify_template_sync.py` 注入测试通过；模板同步后内容差异 0 | 通过 |

### 2.4 Phase 4 — Demo 验证（Wave 3-4）

| 任务 | 证据 | 结果 |
|------|------|------|
| T23 SineView.qml | ChartView + 语义按钮；构建成功 + 6s 冒烟运行 | 通过 |
| T24 双视图 harness | main_dual.cpp：一个 VM + QWidget SineView + QQuickWidget；构建成功 + 14s 冒烟 | 通过 |
| T25 本文档 | docs/qml-extension-verification.md | 本次交付 |

T24 冒烟细节（同步时间线证据）：

```
注入校验 ok
sync-check #1 running  points=14
sync-check #2 stopped  points=29
无串扰
```

---

## 3. 测试结果

### 3.1 ctest 全量输出摘要（截至最近一次全量运行）

```
ctest: 10/10 套件通过
```

| 序号 | 套件 | 结果 |
|------|------|------|
| 1 | TopicPolicyTests | 通过 |
| 2 | BaseViewModelTests | 通过 |
| 3 | MediatorBenchmark | 通过 |
| 4 | ModbusModuleTests | 通过 |
| 5 | SinewaveDemoTests | 通过 |
| 6 | LogListViewModelTests | 通过 |
| 7 | QmlMediatorBridgeTests | 通过 |
| 8 | QmlPerfBenchmark | 通过 |
| 9 | SineViewEventIdsQmlTests | 通过 |
| 10 | CreateProjectScriptTests | 通过 |

### 3.2 关键测试说明

| 测试点 | 说明 |
|--------|------|
| LogListViewModelTests | 覆盖 roleNames() 角色注册 + 增量插入 3 条路径 + reset 全量重建语义 |
| BaseViewModelTests | 验证 `BaseViewModel*` 经元对象调用事件虚方法时，能虚分派到子类 override |
| QmlMediatorBridgeTests | 9/9，覆盖白名单拒绝、引擎线程回调解派、析构清理 |
| SinewaveDemoTests | 回归保护 demo 语义不受 QML 扩展影响 |
| SineViewEventIdsQmlTests | 验证 QML singleton 的所有 EventIds 属性与 C++ 单源常量一致 |
| CreateProjectScriptTests | 验证含中文注释的 CMakeLists 始终使用无 BOM UTF-8；中文 Markdown 保留项目既有 BOM 策略 |

---

## 4. 构建验证

### 4.1 MEDIATOR_ENABLE_QML 双配置

| 配置 | 结果 |
|------|------|
| `MEDIATOR_ENABLE_QML=OFF`（默认） | 构建零影响，既有 Widgets 路径不受扰动 |
| `MEDIATOR_ENABLE_QML=ON` | 构建 MediatorQml 目标成功 |

### 4.2 三个 demo 目标

| 目标 | 视图形态 | 构建 | 冒烟 |
|------|----------|------|------|
| SinewaveDemo | QWidget | 成功 | 通过 |
| SinewaveQmlDemo | QML（SineView.qml + ChartView） | 成功 | 6s 冒烟通过 |
| SinewaveDualDemo | QWidget + QQuickWidget 双视图 | 成功 | 14s 冒烟通过 |

---

## 5. 运行时冒烟

### 5.1 QML 单视图（SinewaveQmlDemo）

- 运行时长：6s
- 结果：构建成功 + 冒烟通过

### 5.2 双视图 harness（main_dual.cpp）

- 运行时长：14s
- 结构：一个 ViewModel 同时驱动 QWidget SineView 与 QQuickWidget
- 同步时间线证据：

| 检查点 | 状态 | 数据点 |
|--------|------|--------|
| sync-check #1 | running | points=14 |
| sync-check #2 | stopped | points=29 |

- 关键验证点：注入校验 ok；两个视图无串扰，数据同步正确。
- 注册回归：`main_qml.cpp` 与 `main_dual.cpp` 统一调用 `registerSineQmlTypes()`，防止 BaseViewModel/SineViewModel/EventIds 注册列表漂移。
- offscreen + Qt bin 环境下完整跑过 8 秒时间线：running points=14 → stopped points=29。

---

## 6. Skills 包状态

### 6.1 新增 Skill（3 个）

| Skill | 位置 | 规模 |
|-------|------|------|
| write-qml-view | core/ | 11 节 |
| design-qml-binding | core/ | 8 行决策矩阵 |
| write-qml-style | core/ | 9 节（verify 脚本校验通过） |

### 6.2 修改 Skill（6 个）

| Skill | 修改内容 |
|-------|----------|
| create-mvvm-project | 新增 `--qml` 选项（默认 Widgets） |
| refactor-to-mvvm-project | QML 渐进迁移路径（QQuickWidget） |
| design-mvvm-framework | QML/Widgets 分流 |
| write-viewmodel | QML 注册指导 |
| write-app-bootstrapper | QML 引擎注册 |
| project-mvvm-contract | 3 条 QML 红线 + Bridge 白名单例外 |

### 6.3 verify 脚本结果

- `scripts/verify_skill_templates.py`：注入测试通过（假 `Enqueue` 被编译器捕获 `error C3861`，退出码 1，符合预期）。
- `scripts/verify_template_sync.py`：注入测试通过；模板同步后内容差异 0。

---

## 7. 模板同步状态

- 验证脚本：`scripts/verify_template_sync.py`
- 结果：内容差异 0
- 说明：差异仅存在于 EOL/BOM 与允许列表范围内，模板内容与 skills 包定义完全一致，无漂移。

---

## 8. 已知限制与遗留项

| 项目 | 说明 | 建议 |
|------|------|------|
| ~~LogEntry.h 的 ERROR 枚举与 Windows 宏冲突~~ | **已解决**：`LogEntry.h` 增加 `#undef ERROR` 守卫；混合 TU 不再依赖 include 顺序规避 | 保持守卫，模板同步 |
| Qt 5.15 无 QML_ELEMENT | 采用 `qmlRegisterType` 路径 | Qt6 升级为独立中长期项目 |
| ~~QML 路径性能未基准化~~ | **已解决**：`tests/QmlPerfBenchmark.cpp`（`MEDIATOR_ENABLE_QML` 门控内）对比 Widgets Binding / QML 声明式绑定 / QmlMediatorBridge 三通道吞吐与延迟，100000 档中位吞吐分别为 393k / 476k / 434k 条/s，p50 延迟均 ~95–120μs（详见 `docs/qml-perf-benchmark.md`） | 保持工具，按需复跑 |
| ~~31 个历史未提交文件~~ | **已解决**：历史测试、规格、分发包编码规范化已补交；本次 QML/技能规则改动按功能原子提交 | 保持原子提交纪律 |

---

## 9. 验收核对

对照计划成功标准逐项勾选：

| 序号 | 成功标准 | 状态 | 证据 |
|------|----------|------|------|
| 1 | P0 契约修复（Enqueue/RegisterHandlers 零残留） | ✅ | T1 grep 验证 + T3 注入测试（error C3861） |
| 2 | ModelBootstrapper 残留清除 | ✅ | T2，5 处全部清除 |
| 3 | sticky replay 语义修复 | ✅ | T4 RED→GREEN（5fail→6/6，全量 4/4） |
| 4 | 框架 QML 增强（roleNames/增量插入/注册宏/Bridge/CMake 门控） | ✅ | T6~T11 全部测试通过；View 事件统一为 BaseViewModel 虚方法契约 |
| 5 | QML Skills（3 新增 + 6 修改 + 模板变体） | ✅ | T12~T22，verify 脚本通过；EventIds 单源与 Qt 通用载荷原则已同步 |
| 6 | 模板同步（内容差异 0） | ✅ | T22，verify_template_sync.py |
| 7 | QML demo 冒烟（单视图 + 双视图） | ✅ | T23（6s）、T24（14s，双 sync-check 通过） |
| 8 | 全量测试 10/10 套件通过 | ✅ | ctest 输出摘要（见 §3.1） |
| 9 | MEDIATOR_ENABLE_QML OFF 零影响 / ON 构建成功 | ✅ | §4.1 |
| 10 | 最终验证文档交付 | ✅ | 本文档（9 节齐全） |

**验收结论：全部 10 项成功标准达成，无阻塞项。**
