# QML 扩展修改说明

> 适用版本：MediatorMVAQt 框架 QML 扩展（2026-08-13 完成）
> 关联文档：[QML 扩展验证报告](qml-extension-verification.md) ｜ [QML 性能基准](qml-perf-benchmark.md) ｜ [修改日志](CHANGELOG.md)

---

## 一、本次改动总览

本次工作分两个阶段：

### 阶段 1：P0 修复（审计发现，已提交 `9ed017c`）

对既有框架与 Skills 包做对抗式审计后，修复两个必须最先解决的问题：

| 问题 | 修复 |
|------|------|
| **Skills 契约断裂**：`write-viewmodel` 教的 `Enqueue/RegisterHandlers` 在 `BaseViewModel` 中不存在（只在 `BaseModel`），按 skill 生成的代码无法编译；`write-app-bootstrapper` 引用不存在的 `ModelBootstrapper` | 修正两个 SKILL.md 及其 5 处连带残留（openai.yaml / MANIFEST / README / refactor skill） |
| **sticky replay 语义失效**：`Mediator::OnPublish` 仅在无订阅者时写 cache，晚订阅的 sticky 订阅者拿不到历史值，测试红灯 | 改为"无订阅者缓存 + 新订阅者 replay"，TDD（RED→GREEN），`ctest` 6/6 通过 |
| **文档漂移无防护** | 新增 `scripts/verify_skill_templates.py`：提取 SKILL.md 代码块做语法校验，防止手写文档与框架源码再次漂移 |

### 阶段 2：QML 版本扩展（已提交 `fd029f9` ~ `ab76a98`）

在保持 MediatorCore 消息总线完全 UI 无关（零改动）的前提下，为框架增加 Qt Quick/QML 支持，使**同一个 ViewModel 可同时服务 QWidget 与 QML 两种 View**。

---

## 二、QML 扩展内容

### 2.1 框架层（新增 `ext/qml/` 模块）

| 组件 | 说明 |
|------|------|
| `ext/qml/QmlViewModelRegistration.h` | `MEDIATOR_REGISTER_QML_VIEWMODEL` 宏，封装 `qmlRegisterType<T>`（Qt5.15 路径；Qt6 可切换 `QML_ELEMENT`） |
| `ext/qml/QmlMediatorBridge.h/.cpp` | QML 可调用的 Mediator 桥：继承 `ActorObserve`（引擎线程回调）、仅限系统级服务白名单（`sys/`、`user/logging`、`user/logList`）、业务 Topic 拒绝、析构清理。约 570 行含测试 |
| `ext/qml/CMakeLists.txt` | `MediatorQml` 库，由 `MEDIATOR_ENABLE_QML` 门控（默认 OFF） |

### 2.2 核心库增强（向后兼容，Widgets 路径零影响）

| 文件 | 改动 |
|------|------|
| `core/model/BaseModel.h/.cpp` | handler 队列子系统（`Enqueue`/`RegisterHandler(s)`/`Drain`）+ `m_drainScheduled` 改 `std::atomic<bool>` 消除竞态 |
| `core/model/LogEntry.h` | `operator==`/`!=`（模型对齐比较）+ `#undef ERROR` 守卫（根治 windows.h 宏冲突） |
| `core/viewmodel/BaseViewModel.h` | 新增 `Q_INVOKABLE start()/stop()` 语义方法（无默认参数，QML 友好） |
| `ext/logging/LogListViewModel.h/.cpp` | `roleNames()` 补 QML 角色（display/foreground/font）+ 增量插入替代全量 reset |

### 2.3 CMake 门控

```cmake
option(MEDIATOR_ENABLE_QML "Enable QML support" OFF)     # 默认 OFF，Widgets 构建零影响
option(MEDIATOR_BUILD_DEMOS "Build demo programs" ON)    # demo 门控（依赖 Qt Charts）
```

### 2.4 Skills 包（单包双轨：Widgets 默认 + QML 可选）

- **新增 3 个 skill**：`write-qml-view`（QML View 编写）、`design-qml-binding`（绑定模式决策矩阵）、`write-qml-style`（QML 主题化）
- **修改 6 个 skill**：`create-mvvm-project`（`--qml` 选项）、`refactor-to-mvvm-project`（QQuickWidget 渐进迁移）、`design-mvvm-framework`（Widgets/QML 分流）、`write-viewmodel`（QML 注册指导）、`write-app-bootstrapper`（QML 引擎注册）、`project-mvvm-contract`（QML 分层红线）
- **新增模板变体**：`framework-template-qml/`（QGuiApplication + QQmlApplicationEngine、不含 ext/binding、QML demo）
- **新增脚本**：`scripts/verify_template_sync.py`（工作区↔模板漂移校验）

### 2.5 Demo（双轨验证）

- `demo/sinewave/qml/SineView.qml`：QML 图表版（ChartView + LineSeries），消费同一 `SineViewModel`
- `demo/sinewave/main_dual.cpp`：**双视图 harness** —— 一个 SineViewModel 同时驱动 QWidget SineView 与 QML SineView.qml，实证 MVVM 解耦

---

## 三、关键设计决策

| 决策点 | 结论 | 理由 |
|--------|------|------|
| Qt 版本 | 留在 Qt 5.15.2，用 `qmlRegisterType` | `QML_ELEMENT` 在 Qt5.15 是死代码宏（无注册链路）；`qt_add_qml_module` 是 Qt6 API |
| View 形态 | 纯 `.qml` 文件，不用 C++ QQuickItem 壳 | 交叉攻击后废除壳方案，QML 原生声明式 |
| 事件通道 | QML 用语义方法 `vm.start()`，不用 `onClicked(senderId)` | senderId 字符串路由是 Widgets 设计；QML 每个控件的信号处理天然隔离来源 |
| setContextProperty | 仅用于全局单例（AppContext），不用于每 View 的 VM | 官方劝阻 + 会被 QML 属性声明遮蔽 |
| 迁移路径 | 新项目纯 QML；现有 Widgets 项目用 QQuickWidget 渐进嵌入 | 不重写入口，逐页迁移（Qt Creator 模式） |
| Qt6 升级 | 独立中长期项目 | 需评估 QVariant/QObject/CMake API 迁移成本 |

---

## 四、验证结果

### 测试（7/7 通过）

```
TopicPolicyTests / BaseViewModelTests / MediatorBenchmark /
ModbusModuleTests / SinewaveDemoTests / LogListViewModelTests / QmlMediatorBridgeTests
```

### 性能基准（Release / Qt 5.15.2 / 100000 条）

| 通道 | 吞吐 | p50 延迟 |
|------|------|---------|
| Widgets Binding | 393k 条/s | ~95μs |
| QML 声明式绑定 | **476k 条/s** | ~110μs |
| QmlMediatorBridge | 434k 条/s | ~95μs |

结论：QML 声明式绑定不慢于 Widgets；三通道差距 ≤1.2 倍（跨线程管线主导）；Bridge 非瓶颈。

### 脚本校验

- `verify_skill_templates.py`：退出码 0（skills 代码块可编译）
- `verify_template_sync.py`：内容差异 0（模板与源码同步）

---

## 五、使用方式

### 新项目（QML）

```powershell
python scripts/create_project.py --name MyProject --target D:\Work\MyProject --qml
cmake -DMEDIATOR_ENABLE_QML=ON
```

### 新项目（Widgets，默认）

```powershell
python scripts/create_project.py --name MyProject --target D:\Work\MyProject
```

### 现有 Widgets 项目迁移到 QML

参考 `refactor-to-mvvm-project` skill：CMake 加 `MEDIATOR_ENABLE_QML` → 注册 VM → `QQuickWidget` 嵌入试点页 → 逐页迁移。

### QML 侧接入 Mediator（轻量只读场景）

```qml
// QmlMediatorBridge 单例（仅系统级服务，业务 Topic 必须经 ViewModel）
Bridge.subscribe("user/logging", Qt.binding(function() { /* ... */ }))
```

---

## 六、提交清单

```
ab76a98 perf: QML performance benchmark + LogEntry ERROR macro guard
2abdf4c docs: normalize skills pack encoding and add historical demo artifacts
56098b5 docs: QML extension verification and changelog
561d381 docs(skills): QML skills pack - dual-track Widgets/QML
8cae0e8 feat(demo): sinewave QML views and dual-view harness
79f169a feat(tests): QML framework test suites
908a98a feat(qml): MediatorQml module with CMake gating
fd029f9 feat(core): QML-ready framework enhancements
9ed017c fix: P0 - skills contract break and sticky replay semantics
```

---

## 七、已知限制与后续建议

1. **Qt6 升级路径**：`qmlRegisterType` → `QML_ELEMENT` + `qt_add_qml_module`（独立项目评估）。
2. **Modbus QML 化**：本次未涉及，`MediatorModbus` 保持 Widgets/纯逻辑可用。
3. **LogEntry 枚举**：`#undef ERROR` 已根治 Windows 宏冲突；Qt6 下可考虑 `Qt::LogLevel` 或重命名对齐。
4. **QML 性能**：简单回调场景 Bridge 非瓶颈；复杂回调/大 QVariant 需专项评估（见 `docs/qml-perf-benchmark.md`）。
