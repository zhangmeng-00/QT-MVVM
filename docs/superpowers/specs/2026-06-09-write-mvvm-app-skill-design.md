# write-mvvm-app Skill 设计

**创建日期**：2026-06-09
**状态**：已按用户确认方向编写

## 1. 目标

创建一个可被 Codex 自动发现的 `write-mvvm-app` skill，用于指导 MediatorCore/MediatorRuntime/MediatorBinding 框架中完整 MVVM 功能或程序骨架的编写。

该 skill 覆盖：
- Model、ViewModel、View 的职责边界。
- `AppContext`、启动器、Main/View 嵌套启动的组织方式。
- Model 之间按业务需要嵌套启动和传递显式启动参数的规则。
- 自定义数据类型发布到 Mediator 前的 Qt 元对象注册规则。
- View 预留 Qt 样式表接口，支持外部配置或覆盖样式。
- 从零创建程序或复杂需求时，先走 Superpowers 规格与计划流程，再实施。
- 简单局部任务时，按模板和自查清单最小落地。

## 2. 触发场景

`write-mvvm-app` 应在以下场景触发：
- 用户要求从零创建 Qt/MediatorCore 程序、示例程序或完整功能模块。
- 用户要求编写或改造 View、Model、ViewModel 组合。
- 用户要求整理程序启动逻辑、组件启动顺序或 AppContext 注册方式。
- 用户要求让框架代码更符合 MVVM 分层、更有条理、更少跨层调用。
- 用户要求设计 Model 启动 Model、传递启动参数、模块化启动等后台业务编排。

## 3. 前置流程

### 3.1 必须先走 Superpowers 的场景

遇到以下任一情况，skill 必须要求先做 Superpowers 规格与计划：
- 从零设置一个程序。
- 新增完整功能模块，涉及 Model、ViewModel、View 中至少两层。
- 需求复杂，存在多种合理架构解释。
- 涉及启动器、Model 嵌套启动、跨模块 tag 流、线程或生命周期取舍。

计划前必须定义可验证目标，并至少明确：
- 组件职责划分。
- Model 启动关系。
- 启动参数和所有权。
- tag 清单和 Policy 选择。
- 自定义数据类型清单、`Q_DECLARE_METATYPE` 和 `qRegisterMetaType<T>()` 注册位置。
- ViewModel `Q_PROPERTY` 与用户事件入口。
- View 绑定、信号连接、样式表接口和嵌套 View 结构。
- AppContext/启动器/main 的启动顺序。
- 测试、构建或行为验证方式。

### 3.2 可直接实施的场景

简单局部任务可直接按 skill 规则实施，例如：
- 给已有 ViewModel 增加一个属性。
- 给已有 View 增加一个绑定。
- 给已有 Model 增加一个 tag handler。
- 调整一个局部启动参数。

即使直接实施，也必须保留 MVVM 分层和自查清单。

## 4. 分层职责

### 4.1 Model

Model 继承 `BaseModel`，负责业务、设备、数据源、定时器、外部接口和后台服务。

Model 可以：
- `Subscribe()` 接收命令或输入状态。
- `Publish()` 发布业务状态或结果。
- 使用 `RegisterHandlers()` 或 `RegisterHandler()` 建立 tag 到 handler 的映射。
- 调用外部接口、驱动、设备、算法或私有业务方法。
- 按业务需要启动其他 Model，并传递显式启动参数。

Model 不可以：
- 直接调用 View 或 ViewModel。
- 创建 View 或 ViewModel。
- 在 `ObserveData()` 中堆业务 `if/else`。
- 暴露自身内部可变状态给被启动 Model 反向读取。
- 裸 `new` 子 Model 后绕过 `AppContext` 或等价容器托管。

### 4.4 自定义数据类型

当自定义数据类型需要通过 `QVariant::fromValue()` 发布到 Mediator 时，必须注册到 Qt 元对象系统。

要求：
- 类型声明处使用 `Q_DECLARE_METATYPE(TypeName)`。
- 在应用启动、启动器或明确的类型注册函数中调用 `qRegisterMetaType<TypeName>("TypeName")`。
- 注册必须发生在第一次 `Subscribe()`、`Publish()` 或跨线程 queued delivery 前。
- `Subscribe()` 使用的默认值类型必须与 `Publish()` 的实际类型一致，例如 `QVariant::fromValue(TypeName{})`。

### 4.2 ViewModel

ViewModel 继承 `BaseViewModel`，负责 UI 状态、`Q_PROPERTY`、通知信号、用户事件到 tag 命令的转换。

ViewModel 可以：
- 订阅 Model 发布的状态。
- 更新自身属性并发出 `xxxChanged()`。
- 在用户事件入口中 `Publish()` 命令 tag。
- 做轻量格式转换和 UI 状态派生。

ViewModel 不可以：
- 直接调用 Model。
- 创建 View。
- 执行业务、设备、数据库或长耗时操作。
- 直接操作控件。

### 4.3 View

View 继承 QWidget 或其他 Qt View 类型，负责控件创建、布局、binding、信号连接和嵌套 View 组织。

View 可以：
- 在构造流程中创建自己的 ViewModel。
- 调用 `AppContext::instance().ConnectObserve(m_viewModel)` 注册 ViewModel。
- 创建和嵌套子 View。
- 用 `Binding::BindProperty()` 绑定 ViewModel 属性到控件属性。
- 将控件事件转交给 ViewModel 的公共事件入口。
- 暴露 Qt 样式表配置接口，例如从文件路径加载或接收样式字符串。

View 不可以：
- 直接调用 Model。
- 写业务逻辑。
- 代替 Model 处理设备、数据源或定时业务。
- 让 Model 或 ViewModel 直接参与样式表加载或控件样式设置。

View 样式表接口要求：
- 默认样式可以作为 fallback，但外部必须能覆盖。
- 样式加载与 UI 创建、绑定、信号连接分离。
- 空路径、读取失败或空样式字符串不能导致崩溃。
- 父 View 可以配置子 View 样式，Model/ViewModel 不配置样式。

## 5. 启动架构

### 5.1 main.cpp

`main.cpp` 只作为应用壳，保持短而清楚：
1. 创建 `QApplication`。
2. 设置应用基本信息。
3. 获取 `AppContext`。
4. 创建 `ModelBootstrapper` 并启动后台 Model。
5. 创建顶层 View。
6. 显示顶层 View。
7. 设置 Logger 发布 tag 或其他全局运行参数。
8. 进入 `app.exec()`。
9. 退出后释放顶层 View。

`main.cpp` 不应直接散落创建一长串 Model，也不应统一创建所有 ViewModel。

### 5.2 ModelBootstrapper

启动器是对 `AppContext` 的薄封装，用于集中启动顶层 Model 和后台服务。

推荐结构：
- `startLogging()`
- `startDeviceModels()`
- `startBusinessModels()`
- `startAll()`
- `shutdown()`（如确有显式关闭需要）

启动器负责：
- 通过 `AppContext::AddComponent<T>()` 创建和托管 Model。
- 传递顶层配置或启动参数。
- 保存需要后续访问的 Model 指针。
- 保持启动顺序可读。

启动器不负责：
- 创建 ViewModel。
- 创建 View。
- 直接处理 UI 事件。

### 5.3 View 嵌套启动

顶层 View 由 `main.cpp` 创建。子 View 由父 View 创建、布局和嵌套。

每个 View 自己创建自己的 ViewModel，并在构造流程中完成：
1. `setupUI()`
2. `setupBindings()`
3. `setupConnections()`
4. `AppContext::ConnectObserve(viewModel)`
5. 发布默认 UI 参数或初始命令（如需要）

### 5.4 Model 嵌套启动

Model 可以启动其他 Model，用于设备模块、业务子模块或运行时动态模块。

规则：
- 必须通过 `AppContext` 或等价容器托管被启动 Model。
- 启动参数必须显式、最小、可测试。
- 被启动 Model 通过构造参数、初始化参数对象或明确的 `start/initialize` 参数接收。
- 被启动方不得反向读取启动方内部状态。
- 嵌套启动涉及多级依赖时，规格必须写清所有权、参数流和关闭顺序。

## 6. 代码模板要求

skill 应提供以下模板片段：
- `ModelBootstrapper.h/.cpp`
- `main.cpp`
- `Model.h/.cpp`
- `ViewModel.h/.cpp`
- `View.h/.cpp`

模板中的新增或重写注释使用中文，并优先用块注释说明类/函数职责、参数和约束。

## 7. 自查清单

生成或修改代码后必须检查：
- [ ] 复杂或从零任务是否先走 Superpowers 规格与计划。
- [ ] Model、ViewModel、View 是否没有越级调用和逆向调用。
- [ ] `main.cpp` 是否只做应用壳。
- [ ] 顶层 Model 是否由启动器集中启动。
- [ ] View 是否由 `main.cpp` 或父 View 嵌套创建。
- [ ] ViewModel 是否由对应 View 创建并注册。
- [ ] View 是否预留 Qt 样式表接口，并允许外部配置或覆盖样式。
- [ ] Model 嵌套启动是否通过 `AppContext` 托管并传递显式参数。
- [ ] tag 清单、Policy、handler 映射是否清楚。
- [ ] 自定义数据类型是否已 `Q_DECLARE_METATYPE` 并在发布/订阅前 `qRegisterMetaType<T>()`。
- [ ] `Subscribe()` 默认值类型是否与 `Publish()` 实际类型一致，尤其自定义类型要使用 `QVariant::fromValue(TypeName{})`。
- [ ] `ObserveData()` 是否尽量是一行 enqueue/dispatch，业务进入 handler。
- [ ] 每个 handler 第一行是否有 `LOG_DEBUG`。
- [ ] 构造函数是否只做成员初始化。
- [ ] 验证方式是否覆盖测试、构建或行为证据。

## 8. 验收标准

- `write-mvvm-app` skill 安装到 `C:\Users\89233\.codex\skills\write-mvvm-app`。
- `SKILL.md` frontmatter 只包含 `name` 与 `description`。
- 描述能覆盖完整 MVVM 编写、程序启动、启动器、Model 嵌套启动和 Superpowers 前置流程。
- 规则能覆盖自定义数据类型发布到 Mediator 前的 Qt 元对象注册要求。
- `agents/openai.yaml` 存在且与 skill 内容匹配。
- `quick_validate.py` 通过；若环境缺依赖，执行等价格式检查并记录原因。
- `docs/todo.md` 记录最终评审和验证证据。
