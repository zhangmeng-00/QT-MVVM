# MVVM Skills Pack

面向 Qt/C++ 的 Mediator + MVVM 框架 skills 包，适配 Codex、Claude Code、OpenCode 等支持 `SKILL.md` 的 AI 开发工具。

这个包的目标不是让 AI “多写代码”，而是让 AI 在写代码前先把职责、消息、启动顺序、验证方式想清楚，再按 Model / ViewModel / View / Bootstrapper 的边界落地。

## 特性

- 13 个核心 MVVM skills：覆盖新项目创建、旧项目重构、消息契约、Policy、启动器、Model、ViewModel、View（Widgets 与 QML 双轨）、QSS、QML 绑定设计与 QML 主题化。
- 8 个 governance skills：约束大型程序从设计、计划、实现、验证、审查到复盘的完整流程。
- 2 个可选 UI companion skills：用于 UI/UX 建议和视觉风格优化。
- 内置 Qt/C++ MVVM 框架模板（Widgets 与 QML 双变体）：`create-mvvm-project` 可复制 `assets/framework-template/` 创建 Widgets 项目，或加 `--qml` 复制 `assets/framework-template-qml/` 创建 QML 项目。
- 多工具安装脚本：Codex、Claude Code、OpenCode 均可一键安装。

## 目录结构

```text
mvvm-skills-pack/
  skills/
    core/          # MVVM 核心技能
    governance/    # 大型程序 AI 约束与流程技能
    companions/    # 可选 UI/UX 辅助技能
  install/
    codex/
    claude-code/
    opencode/
  MANIFEST.md
  README.md
```

## 安装

建议先单独安装 Superpowers。此包会引用 Superpowers 的规格、计划和验证流程，但不内置 Superpowers，方便不同机器维护自己的版本。

### Codex

```powershell
.\install\codex\install.ps1
```

如果 PowerShell 策略拦截脚本，使用：

```powershell
powershell -ExecutionPolicy Bypass -File .\install\codex\install.ps1
```

默认安装到：

```text
%USERPROFILE%\.codex\skills
```

如果设置了 `CODEX_HOME`，会安装到：

```text
%CODEX_HOME%\skills
```

安装后需要新开一个 ChatGPT/Codex 任务，必要时重启应用，技能列表才会重新加载。

### Claude Code

```powershell
.\install\claude-code\install.ps1
```

默认安装到：

```text
%USERPROFILE%\.claude\skills
```

项目级安装：

```powershell
.\install\claude-code\install.ps1 -Destination "D:\path\to\project\.claude\skills"
```

### OpenCode

```powershell
.\install\opencode\install.ps1
```

默认安装到：

```text
%USERPROFILE%\.config\opencode\skills
```

如果设置了 `XDG_CONFIG_HOME`，会安装到：

```text
%XDG_CONFIG_HOME%\opencode\skills
```

项目级安装：

```powershell
.\install\opencode\install.ps1 -Destination "D:\path\to\project\.opencode\skills"
```

## 安装选项

只安装核心 MVVM skills：

```powershell
.\install\codex\install.ps1 -CoreOnly
.\install\claude-code\install.ps1 -CoreOnly
.\install\opencode\install.ps1 -CoreOnly
```

安装 core + governance，跳过 UI companion：

```powershell
.\install\codex\install.ps1 -NoCompanions
.\install\claude-code\install.ps1 -NoCompanions
.\install\opencode\install.ps1 -NoCompanions
```

安装 core + companions，跳过 governance：

```powershell
.\install\codex\install.ps1 -NoGovernance
.\install\claude-code\install.ps1 -NoGovernance
.\install\opencode\install.ps1 -NoGovernance
```

## 推荐使用流程

### 从零设计大型程序

```text
$project-design
$project-planning
$design-mvvm-framework
$design-mediator-message
$design-mediator-policy
$write-app-bootstrapper
$write-model
$write-viewmodel
$write-view
$project-verification
```

### 创建新项目骨架

```text
$create-mvvm-project
```

创建完成后再使用：

```text
$design-mvvm-framework
```

### 创建 QML 项目骨架

```text
$create-mvvm-project --qml
```

QML 模板的 Qt Charts 窗口使用 QApplication、Qt Widgets 与 QQmlApplicationEngine，根窗口在 Main.qml，Logger 可选。创建完成后再使用：

```text
$design-mvvm-framework
```

### 重构已有 Qt/C++ 项目

```text
$refactor-to-mvvm-project
```

该 skill 会先审计旧项目，再分阶段迁移，避免一次性大爆炸式重写。

### Widgets 渐进迁移到 QML

已有 Widgets 项目需要渐进迁移到 QML 时，走 `$refactor-to-mvvm-project`，按页面级替换或 `QQuickWidget` 混入方式分阶段进行，避免一次性全量重写；每页迁移后复用同一份 EventIds 与虚方法契约，Widgets 与 QML 可并存。

### 新增一个跨层功能（Widgets）

```text
$design-mvvm-framework
$design-mediator-message
$design-mediator-policy
$write-model
$write-viewmodel
$write-view
```

### 新增一个跨层功能（QML）

```text
$design-mvvm-framework
$design-mediator-message
$design-mediator-policy
$write-app-bootstrapper
$write-model
$write-viewmodel
$write-qml-view
$design-qml-binding
$write-qml-style
$project-verification
```

QML 路径与 Widgets 同源：事件通道一律走 `BaseViewModel` 基类虚方法 + 集中定义的 EventIds，数据通道走具体 ViewModel 的 Q_PROPERTY 声明式绑定。

### 优化 Qt Widgets 样式

```text
$write-view-style
```

可配合：

```text
$ui-ux-pro-max
$design-taste-frontend
```

### 优化 QML 主题

```text
$write-qml-style
```

可配合：

```text
$ui-ux-pro-max
$design-taste-frontend
```

## Skill 分组

### Core

| Skill | 用途 |
| --- | --- |
| `create-mvvm-project` | 从框架模板创建新的 Qt MVVM 项目 |
| `refactor-to-mvvm-project` | 将已有 Qt/C++ 项目分阶段重构为 MVVM |
| `design-mvvm-framework` | 做跨层功能总纲设计和 skill 编排 |
| `design-mediator-message` | 设计 tag、QVariant 类型和 Qt 元对象注册 |
| `design-mediator-policy` | 选择或设计 Always / ValueChanged / replay / filter Policy |
| `write-app-bootstrapper` | 编写应用层 Bootstrap.h/.cpp、main.cpp 生命周期、AppContext 组件注册和全局注册 |
| `write-model` | 编写 BaseModel 子类和 tag -> 私有 handler 映射 |
| `write-viewmodel` | 编写 BaseViewModel、Q_PROPERTY、命令发布和状态订阅 |
| `write-view` | 编写 QWidget/View、控件、绑定、事件转发和样式接口 |
| `write-view-style` | 编写或优化 Qt QSS 样式表 |
| `write-qml-view` | 编写 QML View（.qml）：声明式绑定、基类虚方法事件转发、样式接口 |
| `design-qml-binding` | 决策 QML 绑定模式：声明式绑定 / Connections / C++ ViewModel / Bridge（仅系统服务） |
| `write-qml-style` | QML 主题化：Material/Universal、Palette 单例、自定义控件样式 |

### Governance

| Skill | 用途 |
| --- | --- |
| `project-design` | 大型程序设计前置约束 |
| `project-planning` | 把任务写成可验证阶段计划 |
| `project-mvvm-contract` | 检查 MVVM 分层红线 |
| `project-message-design` | 约束 tag/type/policy 契约先行 |
| `project-implementation` | 约束代码实现阶段 |
| `project-verification` | 完成前强制验证证据 |
| `project-review` | 以问题优先方式做审查 |
| `project-retrospective` | 把用户纠正和失败经验沉淀到文档 |

### Companions

| Skill | 用途 |
| --- | --- |
| `ui-ux-pro-max` | UI/UX 搜索型设计建议 |
| `design-taste-frontend` | 前端审美、反模板化和界面优化建议 |

## 核心架构约束

- `main.cpp` 只做应用壳。
- 应用 target 内的 `Bootstrap.h/.cpp` 集中装配全局 Model；它不放入 `app/`，不创建 View/ViewModel，也不关闭 `AppContext` 或 Mediator。
- `main.cpp` 在 Widgets View 创建或 QML 加载前调用 `Bootstrap::InstallAll(ctx)`，在 `app.exec()` 返回后调用 `Bootstrap::Shutdown(ctx)`。
- Model 由 Bootstrap 通过 `AppContext` 启动和托管；`AppContext::RemoveComponent()` 停止投递，并在组件所属线程执行关闭钩子与析构。Shutdown 在组件所属线程按反向顺序关闭资源，再移除组件并清空装配状态，以支持再次安装。
- QML 加载失败分支先执行 `Bootstrap::Shutdown(ctx)` 再返回。QML 模板默认不安装 Logger 或日志持久化；需要日志时显式启用 LoggingCore，并由 AppContext 托管和注入 Logger。
- View 由 `main.cpp` 或父 View 创建。
- Widgets 默认创建并接入自己的 VM；借用共享 VM 时由所有者负责接入与注销。QML 引擎持有页面实例化的 VM。
- ViewModel 不由启动器统一创建。
- Model 不直接调用 View/ViewModel。
- ViewModel 不直接调用 Model/View。
- View 不写业务逻辑，不直接调用 Model。

### View 事件契约（View → ViewModel 双通道）

- **事件通道**：View（Widgets/QML）只调用 `BaseViewModel` 的 `Q_INVOKABLE virtual` 事件虚方法（`onClicked` / `onValueChanged` 等），由具体 ViewModel 子类 override 处理；禁止 View 调用 `start()` / `stop()` 等子类业务语义方法。
- **数据通道**：具体 ViewModel 的 `Q_PROPERTY` / signal 单向流向 View；Widgets 连接子类特有 signal 或读取子类属性时，仅允许局部 `qobject_cast`，不得把成员重新定义为具体类型。
- **senderId**：是 View 内部 UI 事件来源的稳定标识，不是 Mediator tag，也不是业务状态。必须集中定义在 EventIds 契约中（C++ `SineViewEventIds::StartButton` / QML `SineViewEventIds.startButton`），Widgets 与 QML 复用同一份定义，禁止在 `.cpp` / `.qml` 散落裸字符串。
- **QML 红线**：QML View 不得直接调用 Model；QML/JS 不写业务逻辑；`QmlMediatorBridge` 仅限明确允许的系统级服务，业务 Topic 必须经 ViewModel 转发。

### Mediator 消息载荷类型优先级

- Qt 基础类型（`bool` / `int` / `double` / `QString` / `QColor` / `QByteArray`）→ `QVariantMap` → `QVariantList` → 自定义类型。
- 自定义类型仅在通用类型无法清晰表达时准入，且必须 `Q_DECLARE_METATYPE`、必要时 `qRegisterMetaType<T>()`，并在消息契约中说明准入理由。
- 自定义类型发布到 Mediator 前必须注册到 Qt 元对象系统。
- Model 可以在所属线程创建定时器。订阅与映射使用 `Subscribe(...)` 和 `RegisterHandlers({...})`；handler 映射的 lambda 只转发到私有函数。
- `BaseViewModel::SetupSubscriptions()` 同样只做 `Subscribe(...)` 和 `RegisterHandlers({...})`；基类通过 Enqueue/Drain 按 tag 分发，派生类不重写 `ObserveData`。

## 生成与验证

从包根目录运行（第二个工程使用同一脚本，加 `--qml` 并换一个空目录）。Windows Qt 5.15.2 Qt Charts 示例同时需要 Widgets；QML 还需要 Quick、Quick Controls 2 和 QtCharts 的 QML 导入。将所选 Qt 的 bin 加入当前进程 PATH。

```powershell
python skills/core/create-mvvm-project/scripts/create_project.py --name Wave --target ./Wave --include-demo --include-tests
cmake -S Wave -B Wave-build -G "Visual Studio 16 2019" -A x64 "-DCMAKE_PREFIX_PATH=C:/Qt/5.15.2/msvc2019_64" -DMEDIATOR_BUILD_TESTS=ON
cmake --build Wave-build --config Debug
ctest --test-dir Wave-build -C Debug --output-on-failure
./Wave-build/demo/sinewave/Debug/SinewaveDemo.exe
```

窗口中点击启动，观察状态和正弦曲线，再点击停止。维护模板时，在框架仓运行 scripts/verify_template_sync.py 核对两套 core/app；运行 scripts/verify_skill_templates.py --strict 检查文档片段，再从待分发目录重新生成两个工程验收。

## 分发校验

框架仓库随提交提供 dist/mvvm-skills-pack.zip。解压后根目录含 README.md、MANIFEST.md、install 和 skills。在独立分发仓下载相同版本时，可从固定提交页面下载源码 ZIP；进入其外层目录后使用同一安装命令。复核两个仓库时，以框架提交的 dist/mvvm-skills-pack tree 对比独立提交根 tree。

## 兼容性说明

- Codex、Claude Code、OpenCode 都可以读取包含 `SKILL.md` 的 skill 目录。
- Codex 会使用 `agents/openai.yaml` 作为 UI 元数据。
- Claude Code 和 OpenCode 可以安全忽略 `agents/openai.yaml`。
- OpenCode 原生目录为 `.opencode/skills` 或全局 `.config/opencode/skills`。

## License

建议随 GitHub 仓库一起发布项目 license。若直接发布本仓库内容，可沿用根目录 `LICENSE`。
