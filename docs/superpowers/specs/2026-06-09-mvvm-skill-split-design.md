# MVVM Skill 拆分设计

**创建日期**：2026-06-09
**状态**：已按用户确认方向编写

## 1. 目标

将当前过重的 `write-mvvm-app` 拆分为“框架整体设计 skill + 专项 skill + 项目模板创建 skill + 现有项目重构 skill”结构，避免一个 skill 同时承载整体架构、项目复制、旧项目审计、Model、ViewModel、View、启动器、Policy、Tag、自定义类型和样式细节。

拆分后应满足：
- 增加完整功能时，先由总纲 skill 判断范围、设计职责和调用专项 skill。
- 单层小改时，只触发对应专项 skill。
- Policy 设计独立成模块，专门处理订阅策略和 replay 语义。
- Tag、自定义类型、Qt 元对象注册独立成模块，专门处理消息契约和类型系统。
- 框架模板复制和新项目初始化独立成模块，专门处理 assets 中的框架模板。
- 现有项目重构独立成模块，专门处理旧项目审计、迁移切片和渐进式 MVVM 化。
- View 样式表独立成模块，专门根据参考图片、截图或 UI/UX 建议输出 Qt QSS。
- 复杂或从零任务仍先走 Superpowers 规格与计划流程。
- 专项 skill 保持短小、明确、可检查。

## 2. Skill 结构

### 2.1 `design-mvvm-framework`

框架总纲/编排器。

职责：
- 判断任务是单层小改还是跨层功能。
- 从需求翻译出可验证目标。
- 拆分 Model、ViewModel、View、Bootstrapper 职责。
- 判断是否需要调用 `design-mediator-message` 设计 tag/type 契约。
- 判断是否需要调用 `design-mediator-policy` 设计订阅策略。
- 设计启动关系：启动器启动哪些 Model，哪些 Model 可启动子 Model。
- 决定应调用哪些专项 skill，以及调用顺序。

不负责：
- 写完整 Model 模板。
- 写完整 ViewModel 模板。
- 写完整 View 模板。
- 写完整 Policy 决策细节。
- 写完整 tag/type 注册细节。
- 塞入所有专项模板。

### 2.2 `design-mediator-policy`

Policy 专项。

职责：
- 根据 tag 语义选择 `AlwaysPolicy`、`AlwaysPolicy(true)` 或 `ValueChangedPolicy`。
- 根据需求设计新的 `ISubscriptionPolicy` 实现，例如中值滤波、均值滤波、节流、防抖、范围过滤等。
- 区分命令、实时状态、可 sticky replay 状态、仅变化通知状态。
- 明确订阅默认值与 replay 行为。
- 为 Model/ViewModel 的订阅设计提供 Policy 决策表。
- 输出每个订阅 tag 对应的 Policy、默认值、是否 replay、选择理由。
- 对新增 Policy 输出类名、状态字段、窗口大小或参数、输入类型约束、线程/重入约束和测试用例。

不负责：
- 定义 tag 命名。
- 注册自定义数据类型。
- 编写 Model/ViewModel 业务 handler。

新增 Policy 设计要求：
- 先确认能否复用现有 Policy；不能复用时再新增实现。
- 明确 Policy 的输入类型，例如 double、int、QVariantList 或自定义类型。
- 明确是否有内部状态，例如滑动窗口、上一次时间戳、累计和。
- 明确状态更新时机：通知前更新、通知后更新，或仅通知时更新。
- 明确边界行为：窗口未满、无效值、类型转换失败、NaN、重复值。
- 新增 Policy 必须有测试覆盖过滤语义和边界行为。

### 2.3 `design-mediator-message`

Tag 与类型契约专项。

职责：
- 设计 tag 命名、发布方、订阅方、数据类型。
- 维护自定义数据类型清单。
- 规定 `QVariant::fromValue()` 使用方式。
- 规定 `Q_DECLARE_METATYPE(TypeName)` 和 `qRegisterMetaType<TypeName>("TypeName")` 注册位置。
- 检查 `Subscribe()` 默认值类型是否与 `Publish()` 实际类型一致。
- 输出可被 Model/ViewModel/Bootstrapper 使用的消息契约表。

不负责：
- 选择 Policy 的业务语义。
- 编写 Model/ViewModel/View 具体类。

### 2.4 `write-model`

Model 专项。

职责：
- 编写 `BaseModel` 子类。
- 订阅、发布、tag handler 映射。
- `ObserveData()` 一行入队/dispatch。
- 每个 handler 第一行 `LOG_DEBUG`。
- 遵循 `design-mediator-policy` 与 `design-mediator-message` 给出的 Policy 和 tag/type 契约。
- Model 按业务启动其他 Model，并传递显式启动参数。

### 2.5 `write-viewmodel`

ViewModel 专项。

职责：
- 编写 `BaseViewModel` 子类。
- 设计 `Q_PROPERTY`、getter、changed signal。
- 订阅 Model 状态并更新 UI 状态。
- `SetupSubscriptions()` 只保留 `Subscribe(...)` 和 `RegisterHandlers({...})`，其中 `RegisterHandlers({...})` 只做 `tag -> 私有函数` 映射。
- 将用户事件入口转换为 `Publish()` 命令 tag。
- 遵循 `design-mediator-policy` 与 `design-mediator-message` 给出的 Policy 和 tag/type 契约。
- 禁止直接调用 Model 或 View。

### 2.6 `write-view`

View 专项。

职责：
- 编写 QWidget/View 类。
- 创建控件、布局、子 View。
- 在 View 内部创建并注册自己的 ViewModel。
- 建立 `Binding::BindProperty()` 和控件事件转发。
- 预留 Qt 样式表接口，例如 `setStyleSheetPath()`、`setCustomStyleSheet()`。

### 2.7 `create-mvvm-project`

项目模板创建专项。

职责：
- 从 skill 的 `assets/framework-template/` 复制 MediatorCore 框架模板到目标目录。
- 替换项目名，例如 CMake `project(...)`、应用名或 README 标题。
- 可选包含 demo、tests、modbus reference。
- 排除 `.git/`、`build/`、`outputs/`、`.cache/`、编译产物和会话产物。
- 创建完成后提示下一步使用 `design-mvvm-framework` 设计功能。

不负责：
- 设计具体功能。
- 编写 Model/ViewModel/View。
- 选择 Policy。

### 2.8 `write-app-bootstrapper`

启动专项。

职责：
- 编写 `main.cpp`。
- 编写 `ModelBootstrapper`。
- 通过 `AppContext::AddComponent<T>()` 启动顶层 Model。
- 放置全局自定义类型注册函数。
- 设置 Logger tag、顶层 View 启动顺序。
- 保持 `main.cpp` 只做应用壳。

### 2.9 `write-view-style`

View 样式表专项。

职责：
- 根据参考图片、截图、风格描述或 UI/UX skill 建议编写 Qt QSS。
- 输出 `.qss` 内容、保存路径、控件 `objectName` 清单和 View 调用示例。
- 覆盖 normal、hover、pressed、disabled 等关键控件状态，必要时覆盖 checked、focus。
- 判断参考效果中哪些能用 Qt QSS 实现，哪些需要 View 代码或绘制逻辑支持。
- 保持样式只影响 View 视觉，不进入业务逻辑、Model 或 ViewModel。

不负责：
- 创建 View 控件结构。
- 创建 ViewModel 或 Model。
- 用样式表表达业务状态。

### 2.10 `refactor-to-mvvm-project`

现有项目重构专项。

职责：
- 阅读现有 Qt/C++ 项目，审计入口、View、业务逻辑、数据流、信号槽、全局状态和跨层调用。
- 输出旧架构到 MediatorCore MVVM 架构的目标拆分。
- 识别哪些代码迁移到 Model、ViewModel、View 和 Bootstrapper。
- 将旧信号槽/回调链路映射为 Mediator tag/type 和 Policy。
- 制定按功能闭环推进的迁移切片，禁止一次性大爆炸式重写。
- 根据切片调用 `design-mediator-message`、`design-mediator-policy`、`write-app-bootstrapper`、`write-model`、`write-viewmodel`、`write-view` 和 `write-view-style`。

不负责：
- 从零创建新项目；从零创建使用 `create-mvvm-project`。
- 跳过审计直接重写项目。
- 删除未验证的旧逻辑。

## 3. “增加一个功能”时的流程

当用户说“增加一个功能”时，默认先进入 `design-mvvm-framework` 判断范围。

### 3.1 单层小改

如果确认只涉及单层：
- 只创建新项目骨架：调用 `create-mvvm-project`。
- 只做已有项目 MVVM 重构规划或迁移：调用 `refactor-to-mvvm-project`。
- 只改 View：调用 `write-view`。
- 只改 View 样式表：调用 `write-view-style`。
- 只改 ViewModel：调用 `write-viewmodel`。
- 只改 Model：调用 `write-model`。
- 只改启动顺序：调用 `write-app-bootstrapper`。
- 只改 Policy 选择：调用 `design-mediator-policy`。
- 只改 tag 或自定义类型：调用 `design-mediator-message`。

### 3.2 跨层功能

如果功能涉及两层以上，或需求不清楚，必须先走总纲设计。

流程：
1. 明确功能目标和验收标准。
2. 判断涉及哪些层：Model、ViewModel、View、Bootstrapper、Policy、Message。
3. 调用 `design-mediator-message` 列出 tag 流：发布方、订阅方、数据类型、自定义类型注册。
4. 调用 `design-mediator-policy` 为每个订阅选择 Policy 和 replay 语义。
5. 确定启动关系：是否需要启动器新增 Model，是否有 Model 启动子 Model。
6. 决定 Model/ViewModel/View/Bootstrapper 专项 skill 调用顺序。
7. 执行专项 skill。
8. 构建、测试或做行为验证。
9. 用总纲自查跨层关系是否合规。

推荐调用顺序：
1. `create-mvvm-project`（仅从零创建新项目时）
2. `refactor-to-mvvm-project`（仅改造已有项目时）
3. `design-mvvm-framework`
4. `design-mediator-message`
5. `design-mediator-policy`
6. `write-app-bootstrapper`（如需要新增启动或全局注册）
7. `write-model`
8. `write-viewmodel`
9. `write-view`
10. `write-view-style`（如需要根据参考图片、截图或风格方向生成 QSS）
11. 验证与总纲自查

### 3.3 从零创建程序或复杂需求

必须先走 Superpowers 规格与计划流程。

规格至少覆盖：
- 组件职责。
- 启动顺序。
- tag 清单。
- 自定义类型注册。
- Policy 与 replay 语义。
- ViewModel 属性。
- View 结构、样式接口与 QSS 样式表。
- 验证方式。

## 4. 各 skill 输入/输出契约

### 4.1 项目创建输出

`create-mvvm-project` 输出：
- 新项目目录。
- 使用的模板版本或来源路径。
- 是否包含 demo/tests/modbus。
- 已替换的项目名和应用名。
- 被排除的目录和产物清单。
- 下一步建议调用的 skill。

### 4.2 总纲输出

`design-mvvm-framework` 输出：
- 功能目标与验收标准。
- 涉及层级。
- 需要调用的专项 skill 列表。
- 专项 skill 调用顺序。
- 跨层约束自查清单。

### 4.3 Message 输出

`design-mediator-message` 输出：
- tag 名称。
- 发布方。
- 订阅方。
- QVariant 类型。
- 自定义类型定义位置。
- `Q_DECLARE_METATYPE` 位置。
- `qRegisterMetaType<T>()` 注册位置。
- `Subscribe()` 默认值示例。

### 4.4 Policy 输出

`design-mediator-policy` 输出：
- tag 名称。
- 使用已有 Policy 或新增 Policy。
- 默认值。
- 是否 replay last value。
- 选择理由。
- 需要测试的通知行为。
- 若新增 Policy：类名、参数、内部状态、类型约束、边界行为、测试清单。

### 4.5 View 样式输出

`write-view-style` 输出：
- `.qss` 内容。
- 推荐保存路径。
- 需要设置的 View 和控件 `objectName` 清单。
- View 中调用 `setStyleSheetPath()` 或 `setCustomStyleSheet()` 的示例。
- 已覆盖的控件状态。
- Qt QSS 无法直接实现效果的替代方案。

### 4.6 现有项目重构输出

`refactor-to-mvvm-project` 输出：
- 现状架构摘要。
- MVVM 违规点清单。
- 旧类到目标 Model/ViewModel/View/Bootstrapper 的拆分表。
- 旧信号槽/回调到 Mediator tag 的迁移映射。
- tag/type 和 Policy 初稿。
- 分阶段迁移计划。
- 每个迁移切片的验证方式和剩余风险。

## 5. 框架模板资产

`create-mvvm-project` 应携带模板资产：

```
create-mvvm-project/
  SKILL.md
  scripts/
    create_project.py
  assets/
    framework-template/
      core/
      app/
      ext/
      model/
      demo/
      tests/
      CMakeLists.txt
      CMakePresets.json
      README.md
      LICENSE
```

模板必须排除：
- `.git/`
- `build/`
- `outputs/`
- `.cache/`
- `*.obj`
- `*.pdb`
- `*.exe`
- `*.lib`
- `*.ilk`
- 临时日志、数据库和会话产物

## 6. 迁移现有 `write-mvvm-app`

推荐迁移方式：
- 将 `write-mvvm-app` 重命名或改写为 `design-mvvm-framework`。
- 从 `write-mvvm-app` 中移出 Model/ViewModel/View/Bootstrapper/Policy/Message 详细模板。
- 将细节模板分别迁入专项 skill。
- 保留总纲自查清单，只检查跨层设计和专项调用顺序。

## 7. 验收标准

- 存在 10 个 skill：`create-mvvm-project`、`refactor-to-mvvm-project`、`design-mvvm-framework`、`design-mediator-policy`、`design-mediator-message`、`write-model`、`write-viewmodel`、`write-view`、`write-view-style`、`write-app-bootstrapper`。
- 每个 skill 的 frontmatter 只包含 `name` 和 `description`。
- `create-mvvm-project` 能从模板创建新项目，并排除构建和版本控制产物。
- `refactor-to-mvvm-project` 能为已有项目输出审计结果、迁移切片和验证计划。
- 总纲 skill 能清楚说明“增加功能”时如何分流。
- 专项 skill 不重复大段总纲内容。
- 简单单层任务可以只触发专项 skill。
- 跨层任务由总纲 skill 先设计，再调用 Message、Policy 和代码专项 skill。
- Policy 与 Tag/类型注册互不混杂。
- View 结构编写与 View QSS 样式编写互不混杂。
