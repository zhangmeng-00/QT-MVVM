# MVVM 子 Skill 详细设计

**创建日期**：2026-06-09
**状态**：待用户确认后实施

## 1. 目标

为 MediatorCore/MediatorRuntime/MediatorBinding 框架设计 10 个可独立触发、可组合使用的 skill。每个 skill 都必须职责单一、触发清晰、输出可交接，避免把所有规则塞进一个大而全的 skill。

10 个 skill：
- `create-mvvm-project`
- `refactor-to-mvvm-project`
- `design-mvvm-framework`
- `design-mediator-message`
- `design-mediator-policy`
- `write-app-bootstrapper`
- `write-model`
- `write-viewmodel`
- `write-view`
- `write-view-style`

## 2. 总体调用规则

用户说“增加一个功能”时，默认先判断范围：
- 单层小改：直接使用对应专项 skill。
- 跨层功能、从零程序、需求不清楚或涉及架构取舍：先使用 `design-mvvm-framework`，必要时进入 Superpowers 规格与计划流程。

推荐跨层调用顺序：
1. `create-mvvm-project`（仅从零创建新项目时）
2. `refactor-to-mvvm-project`（仅改造已有项目时）
3. `design-mvvm-framework`
4. `design-mediator-message`
5. `design-mediator-policy`
6. `write-app-bootstrapper`（如涉及启动或全局注册）
7. `write-model`
8. `write-viewmodel`
9. `write-view`
10. `write-view-style`（如需要生成或优化 QSS）
11. 构建、测试或行为验证

## 3. `create-mvvm-project`

### Frontmatter

```yaml
---
name: create-mvvm-project
description: "从 MediatorCore/MediatorRuntime/MediatorBinding 框架模板创建新的 Qt MVVM 项目。用于复制 skill assets/framework-template 到目标目录、替换项目名、可选包含 demo/tests/modbus、排除 .git/build/outputs/编译产物，并提示下一步使用 design-mvvm-framework 设计功能。"
---
```

### 触发场景

- 用户要求基于当前框架创建新项目。
- 用户要求复制框架骨架并改成新的项目名。
- 用户要求创建可直接 CMake 配置的新工程。

### 输入

- 新项目名。
- 目标目录。
- 是否包含 demo。
- 是否包含 tests。
- 是否包含 modbus reference。
- 是否需要改应用名或 README 标题。

### 输出

- 新项目目录。
- 复制的模板来源。
- 已替换的项目名、应用名、README 标题。
- 包含/排除的模块清单。
- 下一步建议调用的 skill。

### 不负责

- 设计具体功能。
- 编写 Model/ViewModel/View。
- 选择 Policy。
- 设计 tag/type 契约。

### 自查清单

- [ ] 是否排除 `.git/`、`build/`、`outputs/`、`.cache/`。
- [ ] 是否排除 `*.obj`、`*.pdb`、`*.exe`、`*.lib`、`*.ilk`。
- [ ] 是否替换 CMake `project(...)`。
- [ ] 是否按选项包含 demo/tests/modbus。
- [ ] 是否输出下一步 skill 建议。

## 4. `refactor-to-mvvm-project`

### Frontmatter

```yaml
---
name: refactor-to-mvvm-project
description: "阅读并重构现有 Qt/C++ 项目为 MediatorCore/MediatorRuntime/MediatorBinding MVVM 架构。用于用户要求对已有项目进行 MVVM 化、拆分 UI 与业务逻辑、迁移信号槽数据流、抽出 Model/ViewModel/View、接入 Mediator tag/policy、调整启动器或分阶段改造旧项目时。必须先审计现状和制定迁移计划，禁止一次性大爆炸式重写。"
---
```

### 触发场景

- 用户要求把现有 Qt/C++ 项目改成 MVVM 架构。
- 现有 View 中混有业务逻辑、设备访问、数据处理或跨模块调用。
- 现有业务类直接操作 UI。
- 旧项目依赖复杂信号槽、回调、单例或全局状态，需要迁移到 Mediator tag 流。
- 需要把已有功能逐步拆成 Model、ViewModel、View 和 Bootstrapper。

### 输入

- 现有项目路径。
- 迁移目标范围：整个项目、某个页面、某个业务流程或某条数据链路。
- 当前构建/测试方式。
- 是否允许保留兼容层。
- 用户最关心的旧行为验收点。

### 输出

- 现状架构摘要。
- MVVM 违规点清单。
- 旧类到目标 Model/ViewModel/View/Bootstrapper 的拆分表。
- 旧信号槽/回调到 Mediator tag 的迁移映射。
- tag/type 和 Policy 初稿。
- 分阶段迁移计划。
- 每个迁移切片的验证方式和剩余风险。

### 不负责

- 从零复制框架模板。
- 跳过审计直接重写项目。
- 一次性重写所有页面和业务。
- 删除未验证的旧逻辑。
- 让 View 直接调用 Model。

### 自查清单

- [ ] 是否先审计现有项目而不是直接改代码。
- [ ] 是否识别 View、ViewModel、Model、Bootstrapper 的目标职责。
- [ ] 是否列出旧信号槽/回调到 Mediator tag 的迁移映射。
- [ ] 是否按功能闭环拆分迁移切片。
- [ ] 是否避免大爆炸式重写。
- [ ] 是否每个阶段都有验证方式。

## 5. `design-mvvm-framework`

### Frontmatter

```yaml
---
name: design-mvvm-framework
description: "为 MediatorCore/MediatorRuntime/MediatorBinding 框架做 MVVM 功能总纲设计和 skill 编排。用于用户要求增加功能、从零创建程序、设计复杂需求、拆分 Model/ViewModel/View/Bootstrapper 职责、规划 tag 流、启动关系、专项 skill 调用顺序时。跨层或不清楚的功能必须先用本 skill 判断范围并进入 Superpowers 规格与计划流程。"
---
```

### 触发场景

- 用户说“增加一个功能”，且尚未确认是单层小改。
- 从零创建程序、示例或完整模块。
- 功能涉及 Model、ViewModel、View、启动器中至少两层。
- 需求存在多种架构解释。
- 需要决定后续调用哪些专项 skill。

### 输入

- 用户需求原文。
- 当前项目结构和已有组件。
- 已知约束，例如线程、启动顺序、数据类型、UI 结构。

### 输出

- 功能目标和验收标准。
- 涉及层级：Model、ViewModel、View、Bootstrapper、Message、Policy。
- 组件职责表。
- 专项 skill 调用顺序。
- 是否需要 Superpowers 规格与计划。
- 跨层自查清单。

### 不负责

- 编写具体 Model/ViewModel/View 代码。
- 设计具体 Policy 实现细节。
- 设计完整 tag/type 注册细节。
- 复制专项 skill 模板。

### 自查清单

- [ ] 是否判断单层小改还是跨层功能。
- [ ] 是否定义可验证目标。
- [ ] 是否列出组件职责。
- [ ] 是否决定 Message/Policy 是否需要专项设计。
- [ ] 是否明确专项 skill 调用顺序。
- [ ] 是否避免越级调用和逆向调用。

## 6. `design-mediator-message`

### Frontmatter

```yaml
---
name: design-mediator-message
description: "设计 MediatorCore 框架中的 tag、消息类型和 Qt 元对象注册契约。用于规划 Publish/Subscribe tag 命名、发布方/订阅方、QVariant 数据类型、自定义类型 Q_DECLARE_METATYPE、qRegisterMetaType<T>()、Subscribe 默认值与 Publish 实际类型一致性。"
---
```

### 触发场景

- 需要新增或修改 tag。
- 需要通过 Mediator 传递自定义类型。
- 需要检查 `QVariant::fromValue()` 和元对象注册。
- ViewModel/Model 之间消息契约不清楚。

### 输入

- 功能目标。
- 发布方和订阅方。
- 数据语义和数据类型。
- 是否跨线程传递。

### 输出

- tag 清单。
- 每个 tag 的发布方、订阅方、类型。
- 自定义类型定义位置。
- `Q_DECLARE_METATYPE(TypeName)` 位置。
- `qRegisterMetaType<TypeName>("TypeName")` 注册位置。
- `Subscribe()` 默认值示例。
- `Publish()` 示例。

### 不负责

- 选择 Policy。
- 编写 Model/ViewModel/View 代码。
- 设计业务 handler。

### 自查清单

- [ ] tag 命名是否遵循 `{domain}/{resource}[/{action}]`。
- [ ] 发布方和订阅方是否明确。
- [ ] `Subscribe()` 默认值类型是否与 `Publish()` 实际类型一致。
- [ ] 自定义类型是否 `Q_DECLARE_METATYPE`。
- [ ] 跨线程前是否 `qRegisterMetaType<T>()`。
- [ ] 是否避免用错误 QVariant 类型占位。

## 7. `design-mediator-policy`

### Frontmatter

```yaml
---
name: design-mediator-policy
description: "设计 MediatorCore 订阅 Policy。用于选择 AlwaysPolicy、AlwaysPolicy(true)、ValueChangedPolicy，或根据需求新增 ISubscriptionPolicy 实现，例如中值滤波、均值滤波、节流、防抖、范围过滤。输出每个 tag 的 Policy、默认值、replay 语义、边界行为和测试清单。"
---
```

### 触发场景

- 需要为订阅选择 Policy。
- 需要 sticky replay。
- 需要只在值变化时通知。
- 用户要求新增过滤/节流/滤波策略。
- Policy 行为测试不清楚。

### 输入

- tag 清单和数据类型。
- 业务语义：命令、实时状态、状态快照、连续采样。
- 是否需要 replay。
- 是否需要新增 Policy。

### 输出

- 每个 tag 的 Policy 决策表。
- 默认值和 replay 设置。
- 选择理由。
- 若新增 Policy：类名、参数、内部状态、类型约束、边界行为。
- 测试清单。

### 不负责

- tag 命名和类型注册。
- Model/ViewModel 业务 handler。
- UI 设计。

### 自查清单

- [ ] 是否先判断能复用现有 Policy。
- [ ] 命令是否使用 `AlwaysPolicy`。
- [ ] 需要晚订阅回放的状态是否使用 replay。
- [ ] 仅变化通知是否使用 `ValueChangedPolicy`。
- [ ] 新增 Policy 是否定义输入类型、状态和边界。
- [ ] 新增 Policy 是否有测试覆盖窗口未满、无效值、重复值等边界。

## 8. `write-app-bootstrapper`

### Frontmatter

```yaml
---
name: write-app-bootstrapper
description: "编写 MediatorRuntime 应用启动结构。用于创建或调整 main.cpp、ModelBootstrapper、AppContext AddComponent 启动顺序、Logger tag、全局 qRegisterMetaType<T>() 注册、顶层 View 创建，保持 main.cpp 只做应用壳且 ViewModel 不由启动器创建。"
---
```

### 触发场景

- 从零设置程序启动。
- 新增顶层 Model 或后台服务启动。
- 需要集中整理 `main.cpp`。
- 需要放置全局自定义类型注册。
- 需要创建或调整 `ModelBootstrapper`。

### 输入

- 顶层 Model 清单。
- 启动参数和启动顺序。
- 自定义类型注册清单。
- 顶层 View 类型。
- Logger tag。

### 输出

- `main.cpp` 启动流程。
- `ModelBootstrapper.h/.cpp`。
- `RegisterCustomMetaTypes()` 或等价注册入口。
- 启动顺序说明。

### 不负责

- 创建 ViewModel。
- 创建子 View。
- 编写 Model 业务逻辑。
- 选择 Policy。

### 自查清单

- [ ] `main.cpp` 是否只做应用壳。
- [ ] Model 是否通过 `AppContext::AddComponent<T>()` 托管。
- [ ] ViewModel 是否没有由启动器创建。
- [ ] 自定义类型是否早于 Subscribe/Publish 注册。
- [ ] Logger tag 是否设置清楚。
- [ ] 顶层 View 是否由 main 创建。

## 9. `write-model`

### Frontmatter

```yaml
---
name: write-model
description: "编写 MediatorCore 框架的 BaseModel 子类。用于实现后台业务、设备、数据源、定时器、外部接口、tag handler 映射、Publish 输出、Model 启动子 Model、生命周期和日志规范。应遵循 design-mediator-message 的 tag/type 契约和 design-mediator-policy 的 Policy 决策。"
---
```

### 触发场景

- 新增或修改 Model。
- 增加 Model handler。
- Model 需要启动子 Model。
- Model 发布状态或处理命令。

### 输入

- Model 职责。
- tag/type 契约。
- Policy 决策。
- 启动参数。
- 是否独立线程。

### 输出

- Model 头文件和实现文件。
- `SetupSubscriptions()`。
- handler 映射。
- `ObserveData()` 一行入队/dispatch。
- `initialize()` / `shutdown()`。
- 必要测试建议。

### 不负责

- 创建 View/ViewModel。
- 设计 UI。
- 选择或设计 Policy。
- 定义 tag/type 契约。

### 自查清单

- [ ] 是否继承 `BaseModel`。
- [ ] 构造函数是否只做成员初始化。
- [ ] 订阅和 handler 是否在 `SetupSubscriptions()`。
- [ ] `ObserveData()` 是否只有一行入队/dispatch。
- [ ] handler 第一行是否 `LOG_DEBUG`。
- [ ] 是否没有直接调用 View/ViewModel/其他 Model。
- [ ] 子 Model 是否由 `AppContext` 托管并接收显式参数。

## 10. `write-viewmodel`

### Frontmatter

```yaml
---
name: write-viewmodel
description: "编写 MediatorCore 框架的 BaseViewModel 子类。用于设计 UI 状态、Q_PROPERTY、getter、changed signal、订阅 Model 状态、把用户事件入口转换为 Publish 命令 tag，并禁止直接调用 Model 或 View。应遵循 message 和 policy 契约。"
---
```

### 触发场景

- 新增或修改 ViewModel。
- 新增 UI 状态属性。
- 将用户事件转为命令 tag。
- 订阅 Model 状态并更新 UI 状态。

### 输入

- UI 状态清单。
- View 用户事件清单。
- tag/type 契约。
- Policy 决策。

### 输出

- ViewModel 头文件和实现文件。
- `Q_PROPERTY`、getter、signal。
- `SetupSubscriptions()`。
- handler 映射。
- 每个订阅 tag 对应的私有 handler 函数。
- 状态更新方法。
- 用户事件入口实现。

### 不负责

- 创建控件。
- 直接操作 View。
- 调用 Model。
- 执行业务或设备操作。

### 自查清单

- [ ] 是否继承 `BaseViewModel`。
- [ ] 属性是否有 READ 和 NOTIFY。
- [ ] setter/update 方法是否避免重复 emit。
- [ ] `SetupSubscriptions()` 是否只包含 `Subscribe(...)` 和 `RegisterHandlers({...})`。
- [ ] `RegisterHandlers()` 是否只做 tag 到私有函数的映射。
- [ ] lambda 是否只转发、不写业务逻辑。
- [ ] 用户事件是否只 Publish 命令 tag。
- [ ] 私有 handler 第一行是否 `LOG_DEBUG`。
- [ ] 是否没有直接调用 Model/View。
- [ ] 是否遵循 tag/type/Policy 契约。

## 11. `write-view`

### Frontmatter

```yaml
---
name: write-view
description: "编写 Qt QWidget/View 层。用于创建控件、布局、嵌套子 View、在 View 内创建并注册 ViewModel、Binding::BindProperty 属性绑定、控件事件转发、Qt 样式表接口 setStyleSheetPath/setCustomStyleSheet，禁止写业务逻辑或直接调用 Model。"
---
```

### 触发场景

- 新增或修改 View。
- 增加控件、布局或子 View。
- 绑定 ViewModel 属性到控件。
- 预留或调整 Qt 样式表接口。
- 连接控件事件到 ViewModel。

### 输入

- ViewModel 类型。
- 控件清单。
- Binding 清单。
- 用户事件清单。
- 样式表配置需求。

### 输出

- View 头文件和实现文件。
- `setupUI()`。
- `setupBindings()`。
- `setupConnections()`。
- ViewModel 创建和 `AppContext::ConnectObserve()`。
- 样式表接口。

### 不负责

- 写业务逻辑。
- 直接调用 Model。
- 创建后台 Model。
- 设计 Policy。

### 自查清单

- [ ] View 是否创建自己的 ViewModel。
- [ ] ViewModel 是否注册到 AppContext。
- [ ] Binding 是否从 ViewModel 到 View。
- [ ] 控件事件是否转发给 ViewModel 公共入口。
- [ ] 是否预留样式表接口。
- [ ] 是否没有业务逻辑和 Model 调用。

## 12. `write-view-style`

### Frontmatter

```yaml
---
name: write-view-style
description: "为 Qt QWidget/View 编写或优化 QSS 样式表。用于根据参考图片、UI 风格描述、现有界面截图、ui-ux-pro-max 或 design-taste-frontend 的建议，生成适配 MediatorCore View 样式表接口的 .qss，覆盖控件 objectName、hover/pressed/disabled/checked/focus 状态，避免业务逻辑和跨层调用。"
---
```

### 触发场景

- 用户提供参考图片，希望提取视觉风格并生成 QSS。
- 用户要求优化现有 Qt Widgets UI。
- 用户已有 `.qss`，需要重构、统一控件状态或补充交互态。
- `write-view` 已经预留 `setStyleSheetPath()` / `setCustomStyleSheet()`，需要生成实际样式表。
- 其他 UI/UX skill 给出视觉方向，需要将方向落成 Qt QSS。

### 输入

- View 类名和主要 `objectName`。
- 控件清单，例如 `QPushButton`、`QLabel`、`QLineEdit`、`QSlider`、`QGroupBox`、`QTableView`。
- 参考图片、截图或风格描述。
- 明暗主题、品牌色、字号、密度和圆角偏好。
- 样式表保存路径，例如 `app/styles/main.qss` 或 `resources/styles/main.qss`。
- 是否只影响某个 View，还是作为全局应用样式。

### 输出

- `.qss` 内容。
- 推荐保存路径。
- 需要设置的控件 `objectName` 清单。
- View 中调用样式接口的示例。
- 覆盖的控件状态说明。
- 参考图片中无法用 QSS 直接实现效果的替代方案。

### 不负责

- 创建 View 控件结构。
- 创建 ViewModel 或 Model。
- 编写业务逻辑。
- 用样式表替代状态机或业务状态。
- 强行复刻 Qt QSS 无法实现的图片效果。

### 自查清单

- [ ] 是否限定作用域，避免全局污染。
- [ ] 是否列出需要设置的 `objectName`。
- [ ] 是否覆盖 hover/pressed/disabled 等状态。
- [ ] 是否避免业务逻辑进入 QSS。
- [ ] 是否说明保存路径和 View 调用方式。
- [ ] 是否区分 QSS 可实现效果和需要代码支持的效果。

## 13. 验收标准

- 每个子 skill 都有独立 frontmatter 草案。
- 每个子 skill 都有触发场景、输入、输出、不负责、自查清单。
- `create-mvvm-project` 明确模板资产、排除清单和项目名替换规则。
- `refactor-to-mvvm-project` 明确现有项目审计、迁移切片、旧行为对照和验证规则。
- Message 与 Policy 明确拆开。
- Model/ViewModel/View 不重复 Message/Policy 的详细设计。
- View 结构编写与 View QSS 样式编写明确拆开。
- 总纲 skill 能路由“增加一个功能”的场景。
