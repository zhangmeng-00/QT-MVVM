# 框架核心边界与可选日志拆分设计

## 1. 目标

重新明确框架核心、运行时和可选扩展的边界，并据此重写框架说明。日志不属于标准框架基础能力：不启用日志时，核心库、运行时库、Model、ViewModel 和应用装配均不得依赖日志类型、Logger 单例或 `LOG_*` 宏。

验收标准：

- `MediatorCore` 只依赖 Qt Core，不包含 `LogEntry` 或日志 API。
- `MediatorRuntime` 只负责 `AppContext` 等运行时装配能力，不包含 Logger。
- 日志拆为无 UI 的 `MediatorLoggingCore` 与仅 Widgets 的 `MediatorLoggingUi`。
- Logger 由应用 Bootstrap 通过 `AppContext::AddComponent<Logger>()` 显式创建和托管。
- 删除 Logger 单例和全局 `LOG_*` 宏；需要日志的组件通过构造函数显式接收 `Logger*`。
- 不使用日志的应用可不构建、不链接日志模块。
- README、使用说明和架构说明与真实代码、构建 target 和依赖方向一致。

## 2. 模块边界

### 2.1 MediatorCore

核心消息与 MVVM 基础库，包含：

- `mediator/`：`Mediator`、`Topic`、`Observe`。
- `actor/`：`ActorObserve`。
- `policy/`：`ISubscriptionPolicy`、`AlwaysPolicy`、`ValueChangedPolicy`。
- `model/`：`IModel`、`BaseModel`。
- `viewmodel/`：`BaseViewModel`。

它不包含日志、数据库、Widgets、QML、业务 Model 或具体 View。

### 2.2 MediatorRuntime

应用运行时库，仅包含 `AppContext` 及其 Mediator 线程、Observe 接入和组件托管能力。Bootstrap 属于具体应用 target，不进入共享运行时库。

### 2.3 MediatorBinding

可选 Widgets 属性绑定扩展，包含 `Binding` 和 `BindingHelper`，依赖 `MediatorCore` 与 Qt Widgets。

### 2.4 MediatorLoggingCore

可选、无 UI 的日志服务库，包含：

- `LogLevel` 与 `LogEntry` 消息载荷。
- `Logger`，把结构化日志发布到 Mediator。

依赖 `MediatorCore`，不依赖 Qt Widgets、Qt SQL、`MediatorLoggingUi` 或具体应用。

### 2.5 MediatorLoggingUi

可选、仅 Widgets 的日志持久化和展示库，包含：

- `LogModel`：SQLite 持久化和日志列表发布。
- `LogListViewModel` 与 `LogListTableModel`。
- `LogListView`。

依赖 `MediatorLoggingCore`、`MediatorBinding`、Qt Widgets 与 Qt SQL。本次不新增标准 QML 日志 View。QML 模板默认不装配该 Widgets 扩展。

## 3. 依赖方向

```text
MediatorRuntime      -> MediatorCore
MediatorBinding      -> MediatorCore + Qt Widgets
MediatorLoggingCore  -> MediatorCore
MediatorLoggingUi    -> MediatorLoggingCore
                     -> MediatorBinding
                     -> Qt Widgets + Qt SQL

Application Bootstrap -> 按需依赖并装配以上模块
```

核心和运行时不得反向依赖日志扩展。`MediatorLoggingCore` 不得依赖 UI 层。

## 4. 日志生命周期与 API

Logger 不再使用 `Logger::instance()`。启用日志的应用在 Bootstrap 中执行：

```cpp
Logger* logger = context.AddComponent<Logger>();
```

需要日志的组件使用构造函数显式注入非拥有的 `Logger*`。Logger 默认运行在创建线程并由 `AppContext` 托管；Bootstrap 必须先关闭依赖 Logger 的组件，再在所属线程调用 Logger 的 `shutdown()`，最后调用 `RemoveComponent()`。不需要日志的组件不增加 Logger 参数。

删除 `LOG_DEBUG`、`LOG_INFO`、`LOG_WARN`、`LOG_ERROR`、`LOG_FATAL`。调用方通过注入对象调用 `debug()`、`info()` 等方法；调用前必须判断 `Logger*` 是否为空，空指针表示日志扩展未启用，不引入 NullLogger 或隐式全局查找。`LogLevel`、`LogEntry` 及两个 `Q_DECLARE_METATYPE` 全部属于 LoggingCore，公开头为 `MediatorLoggingCore/LogEntry.h`，不保留旧路径副本。

## 5. 消息和数据流

日志协议保持结构化消息：

```text
业务组件 -> Logger -> user/logging(LogEntry)
                     -> LogModel -> SQLite
                                 -> user/logList(QList<LogEntry>)
                                                   -> LogListViewModel
                                                   -> LogListView
```

日志拆分不改变 Mediator 的 `typeName + tag` 路由、Policy 或 sticky replay 语义。默认 tag 可继续由 Logger/LogModel 构造参数提供，但文档必须将其标为日志扩展契约，而不是核心 tag。

## 6. 构建开关与迁移范围

新增 `MEDIATOR_ENABLE_LOGGING_CORE` 和 `MEDIATOR_ENABLE_LOGGING_UI` 两个 CMake 开关，默认 `OFF`。启用 UI 自动启用 Core，并链接 Qt Widgets/SQL；导出 target 为 `MediatorLoggingCore` 与 `MediatorLoggingUi`。

- 将 `core/model/LogEntry.h` 移入新的日志核心目录。
- 将 `app/log/Logger.*` 移入日志核心目录，并移除单例与宏。
- 把现有 `MediatorLogging` target 拆为 `MediatorLoggingCore` 和 `MediatorLoggingUi`。
- 从 `MediatorCore`、`MediatorRuntime` 的 CMake 源文件和公开 include 中移除日志文件。
- 更新 Sinewave 示例、日志 UI、测试以及 Bootstrap 的日志构造和注入方式。
- 更新项目模板、skills、发布清单和同步验证脚本；Widgets 模板可选择两个日志 target，QML 模板只记录可选 LoggingCore，不复制或默认链接 Widgets 日志 View。
- 重写 `README.md`、`docs/使用说明.md`，新增 `docs/framework-architecture.md`。

历史变更记录和旧审查文档不做追溯改写；必要时增加“历史状态”说明。

## 7. 框架说明结构

### README

面向首次使用者，包含框架定位、核心/运行时/可选扩展、最短接入流程、构建开关、示例和详细文档链接。

### 使用说明

覆盖 Model、ViewModel、Widgets、QML、EventIds、消息载荷、Policy、Bootstrap 与可选日志接入。示例必须使用当前的 `BaseModel::ProcessData`/handler 与 `BaseViewModel::ProcessData` 队列契约，不再展示直接覆盖旧数据入口的过时写法。

### 架构说明

面向维护者，覆盖模块依赖、核心类关系、发布/订阅数据流、线程模型、BaseModel/BaseViewModel 队列、生命周期、扩展准入规则和测试边界。

## 8. 测试与验证

- 纯核心构建：不构建日志模块时 `MediatorCore` 与 `MediatorRuntime` 成功。
- 日志核心测试：Logger 发布 `LogEntry`，无 Widgets/SQL 依赖。
- 日志 UI 测试：SQLite 持久化、列表发布和 `LogListViewModel` 更新。
- 生命周期测试：Bootstrap 安装/关闭后 Logger 与日志 Model 的 `QPointer` 失效，并支持再次安装。
- 依赖扫描范围为受版本控制的源码、CMake、模板和 skills（排除 build、IDE 目录、压缩包和历史文档）；核心和运行时中没有 `LogEntry`、`Logger` 或 `LOG_*` 引用。
- 模板同步：Widgets/QML 模板与主工程的 target、目录和示例一致。
- 文档扫描：没有把日志描述为核心必备能力，也没有遗留 Modbus 为框架组成部分。

## 9. 非目标

- 不新增 QML 日志界面。
- 不修改 Mediator、Topic 或 Policy 协议。
- 不引入第三方日志库或新的配置系统。
- 不把 Logger 重新包装为全局服务定位器。
- 不重写历史 changelog 和历史评审结论。

## 10. 风险与控制

- 显式注入会影响现有构造函数：只修改当前确实记录日志的组件，并允许空 Logger 指针降低迁移成本。
- target 拆分会影响链接名称：同步更新主工程、测试、模板和文档，并增加无日志构建验证。
- 工作区存在其他未提交修改：实现与提交时仅纳入本设计相关文件，不覆盖其他工作。
