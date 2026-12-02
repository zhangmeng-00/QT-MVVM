# TODO

## 2026-12-02 · 发布 12 月框架

- [x] 核对双方提交及目录，以 12 月文件树解决重复路径。
- [x] 比对来源与合并候选的干净构建和测试。
- [x] 复核双父提交与发布内容。详见 [CHG-20261202-001](tracking/changes/CHG-20261202-001.md)。

评审通过。合并候选全套 10/10，来源基线 9/10；BootstrapTests 的对照结果见变更记录。

## 长期追踪入口（2026-09-17 起）

- 总台账与规则：[长期追踪计划](superpowers/plans/2026-09-17-framework-traceability.md)。
- 当前批次：[CHG-20261023-001](tracking/changes/CHG-20261023-001.md)，关联 FW-020；状态以总台账为准。
- [x] FW-000：基线四文档已提交 e3ebbde；关闭事件随下一次授权提交保存。
- [x] FW-020：已验证待提交；最小配置 5/5、全模块 8/8、两模板各 2/2，Bootstrap 四例独立通过。日常回归使用 ctest -L functional；普通 ctest 仍运行两组。已有线程警告保留给 FW-002/FW-003。
- [ ] FW-005：修复可选模块构建矩阵。验证：Core-only、Binding-only、QML-only 等独立配置构建。
- 后续按总台账阶段 C～G 推进，每批先建 CHG；不在本文件重复维护全部任务状态。
- 下方历史勾选原样保留，只代表历史记录；涉及长期任务时按当前源码与证据重新验收。

## 当前任务（核心边界与可选日志拆分）
- [x] 日志关闭时 Core/Runtime/核心测试/Sinewave Widgets Demo 可构建。
- [x] LoggingCore-only 与 LoggingUi 自动启用 Core 的配置可构建。
- [x] Core 与 Runtime 活动源码不再引用 Logger/LogEntry，活动构建无 Modbus。
- [ ] 同步 Widgets/QML 项目模板与 skills，移除旧 Logger 单例和 LOG_* 宏。
- [ ] 完成 Logger 生命周期专项测试、QML 矩阵和最终全量验证。

## 当前任务（BaseViewModel 队列分发与 Model 生命周期修复）
- [x] 为 BaseViewModel 增加与 BaseModel 一致的线程安全队列分发；验证事件可在所属线程执行且排队失败可恢复。
- [x] 修复 BaseModel/BaseViewModel 生命周期边界；验证 initialize 幂等、shutdown 后拒绝新消息、未知 tag 可诊断。
- [x] 补充并运行定向测试及 Debug 构建；BaseViewModelTests 与 ModbusModuleTests 通过，SinewaveDemoTests 因运行时退出码 -2147483645 未通过。

## 当前任务（修复 Mediator sticky replay 语义）
- [x] 明确可验证目标：晚订阅的 sticky 订阅者（AlwaysPolicy(true)）必须收到订阅前同 typeName+tag 的最后一次发布值，无论发布时有无订阅者在场
- [x] 阅读 Mediator/Topic/Policy/测试，确认旧语义缺陷：`OnPublish` 只在无订阅者时写 `m_stateCache`；`OnSubscribe` 从不 replay
- [x] RED：重写 `tests/TopicPolicyTests.cpp::stickySubscriberReplaysValuePublishedBeforeSubscription`（覆盖"发布时无订阅者"与"发布时有订阅者在场"两场景），新增非 sticky 门控测试，确认红灯
- [x] GREEN：按方案A（无订阅者缓存 + 新订阅者 replay）修改 `core/mediator/Mediator.cpp`，`OnPublish` 始终写 cache、`OnSubscribe` 对 sticky 订阅者 replay cache 值（仅 Mediator 层实现，不动 Topic）
- [x] 回归：完整 `ctest` 4 个测试套件全部通过
- [x] 更新 todo 记录并追加经验教训

## 评审（修复 Mediator sticky replay 语义）
- 根因：`Mediator::OnPublish` 采用 `if (!topic || !topic->HasSubscriber())` 分支——无订阅者时才写 `m_stateCache`，有订阅者时直接 `topic->Notify(value)` 不更新 cache；`Mediator::OnSubscribe` 又从不从 cache replay。两条缺陷叠加导致晚订阅的 sticky 订阅者永远拿不到发布前历史值。
- 修改范围：仅 `core/mediator/Mediator.cpp`（`OnPublish` 改为始终写 `m_stateCache[typeName][tag] = value` 后再按需 Notify；`OnSubscribe` 在 `policy->ShouldReplayLastValue()` 为真时从 cache 读取并 QueuedConnection 投递给新订阅者）+ `tests/TopicPolicyTests.cpp`（重写 sticky replay 测试并新增非 sticky 门控测试）。Topic 层未改动（`Topic::m_lastValue` 为死缓存，按 audit 建议不参与 replay）。
- 验证证据：
  - 红灯：`ctest -R TopicPolicyTests` 失败，`stickySubscriberReplaysValuePublishedBeforeSubscription` 断言 `received.size()==1` 实际为 0。
  - 绿灯：`ctest -R TopicPolicyTests` 通过（6 用例全过，1.08s）。
  - 完整回归：`ctest --test-dir build/vs2019-x86 -C Debug --output-on-failure` 4/4 通过（TopicPolicyTests、MediatorBenchmark、ModbusModuleTests、SinewaveDemoTests）。
- 剩余风险：sticky replay 值经 QueuedConnection 投递到订阅者线程；同一 Mediator 线程内按投递顺序 FIFO，晚订阅 replay 先于后续发布到达，未发现竞态。
## 当前任务（修复 ChatGPT/Codex MVVM skills 安装后不生效）
- [x] 明确可验证目标：MVVM skills 安装到 ChatGPT/Codex 可发现的 skills 目录，`SKILL.md` 能被技能发现器解析
- [x] 检查安装脚本、目标目录和当前已安装技能清单
- [x] 定位“ps1 没作用”的真实原因：确认是目录未复制、目标错误、重复技能，还是 `SKILL.md` 编码/frontmatter 问题
- [x] 修复分发包与全局安装版，使 `SKILL.md` 第一字节为 `---`，并处理旧 `taste-skill` 重复目录
- [x] 重新运行 Codex/ChatGPT 安装流程并验证 20 个技能目录、frontmatter、无 BOM、无重复 skill name
- [x] 重新生成 zip，更新任务记录和经验规则
- [x] 交付使用方式：说明需要新开任务或重启 ChatGPT/Codex 后技能才会出现在可用列表

## 评审（修复 ChatGPT/Codex MVVM skills 安装后不生效）
- 根因：MVVM 包内 `SKILL.md` 带 UTF-8 BOM，全局安装版出现双 BOM，导致 ChatGPT/Codex 技能发现器无法把文件头识别为 `---` frontmatter；同时旧目录 `taste-skill` 与新目录 `design-taste-frontend` 声明了同一个 skill name。
- 修改范围：三套安装脚本新增安装后去 BOM 规范化；分发包内 20 个 `SKILL.md` 和 18 个 `agents/openai.yaml` 去 BOM；README 补充 PowerShell 执行方式和刷新说明；重新生成 `dist/mvvm-skills-pack.zip`；全局安装到 `C:\Users\89233\.codex\skills`。
- 安装处理：已将旧 `C:\Users\89233\.codex\skills\taste-skill` 移到 `%TEMP%\mvvm-skills-stale-backup\taste-skill-20260811-111118`，避免重复 skill name。
- 验证证据：全局安装目录包含 20 个 MVVM skills；关键 `SKILL.md` 前三个字节为 `2D 2D 2D`；全局 skills 无重复 frontmatter `name`；包内 20 个 `SKILL.md` 均无 BOM；zip 检查通过，共 141 个条目、20 个 skills；临时 Codex 安装验证通过，安装 20 个 skills 且 `SKILL.md` 均以 `---` 开头。
- 使用说明：当前对话的可用技能列表不一定即时刷新；需要新开 ChatGPT/Codex 任务，必要时重启应用。

## 当前任务（检查并修正 create-mvvm-project 技能命名表述）
- [x] 明确可验证目标：`create-mvvm-project` 不再把 `MediatorCore/MediatorRuntime/MediatorBinding` 当作用户必须理解或框架必须存在的顶层概念
- [x] 核对全局技能、分发包技能、脚本帮助文案和包 README/MANIFEST 中的相关表述
- [x] 最小修改技能说明、OpenAI 元数据和脚本文案，改为“当前 Qt/C++ MVVM 框架模板”
- [x] 重新生成分发包 zip，并同步全局技能与包内技能
- [x] 验证 frontmatter、关键文案、脚本帮助、zip 内容和编码
- [x] 在评审部分记录检查结论、修改范围与剩余风险

## 评审（检查并修正 create-mvvm-project 技能命名表述）
- 检查结论：当前仓库的 CMake target 中确实存在 `MediatorCore`、`MediatorRuntime`、`MediatorBinding`，但 `create-mvvm-project` 技能不应把这些内部构建目标写成用户需求中的顶层框架名称。
- 修改范围：全局 `create-mvvm-project` 技能、分发包内同名技能、`agents/openai.yaml`、`create_project.py` 帮助文案、分发包 README/MANIFEST、`dist/mvvm-skills-pack.zip`、`docs/CHANGELOG.md`、`docs/常见问题.md`。
- 主要修改：对外统一使用“当前 Qt/C++ MVVM 框架模板”，并在技能正文中明确内部 CMake target 只能作为模板实现细节描述。
- 验证证据：frontmatter/关键文案检查通过；`py -3 create_project.py --help` 检查全局与包内脚本均包含新描述；旧组合名称扫描无匹配；zip 检查通过，共 141 个条目、20 个 skills；编码与 BOM 检查通过。
- 剩余风险：本次未重命名源码或模板 CMake target；如果后续希望彻底移除这些 target 名，需要单独做构建级重构设计。

## 当前任务（修复 SinewaveDemo 点击启动后波形图无显示）
- [x] 明确可验证目标：点击“启动”后 `SinewaveDemo` 的 chart 能接收到并显示至少一批 sine/point 数据
- [x] 复核 `SineView`、`SineViewModel`、`SineModel`、`main.cpp` 与 Mediator 连接顺序，定位数据链路断点
- [x] 构造最小可自动验证场景，覆盖启动命令后 ViewModel 是否收到点数据并发出 `pointsChanged`
- [x] 根据根因做最小修复，保持 View 不包含业务计算、Model 不包含 UI 逻辑
- [x] 重新构建并运行相关验证，确认 Demo 数据链路闭环
- [x] 在评审部分记录根因、修改范围、验证证据与剩余风险

## 评审（修复 SinewaveDemo 点击启动后波形图无显示）
- 根因：`AppContext::AddComponent()` 连接 `Observe` 后实际触发的是 `SetupSubscriptions()`，但 `SineModel` 原先只在 `initialize()` 中连接 `QTimer::timeout`；Demo 没调用 `initialize()`，所以点击启动后只发布状态，不会进入 `onTimerTick()` 发布 `sine/point`。
- 修改范围：`SineModel` 将定时器初始化纳入 `SetupSubscriptions()` 路径，并改为在模型所属线程中创建 `QTimer` 指针，避免独立线程 Model 跨线程启动定时器；新增 `SinewaveDemoTests` 覆盖启动命令后发布点数据。
- 验证证据：
  - 红灯：`SinewaveDemoTests` 初始失败，日志显示 `[INFO][SineModel] Signal generation started`，但未观察到 `sine/point`。
  - 绿灯：`ctest --test-dir build/vs2019-x86 -C Debug -R "^SinewaveDemoTests$" --output-on-failure` 通过。
  - Demo 构建：`cmake --build --preset vs2019-x86-debug --target SinewaveDemo` 通过，生成 `build/vs2019-x86/demo/sinewave/Debug/SinewaveDemo.exe`。
  - 完整测试：构建全部测试目标后运行 `ctest --test-dir build/vs2019-x86 -C Debug --output-on-failure`，`SinewaveDemoTests`、`ModbusModuleTests`、`MediatorBenchmark` 通过，`TopicPolicyTests` 的 sticky replay 用例失败。
- 剩余风险：未自动化 GUI 截图验证；原记录的 `TopicPolicyTests::stickySubscriberReplaysValuePublishedBeforeSubscription` 失败已修复（见上方"修复 Mediator sticky replay 语义"评审），完整 CTest 4 个测试套件全部通过。

## 当前任务（修复 SinewaveDemo ViewModel protected 调用构建失败）
- [x] 明确可验证目标：`SinewaveDemo` Debug 构建不再因为 `SineViewModel::onClicked/onValueChanged*` protected 访问失败而中断
- [x] 复现构建失败，确认错误来自 `SineView.cpp` 直接访问 `SineViewModel` 的 protected override
- [x] 采用最小改动修复 View 到 ViewModel 的输入入口调用，不扩大派生类 override 可见性
- [x] 重新构建 `SinewaveDemo` Debug 目标验证修复
- [x] 在评审部分记录根因、修改范围、验证证据与剩余风险

## 评审（修复 SinewaveDemo ViewModel protected 调用构建失败）
- 根因：`BaseViewModel` 将 View 输入事件定义为 public `Q_INVOKABLE`，但 `SineViewModel` 的 override 位于 protected 区域；`SineView` 以 `SineViewModel*` 静态类型直接调用时触发 C++ 访问控制错误。
- 修改范围：仅调整 `demo/sinewave/SineView.cpp` 中 7 个控件事件转发点，改为通过 `BaseViewModel` public 输入入口调用，仍由虚分派执行 `SineViewModel` 的具体处理逻辑。
- 验证证据：
  - 失败复现：`cmake --build --preset vs2019-x86-debug --target SinewaveDemo -- /p:UserRootDir="$PWD\.cache\msbuild-userroot\"` 报 C2248 protected 成员访问错误。
  - 修复验证：同一构建命令通过，生成 `build/vs2019-x86/demo/sinewave/Debug/SinewaveDemo.exe`。
- 剩余风险：本次只验证了 Demo 编译链路；未运行 GUI 人工交互流程。

## 当前任务
- [x] 检查仓库中是否已有 `AGENTS.md`、`docs/todo.md`、`docs/常见问题.md`
- [x] 将用户给出的协作规则整理到项目 `AGENTS.md`
- [x] 将同一套规则同步到全局 `C:\Users\89233\.codex\AGENTS.md`
- [x] 在 `docs/常见问题.md` 中记录“全局规则也必须同步”的经验规则
- [x] 复核文档内容是否覆盖计划、验证、子代理、MVVM 约束与纠错闭环，以及全局同步要求
- [x] 在评审部分记录本次结果与验证证据

## 评审
- 已新增项目级 `AGENTS.md`，并补充说明其与全局 `C:\Users\89233\.codex\AGENTS.md` 的关系。
- 已写入全局 `C:\Users\89233\.codex\AGENTS.md`，内容为面向所有项目的通用规则版本。
- 已更新 `docs/常见问题.md`，记录“影响全局行为的修正必须同步到全局 AGENTS”。
- 验证方式：
  - 读取 `C:\Users\89233\.codex\AGENTS.md`
  - 读取项目 `AGENTS.md`
  - 读取 `docs/todo.md`
  - 读取 `docs/常见问题.md`

## 当前任务（全局安装技能）
- [x] 读取 `using-superpowers` 与 `skill-installer` 技能说明，确认安装流程与工具约束
- [x] 回顾 `docs/常见问题.md` 与现有 `docs/todo.md`，确认本次任务需要先写计划再实施
- [x] 将本次“从 GitHub 全局安装技能”的执行计划写入 `docs/todo.md`
- [x] 运行上游官方安装流程：全局安装 `uipro-cli`，再生成 Codex 技能并复制到 `$CODEX_HOME/skills`
- [x] 验证技能目录已写入 `$CODEX_HOME/skills`，并在评审部分记录证据

## 评审（全局安装技能）
- 由于仓库当前不提供现成的 `.codex/skills/ui-ux-pro-max` 目录，改为遵循其 README 中的官方 CLI 安装路径。
- 已全局安装 `uipro-cli`，并使用 `uipro init --ai codex --offline` 在临时目录生成 Codex 技能文件。
- 已将生成结果复制到 `C:\Users\89233\.codex\skills\ui-ux-pro-max`。
- 验证证据：
  - CLI 输出 `Installed folders: + .codex` 与 `UI/UX Pro Max installed successfully!`
  - 目标目录下已存在 `SKILL.md`、`data/`、`scripts/` 等文件

## 当前任务（源码与文档一致性审查）
- [x] 回顾项目规则、`docs/常见问题.md` 与现有 `docs/todo.md`，确认本次需要计划流程
- [x] 梳理 README、架构文档、规格/计划文档中的框架说明与承诺
- [x] 阅读核心源码，核对 Mediator、Topic、Observe、Actor、Policy、Binding、Model/ViewModel、AppContext、Bootstrap 的实际行为
- [x] 对比文档与源码，记录不一致、过时说明和潜在误导点
- [x] 检查框架漏洞：线程安全、生命周期、MVVM 分层、依赖注入、错误处理、测试覆盖和构建配置
- [x] 汇总后续可扩展方向，并按优先级给出建议
- [x] 补充评审结果、验证方式和边界说明

## 评审（源码与文档一致性审查）
- 审查范围：`README.md`、`docs/MediatorMVAQt 架构文档.md`、`docs/superpowers/specs/`、`docs/superpowers/plans/`、`core/`、`app/`、`model/`、`viewmodel/`、`view/`、`CMakeLists.txt`、`CMakePresets.json`。
- 源码现状要点：
  - `Mediator` 在独立线程中运行，通过 `QMutex` 保护 topic/state cache，并以 `value.typeName() + tag` 建立双层 Topic 索引。
  - `Topic` 使用 `QPointer<Observe>`、订阅者快照和 `Qt::QueuedConnection` 分发消息；Policy 比较的是 Topic 级上一值。
  - `ActorObserve` 通过 `handleData()` 投递到对象所属线程，文档中“拦截 OnDataReceived”的说法不够准确。
  - `AppContext::ConnectObserve()` 先把 Observe 接入 Mediator，再调用 `SetupSubscriptions()`；构造函数中直接 `Subscribe()` 的模块会早于连接发出订阅信号。
  - `Bootstrap` 当前只创建 User/Sensor/Log/Logger，未组装 ModbusMaster、ModbusModule、配置加载器或工厂。
  - 仓库当前没有 `tests/` 目录，但 CMake 保留 `MEDIATOR_BUILD_TESTS` 开关。
- 主要风险：
  - `PidPressureModule` 在构造函数中订阅命令，若对象尚未 `ConnectObserve()`，订阅信号可能丢失。
  - Sticky state cache 只在已有 sticky subscriber 时缓存；先发布、后 sticky 订阅的场景无法 replay 早期值。
  - `OnUnsubscribe()` 只删除找到的第一个同 tag topic；不同 `typeName` 下同 tag 订阅可能残留。
  - `ModbusMasterModel` 缺少连接状态/error 检查，`m_client` 为空或连接失败时读写路径有崩溃/静默失败风险。
  - `core` 库依赖 `app/Tags.h`、QtWidgets、QtSql，核心框架可复用边界比文档描述更重。
- 文档不一致：
  - README 与架构文档内容高度重复，容易双源漂移。
  - 目录结构写了 `core/view/LogListViewModel.h/cpp`，实际文件在 `core/viewmodel/`。
  - 文档描述 `BaseModel` 是所有业务 Model 基类，但 `SensorModel` 直接继承 `ActorObserve`。
  - 文档承诺 AppContext 是依赖注入容器/支持工厂创建，但当前 `Bootstrap` 直接 `new`，`app/di` 未接入构建。
  - 文档的 Modbus TCP/RTU、配置初始化、日志 `databasePath/maxCount` 说明与当前 Bootstrap/LogModel 实现不完全一致。
- 后续扩展建议：
  - 先补测试骨架：Mediator/Topic sticky、ValueChanged、unsubscribe、Actor 跨线程、AppContext 连接顺序。
  - 将订阅统一收敛到 `SetupSubscriptions()`，禁止构造函数发订阅信号。
  - 统一 Topic key 策略，减少 `typeName + tag` fallback 和退订不精确问题。
  - 拆分 `MediatorCore`：纯消息核心、UI Binding、LogModel/SQLite 分层，降低复用耦合。
  - Modbus 增加连接状态机、错误发布、轮询节流、reply 生命周期保护和寄存器缓存更新策略。
- 验证方式：静态阅读源码与文档、按文件行号核对关键实现；本次未改源码，未运行构建或测试。

## 当前任务（整理架构文档）
- [x] 明确文档边界：保留根目录 `README.md`，删除重复的 `docs/MediatorMVAQt 架构文档.md`
- [x] 按源码修正 README 中 Actor、AppContext、Bootstrap、DI、目录结构、Modbus、日志与测试说明
- [x] 删除重复架构文档，避免双源维护漂移
- [x] 复核 README 不再承诺当前源码未实现的能力
- [x] 记录评审结果与验证方式

## 评审（整理架构文档）
- 已保留根目录 `README.md` 作为唯一架构说明，并删除重复的 `docs/MediatorMVAQt 架构文档.md`。
- 已按源码修正 README：
  - Mediator 当前按 `value.typeName() + tag` 管理 Topic。
  - ActorObserve 实际通过 `handleData()` 投递到对象所属线程。
  - Sticky replay 的缓存前提已补充说明。
  - AppContext/Bootstrap 的 DI、配置消费、Modbus 装配状态已改为“尚未接入/尚未完整消费”。
  - LogModel 的数据库路径和 logging 配置消费状态已按当前实现修正。
  - ModbusMasterModel 改为只描述当前 TCP 实现，并标明未由 Bootstrap 默认创建。
  - 使用示例改为在 `SetupSubscriptions()` 中订阅，避免构造阶段早于 `ConnectObserve()` 发出订阅信号。
  - 目录结构修正 `LogListViewModel` 的实际位置，并移除已删除的重复架构文档路径。
  - 线程模型改为当前 Mediator 独立线程模型。
- 验证方式：
  - `rg` 检查 README 中不再出现旧的 `TCP/RTU`、`command/start`、`core/view/LogListViewModel`、`也在主线程` 等误导性描述。
  - `Test-Path docs/MediatorMVAQt 架构文档.md` 返回 `False`。
  - `git status --short -- README.md "docs/MediatorMVAQt 架构文档.md" docs/todo.md` 确认本次变更范围。

## 当前任务（修复核心框架高优先级问题）
- [x] 明确本轮目标：先补测试骨架，再按 TDD 修复核心消息链中可复现的问题
- [x] 新增 Qt Test 骨架，覆盖 Mediator/Topic/Policy 基础行为
- [x] 写 sticky 订阅者应收到订阅前最后一次发布值的失败测试
- [x] 最小修改 Mediator sticky cache 逻辑，让测试通过
- [x] 继续补充退订精确性测试与修复
- [x] 检查 PidPressureModule 构造阶段订阅问题，并用最小变更收敛到 `SetupSubscriptions()`
- [x] 构建并运行相关测试
- [x] 记录评审结果与验证证据

## 评审（修复核心框架高优先级问题）
- 已新增 `tests/` 测试骨架，并接入 `MEDIATOR_BUILD_TESTS`。
- 已新增 `TopicPolicyTests`：
  - `stickySubscriberReplaysValuePublishedBeforeSubscription` 先失败，证明旧逻辑不会 replay 订阅前发布值。
  - `unsubscribeRemovesAllTypeIndexedSubscriptionsForTag` 先失败，证明旧逻辑只移除第一个 `typeName + tag` topic。
- 已修复 `Mediator`：
  - 发布时始终缓存同类型同 tag 的最近值，支持晚创建 sticky 订阅者。
  - `OnUnsubscribe()` 遍历所有 typeName，清理同 tag 下该 observer 的全部订阅。
- 已新增 `ModbusModuleTests`：
  - `pidPressureModuleRegistersCommandSubscriptionsInSetupSubscriptions` 先失败，证明旧代码在构造函数阶段发订阅，`SetupSubscriptions()` 没有注册命令订阅。
- 已修复 `PidPressureModule`：
  - 构造函数不再 `Subscribe()`。
  - 新增 `SetupSubscriptions()` 注册 `cmd/set_sp` 与 `cmd/set_enable`。
- 已修复测试运行环境：CTest 通过 CMake 注入 Qt bin 到 PATH，避免测试 exe 因运行时 DLL 路径失败。
- 验证证据：
  - `cmake --preset vs2019-x86 -DMEDIATOR_BUILD_TESTS=ON`
  - `cmake --build --preset vs2019-x86-debug --target TopicPolicyTests ModbusModuleTests`
  - `ctest --test-dir build/vs2019-x86 -C Debug --output-on-failure`：2/2 tests passed
  - `cmake --build --preset vs2019-x86-debug --target MediatorMVAQt`：主程序 Debug 构建通过

## 当前任务（加固 ModbusMasterModel 基础防护）
- [x] 明确本轮目标：只处理未启动/空模块导致崩溃的基础防护，不扩展连接状态机
- [x] 为 `writeFloat()` 未调用 `startTcp()` 的场景写失败测试
- [x] 为 `writeBit()` 未调用 `startTcp()` 的场景写失败测试
- [x] 为 `addModule(nullptr)` 场景写失败测试
- [x] 最小修改 `ModbusMasterModel` 的空指针防护
- [x] 构建并运行相关测试
- [x] 记录评审结果与验证证据

## 评审（加固 ModbusMasterModel 基础防护）
- 已新增 `ModbusModuleTests` 覆盖：
  - `writeFloatBeforeStartTcpDoesNotCrash`：先失败，旧实现未启动 TCP 时解引用空 `m_client` 导致 `0xc0000005` 崩溃。
  - `writeBitBeforeStartTcpDoesNotCrash`：验证未启动 TCP 时写 bit 安全返回。
  - `addNullModuleDoesNotCrash`：验证空模块不会被加入并解引用。
- 已最小修改 `ModbusMasterModel`：
  - `writeFloat()` / `writeBit()` 在 `m_client == nullptr` 时告警并返回。
  - `poll()` 在 `m_client == nullptr` 时返回。
  - `addModule(nullptr)` 直接返回。
  - `startTcp()` 重复调用时先停止轮询、断开并释放旧 client，避免覆盖指针。
- 验证证据：
  - `ModbusModuleTests.exe`：6 passed, 0 failed
  - `ctest --test-dir build/vs2019-x86 -C Debug --output-on-failure`：2/2 tests passed
  - `cmake --build --preset vs2019-x86-debug --target MediatorMVAQt`：主程序 Debug 构建通过

## 当前任务（补充 ValueChangedPolicy 测试并收口日志）
- [x] 明确本轮目标：补充 `ValueChangedPolicy` 行为测试，不引入新的生产功能
- [x] 新增测试：首次发布通知，重复值不通知，变化值通知
- [x] 构建并运行完整测试集
- [x] 构建主程序目标
- [x] 更新 `docs/CHANGELOG.md`
- [x] 记录评审结果与验证证据

## 评审（补充 ValueChangedPolicy 测试并收口日志）
- 已在 `TopicPolicyTests` 中新增 `valueChangedPolicySkipsDuplicateValuesAfterInitialNotification`：
  - 首次发布应通知订阅者。
  - 重复发布相同值不应再次通知。
  - 发布变化值应再次通知。
- 已更新 `docs/CHANGELOG.md`，记录 2026-04-29 本轮文档整理、核心修复、Modbus 防护和测试新增。
- 验证证据：
  - `TopicPolicyTests.exe`：5 passed, 0 failed。
  - `ctest --test-dir build/vs2019-x86 -C Debug --output-on-failure`：2/2 tests passed。
  - `cmake --build --preset vs2019-x86-debug --target MediatorMVAQt -- /p:UserRootDir="$PWD\.cache\msbuild-userroot\"`：主程序 Debug 构建通过。
  - 沙箱内 VS 构建需要通过 `/p:UserRootDir=<workspace>/.cache/msbuild-userroot/` 避免读取用户目录下的 MSBuild 属性文件。

## 当前任务（整理 Modbus 测试构建边界）
- [x] 明确目标：让主程序和 `ModbusModuleTests` 共用同一个 Modbus 构建目标，避免测试重复列业务 `.cpp`
- [x] 在根 CMake 中新增 `MediatorModbus` 静态库目标
- [x] 主程序链接 `MediatorModbus`，不再直接编译 Modbus 源文件
- [x] `ModbusModuleTests` 链接 `MediatorModbus`，不再直接编译 Modbus 源文件
- [x] 重新配置并构建测试目标
- [x] 运行完整测试集
- [x] 记录主程序构建验证边界：当前沙箱内 `cmake_autogen` 无法派生 `moc.exe/uic.exe`
- [x] 补充本机 VSCode 构建结果：`MediatorMVAQt` 主程序构建成功
- [x] 更新 `docs/CHANGELOG.md` 和评审记录

## 评审（整理 Modbus 测试构建边界）
- 已新增 `MediatorModbus` 静态库目标，集中编译 `model/modbus` 下的 Modbus 业务实现。
- 已调整主程序目标链接 `MediatorModbus`，避免主程序继续直接列出 Modbus `.cpp`。
- 已调整 `ModbusModuleTests` 链接 `MediatorModbus`，避免测试目标重复编译生产实现。
- 已移除 Modbus 相关类中当前不需要的 `Q_OBJECT`，因为这些类没有声明自有 signal、slot 或 Qt property，仍通过 QObject 基类和新式 connect 使用 Qt 对象能力。
- 验证证据：
  - `cmake --preset vs2019-x86 -DMEDIATOR_BUILD_TESTS=ON`：配置通过。
  - `MediatorModbus` 与 `ModbusModuleTests`：Debug 构建通过。
  - `ctest --test-dir build/vs2019-x86 -C Debug --output-on-failure`：2/2 tests passed。
  - 本机 VSCode 构建 `MediatorMVAQt` 主程序成功；沙箱内失败点属于 CMake autogen 派生 `moc.exe/uic.exe` 的本地沙箱限制。

## 当前任务（验证主程序构建环境边界）
- [x] 明确目标：在不改生产代码的前提下验证 `MediatorMVAQt` 主程序构建是否只受沙箱 autogen 限制影响
- [x] 使用非沙箱构建权限重新执行 `MediatorMVAQt` Debug 构建
- [x] 记录验证结果：两次非沙箱构建审批超时，当前无法取得主程序构建结果
- [x] 根据用户补充的 VSCode 构建结果更新验证结论
- [x] 如仍失败，记录真实编译/链接错误并回到定位流程

## 评审（验证主程序构建环境边界）
- 已两次请求在沙箱外执行 `cmake --build --preset vs2019-x86-debug --target MediatorMVAQt -- /p:UserRootDir="$PWD\.cache\msbuild-userroot\"`。
- 两次请求均为审批超时，未实际取得非沙箱构建结果。
- 用户已补充：使用 VSCode 构建 `MediatorMVAQt` 主程序成功。
- 当前可确认的验证状态：
  - 测试构建与完整 CTest 已通过。
  - 沙箱内主程序构建失败点仍是 CMake autogen 派生 `moc.exe/uic.exe` 被阻止。
  - 本机 VSCode 构建成功后，当前没有暴露后续真实编译/链接错误。

## 当前任务（创建框架 MVVM 编写技能）
- [x] 回顾 `docs/常见问题.md`、已有 Model skill 与框架 README，确认本次是多步骤且涉及架构约束的技能创建任务
- [x] 明确可验证目标：沉淀 View、Model、ViewModel 编写规范，并覆盖更有条理的程序启动方式
- [x] 确认技能范围与安装位置，避免把单一 Model skill 与完整 MVVM 流程 skill 混在一起
- [x] 记录用户补充约束：从零设置程序或复杂需求必须先走 Superpowers 规格与计划流程
- [x] 记录用户补充约束：使用启动器单独启动 Model，View 由 Main/父 View 嵌套启动，View 内部创建 ViewModel
- [x] 记录用户补充约束：Model 可按业务需要启动其他 Model，并把显式启动参数传给被启动方
- [x] 在 `docs/superpowers/specs/` 编写详细规格，明确触发场景、分层边界、模板内容与验证方式
- [x] 用户确认规格后初始化并编写技能目录
- [x] 验证 `SKILL.md` frontmatter、触发描述、中文规则、模板与自查清单
- [x] 在 `docs/todo.md` 记录评审结果与验证证据

## 评审（创建框架 MVVM 编写技能）
- 已新增规格文档：`docs/superpowers/specs/2026-06-09-write-mvvm-app-skill-design.md`。
- 已创建全局技能目录：`C:\Users\89233\.codex\skills\write-mvvm-app`。
- 已写入 `SKILL.md`，规则覆盖：
  - 从零设置程序或复杂需求必须先走 Superpowers 规格与计划。
  - Model、ViewModel、View 的职责边界。
  - `main.cpp` 只做应用壳。
  - `ModelBootstrapper` 通过 `AppContext` 集中启动顶层 Model。
  - View 由 `main.cpp` 或父 View 嵌套启动，View 内部创建并注册 ViewModel。
  - Model 可按业务需要启动其他 Model，并传递显式、最小、可测试的启动参数。
- 已新增模板参考：`C:\Users\89233\.codex\skills\write-mvvm-app\references\mvvm-templates.md`。
- 已修正 `agents/openai.yaml` 编码并写入英文 UI 元数据，避免本地编码导致乱码。
- 验证证据：
  - `quick_validate.py` 已尝试运行，但当前 Python 环境缺少 `yaml` 模块，失败原因为 `ModuleNotFoundError: No module named 'yaml'`。
  - 已执行等价格式检查，结果为 `all_passed=True`。
  - 等价检查覆盖：frontmatter 仅 `name/description`、skill 名称格式、无 TODO 占位、模板引用存在、`agents/openai.yaml` 存在且 default prompt 显式包含 `$write-mvvm-app`、自查清单存在、Model 嵌套启动规则存在、View 创建并注册 ViewModel 规则存在。

## 当前任务（补充 MVVM skill 自定义数据元对象规则）
- [x] 明确可验证目标：`write-mvvm-app` 必须提醒自定义数据类型 Publish 到 Mediator 前注册到 Qt 元对象系统
- [x] 更新 `docs/常见问题.md`，记录用户修正规则
- [x] 更新 `write-mvvm-app/SKILL.md` 与模板参考
- [x] 更新规格文档，补充自定义类型发布约束
- [x] 重新验证 skill 结构与关键规则

## 评审（补充 MVVM skill 自定义数据元对象规则）
- 已补充自定义数据类型发布规则：
  - 自定义类型通过 `QVariant::fromValue()` 发布到 Mediator 前必须 `Q_DECLARE_METATYPE(TypeName)`。
  - 在第一次 `Subscribe()`、`Publish()` 或跨线程 queued delivery 前调用 `qRegisterMetaType<TypeName>("TypeName")`。
  - `Subscribe()` 默认值类型必须与 `Publish()` 实际类型一致，尤其自定义类型要使用 `QVariant::fromValue(TypeName{})`。
- 已在模板中新增 `CustomTypes.h` 和 `RegisterCustomMetaTypes()` 示例。
- 验证证据：
  - `quick_validate.py` 仍因当前 Python 环境缺少 `yaml` 模块失败：`ModuleNotFoundError: No module named 'yaml'`。
  - 已执行等价格式检查，结果为 `all_passed=True`，覆盖 frontmatter、skill 名称、无 TODO、OpenAI 元数据、自定义类型规则、订阅/发布类型一致性检查、自定义类型模板和核心 MVVM 规则。

## 当前任务（补充 MVVM skill View 样式表接口规则）
- [x] 明确可验证目标：`write-mvvm-app` 生成 View 时必须预留 Qt 样式表接口，允许外部配置样式表
- [x] 更新 `docs/常见问题.md`，记录用户修正规则
- [x] 更新 `write-mvvm-app/SKILL.md` 与模板参考
- [x] 更新规格文档，补充 View 样式表接口约束
- [x] 重新验证 skill 结构与关键规则

## 评审（补充 MVVM skill View 样式表接口规则）
- 已补充 View 样式表接口规则：
  - View 应暴露 `setStyleSheetPath()`、`setCustomStyleSheet()` 或等价接口。
  - 默认样式可以作为 fallback，但外部或父 View 必须能覆盖。
  - 样式表加载逻辑与业务逻辑、绑定逻辑、Model/ViewModel 分离。
  - 空路径、文件读取失败或空样式字符串不能导致崩溃。
- 已在模板中新增 `View.h` 样式接口声明和 `View.cpp` 的 `setupDefaultStyle()`、`setStyleSheetPath()`、`setCustomStyleSheet()` 示例。
- 验证证据：
  - `quick_validate.py` 仍因当前 Python 环境缺少 `yaml` 模块失败：`ModuleNotFoundError: No module named 'yaml'`。
  - 已执行等价格式检查，结果为 `all_passed=True`，覆盖 frontmatter、skill 名称、无 TODO、OpenAI 元数据、自定义类型规则、自定义类型模板、View 样式表规则、View 样式表模板和核心 MVVM 规则。

## 当前任务（重构 MVVM skill 为总纲与专项 skill）
- [x] 记录用户修正：单个 `write-mvvm-app` 承载所有规则不合理，应拆成框架整体设计与 View/ViewModel/Model 等专项 skill
- [x] 更新 `docs/常见问题.md`，沉淀 skill 拆分规则
- [x] 确认拆分方案、skill 名称和职责边界
- [x] 根据用户建议细化拆分：Policy 独立为专项 skill，Tag/自定义类型/元对象注册独立为专项 skill
- [x] 记录用户补充约束：Policy skill 不仅选择现有策略，也能按需求设计新增 `ISubscriptionPolicy`，例如中值滤波或均值滤波
- [x] 更新规格文档，明确总纲 skill 与专项 skill 的调用关系
- [x] 确认下一步先设计 7 个子 skill 的详细规格，再创建实际 skill 文件
- [x] 编写子 skill 详细规格表，覆盖触发描述、输入输出、职责边界和自查清单
- [x] 设计框架模板打包方式：将当前框架作为 skill assets，支持复制并创建新项目
- [x] 根据用户确认将 `create-mvvm-project` 作为第 8 个 skill 纳入规格
- [x] 用户确认后再重构现有 `write-mvvm-app` 并创建专项 skill
- [x] 验证所有 skill 的 frontmatter、触发描述、引用关系和关键规则

## 评审（重构 MVVM skill 为总纲与专项 skill）
- 已创建 8 个全局 skills：
  - `create-mvvm-project`
  - `design-mvvm-framework`
  - `design-mediator-message`
  - `design-mediator-policy`
  - `write-app-bootstrapper`
  - `write-model`
  - `write-viewmodel`
  - `write-view`
- 已移除旧的宽泛 `write-mvvm-app`，避免它和新总纲/专项 skill 抢触发。
- 已为 `create-mvvm-project` 新增：
  - `assets/framework-template/` 框架模板资产。
  - `scripts/create_project.py` 新项目创建脚本。
  - 可选 `--include-demo`、`--include-tests`、`--include-modbus`。
- 验证证据：
  - `quick_validate.py` 仍因当前 Python 环境缺少 `yaml` 模块失败：`ModuleNotFoundError: No module named 'yaml'`。
  - 已执行等价格式检查，结果为 `all_passed=True`，覆盖 8 个 skill 的 frontmatter、名称格式、OpenAI 元数据、无 TODO、自查清单、模板资产、脚本存在性，以及旧 `write-mvvm-app` 已移除。
  - 已运行 `create_project.py --name SkillSmokeProject --target <TEMP> --include-tests` 烟测：
    - 生成目标目录成功。
    - 根 `CMakeLists.txt` 中 `project(SkillSmokeProject LANGUAGES CXX)` 替换成功。
    - 未包含 demo 时 `add_subdirectory(demo)` 已移除。
    - 未包含 modbus 时 `MediatorModbus` 和 `model/modbus` 引用已移除。
    - 包含 tests 时 `tests/` 存在且 `add_subdirectory(tests)` 保留。

## 当前任务（细化 write-model/write-viewmodel/write-view 设计）
- [x] 确认需要进一步细化三个代码生成 skill，避免落代码时串层或模板不完整
- [x] 编写详细规格文档，覆盖输入契约、输出结构、模板结构、禁止事项和自查清单
- [x] 记录用户修正：Model 的 `RegisterHandlers()` 不应写大段 lambda，推荐 `tag -> 私有函数` 映射
- [x] 用户确认后更新实际 `write-model`、`write-viewmodel`、`write-view` 的 `SKILL.md`
- [x] 验证三个 skill 的 frontmatter、触发描述、关键规则和自查清单

## 评审（细化 write-model/write-viewmodel/write-view 设计）
- 已更新 `write-model`：
  - 保留 `BaseModel`、`ObserveData()` 一行入队、handler 日志等核心规则。
  - 新增 `RegisterHandlers()` 只做 `tag -> 私有函数` 映射，lambda 只转发，业务放入私有 handler。
- 已更新 `write-viewmodel`：
  - 补充 ViewModel 类型、输入契约、`Q_PROPERTY`、状态更新、用户事件、订阅 handler 和推荐模板。
- 已更新 `write-view`：
  - 补充 View 类型、输入契约、构造流程、Binding、事件转发、样式表接口、UI-only 逻辑和推荐模板。
- 验证证据：
  - `quick_validate.py` 仍因当前 Python 环境缺少 `yaml` 模块失败：`ModuleNotFoundError: No module named 'yaml'`。
  - 已执行等价格式检查，结果为 `all_passed=True`，覆盖三个 skill 的 frontmatter、无 TODO、自查清单和关键规则。

## 当前任务（设计 View 样式表专项 skill）
- [x] 明确需求：新增一个专门为 Qt View 编写/优化 QSS 样式表的 skill
- [x] 确认触发方式：用户可提供图片参考，也可要求调用其他 UI/UX skill 优化现有 UI
- [x] 确认 skill 名称、职责边界、输入输出和调用关系
- [x] 用户确认后创建实际 skill 并验证

## 评审（设计 View 样式表专项 skill）
- 已新增全局 skill：`C:\Users\89233\.codex\skills\write-view-style`。
- 职责边界：只负责 Qt QWidget/View 的 QSS 样式表，不创建 View 控件结构，不创建 ViewModel/Model，不用样式表表达业务状态。
- 已更新规格文档：
  - `docs/superpowers/specs/2026-06-09-mvvm-skill-split-design.md`
  - `docs/superpowers/specs/2026-06-09-mvvm-subskills-detail-design.md`
- 验证方式：
  - 检查 `SKILL.md` frontmatter、触发描述、输入输出、不负责、自查清单、QSS 示例和 View 调用示例。
  - 检查 `agents/openai.yaml` 存在且 default prompt 显式包含 `$write-view-style`。
  - 本轮未在当前可见路径找到 `quick_validate.py`，已用等价结构检查替代。

## 当前任务（打包 MVVM 系列 skills）
- [x] 明确可验证目标：输出一个同时适配 Codex 与 Claude Code 的 MVVM skills 分发包，并包含安装说明、清单和压缩包
- [x] 核对 9 个 MVVM 核心 skills 以及附带 skills 的源目录、`SKILL.md`、`agents/openai.yaml`、脚本和模板资产是否齐全
- [x] 设计包结构：保留通用 skill 目录，增加 Codex/Claude Code 安装入口，并区分核心 skills 与附带 skills
- [x] 用户确认打包方案后复制文件到发布目录，生成清单、安装说明和压缩包
- [x] 验证压缩包内容、frontmatter、关键资源、安装脚本和文档引用
- [x] 在评审部分记录输出路径、验证证据和剩余注意事项

## 评审（打包 MVVM 系列 skills）
- 输出目录：`dist/mvvm-skills-pack`。
- 压缩包：`dist/mvvm-skills-pack.zip`。
- 核心 skills：`create-mvvm-project`、`design-mvvm-framework`、`design-mediator-message`、`design-mediator-policy`、`write-app-bootstrapper`、`write-model`、`write-viewmodel`、`write-view`、`write-view-style`。
- 附带 skills：`ui-ux-pro-max`、`taste-skill`（其 skill 名称为 `design-taste-frontend`）。
- 安装入口：
  - Codex：`dist/mvvm-skills-pack/install/codex/install.ps1`
  - Claude Code：`dist/mvvm-skills-pack/install/claude-code/install.ps1`
- 验证证据：
  - 包结构检查通过：11 个 skill 的 `SKILL.md` 存在，核心 skill frontmatter 仅包含 `name` 与 `description`。
  - 关键资源检查通过：`create_project.py` 与 `assets/framework-template/CMakeLists.txt` 存在。
  - 压缩包检查通过：包含 README、MANIFEST、核心 skills、附带 skills、框架模板和安装脚本，且未包含 `.git/`。
  - 临时安装检查通过：Codex 安装脚本复制 11 个目录，Claude Code `-CoreOnly` 安装脚本复制 9 个目录。
- 剩余注意事项：Superpowers 未内置进包，应在目标环境单独安装；README 已说明推荐先安装 Superpowers。

## 当前任务（设计现有项目 MVVM 重构 skill）
- [x] 明确需求：新增一个用于阅读现有项目并重构为 MediatorCore MVVM 架构的 skill
- [x] 明确边界：目标是现有项目重构，不是从零创建新项目
- [x] 设计 skill 名称、触发场景、输入输出、迁移阶段和风险检查
- [x] 用户确认后创建实际 skill 并纳入 MVVM skills 包
- [x] 验证新 skill 的 frontmatter、工作流、检查清单和与现有 MVVM skills 的调用关系

## 评审（设计现有项目 MVVM 重构 skill）
- 已新增全局 skill：`C:\Users\89233\.codex\skills\refactor-to-mvvm-project`。
- 角色定位：作为已有项目重构入口，与从零创建入口 `create-mvvm-project` 并列。
- 工作流边界：先审计现有项目，再设计目标 MVVM 架构和迁移切片，禁止一次性大爆炸式重写。
- 已更新规格文档：
  - `docs/superpowers/specs/2026-06-09-mvvm-skill-split-design.md`
  - `docs/superpowers/specs/2026-06-09-mvvm-subskills-detail-design.md`
- 已更新打包目录：`dist/mvvm-skills-pack`，将核心 skills 从 9 个扩展为 10 个。
- 验证证据：
  - `quick_validate.py` 仍因当前 Python 环境缺少 `yaml` 模块失败：`ModuleNotFoundError: No module named 'yaml'`。
  - 等价结构检查通过：frontmatter 仅包含 `name/description`，无 TODO，占位流程、专项 skill 调用、自查清单和 `agents/openai.yaml` 均满足要求。
  - 压缩包已重新生成：`dist/mvvm-skills-pack.zip`，包含 10 个核心 skills、2 个附带 skills 和框架模板。
  - 临时安装检查通过：Codex 安装脚本复制 12 个目录，Claude Code `-CoreOnly` 安装脚本复制 10 个目录，均包含 `refactor-to-mvvm-project`。

## 当前任务（将大型程序约束纳入 MVVM skills 包）
- [x] 明确需求：不创建当前项目私有 skills，而是把大型程序约束纳入 MVVM skills 分发包
- [x] 明确设计方向：新增 `skills/governance/` 作为约束与编排层，调用现有 MVVM/Superpowers skills
- [x] 在包内创建 governance skills：设计、计划、MVVM 契约、消息契约、实现、验证、评审、复盘
- [x] 更新 Codex/Claude Code 安装脚本，让默认安装包含 governance skills
- [x] 更新 README、MANIFEST 和压缩包
- [x] 验证 governance skills 的 frontmatter、引用关系、无 TODO 占位、安装脚本和 zip 内容
- [x] 在评审部分记录输出路径、验证证据和使用方式

## 评审（将大型程序约束纳入 MVVM skills 包）
- 已在 `dist/mvvm-skills-pack/skills/governance/` 新增 8 个约束/编排 skills：
  - `project-design`
  - `project-planning`
  - `project-mvvm-contract`
  - `project-message-design`
  - `project-implementation`
  - `project-verification`
  - `project-review`
  - `project-retrospective`
- 已更新安装脚本：
  - 默认安装 core + governance + companions，共 20 个 skills。
  - `-CoreOnly` 只安装 10 个核心 MVVM skills。
  - `-NoCompanions` 安装 core + governance，共 18 个 skills。
  - `-NoGovernance` 安装 core + companions。
- 已更新 `README.md` 与 `MANIFEST.md`，说明 governance 是大型程序 AI 约束层，不替代核心 MVVM skills。
- 已重新生成压缩包：`dist/mvvm-skills-pack.zip`。
- 验证证据：
  - core 10 个 skills 与 governance 8 个 skills 的 `SKILL.md` 均存在，frontmatter 合规，无 TODO 占位。
  - companions 2 个 skills 结构存在；`taste-skill` 内部有原始示例 TODO 文案，属于附带 skill 自带内容，未作为本次包未完成项处理。
  - zip 包包含 core、governance、companions、README、MANIFEST 和安装脚本，共 142 个条目。
  - Codex 默认临时安装得到 20 个目录。
  - Claude Code `-CoreOnly` 临时安装得到 10 个目录。
  - Codex `-NoCompanions` 临时安装得到 18 个目录。

## 当前任务（更新 write-viewmodel handler 映射规范）
- [x] 明确可验证目标：`write-viewmodel` 必须按 `write-model` 风格要求 `SetupSubscriptions()` 只保留 `Subscribe(...)` 和 `RegisterHandlers({...})`
- [x] 核对现有 `write-model` 与 `write-viewmodel` 规范差异
- [x] 更新全局 `write-viewmodel` skill，明确 `RegisterHandlers({...})` 只做 `tag -> 私有函数` 映射，lambda 只转发
- [x] 同步更新 MVVM skills 包内的 `write-viewmodel` 和相关规格文档
- [x] 记录用户纠正到 `docs/常见问题.md`
- [x] 重新生成 MVVM skills 包压缩包
- [x] 验证 frontmatter、关键规则、编码、压缩包内容和安装脚本
- [x] 在评审部分记录修改范围、验证证据和剩余风险

## 评审（更新 write-viewmodel handler 映射规范）
- 修改范围：
  - 全局 skill：`C:\Users\89233\.codex\skills\write-viewmodel\SKILL.md`
  - MVVM 包内 skill：`dist/mvvm-skills-pack/skills/core/write-viewmodel/SKILL.md`
  - 规格文档：`docs/superpowers/specs/2026-06-09-mvvm-code-skills-detail-design.md`、`docs/superpowers/specs/2026-06-09-mvvm-subskills-detail-design.md`、`docs/superpowers/specs/2026-06-09-mvvm-skill-split-design.md`
  - 经验记录：`docs/常见问题.md`
  - 压缩包：`dist/mvvm-skills-pack.zip`
- 主要修改：
  - `SetupSubscriptions()` 明确只做 `Subscribe(...)` 和 `RegisterHandlers({...})`。
  - `RegisterHandlers({...})` 只保留 `tag -> 私有成员函数` 映射。
  - lambda 只转发，不写业务逻辑、状态转换或分支判断。
  - 私有 handler 第一行必须 `LOG_DEBUG`。
- 验证证据：
  - `quick_validate.py` 仍因当前 Python 环境缺少 `yaml` 模块失败：`ModuleNotFoundError: No module named 'yaml'`。
  - 等价结构检查通过：全局和包内 `write-viewmodel` frontmatter 合规，关键规则存在，自查清单已扩展。
  - 编码检查通过：本次含中文的修改文件均为严格 UTF-8、带 BOM，未发现约定的可疑乱码标记。
  - zip 检查通过：`dist/mvvm-skills-pack.zip` 包含更新后的 `write-viewmodel/SKILL.md`，共 142 个条目。
  - 安装检查通过：Claude Code `-CoreOnly` 临时安装得到 10 个目录，安装后的 `write-viewmodel` 包含 `RegisterHandlers`、`lambda` 和 `LOG_DEBUG` 规则。
- 剩余注意事项：临时安装目录清理命令被本地安全策略拦截，目录位于 `%TEMP%`，不影响分发包内容。

## 当前任务（创建淘宝童装详情页技能）
- [x] 明确目标：创建可被 Codex 自动发现的 `taobao-kidswear-detail-page` 技能，内容覆盖淘宝/拼多多童装详情页生成包
- [x] 初始化技能目录到 `C:\Users\89233\.codex\skills`
- [x] 写入 `SKILL.md`，保持触发描述清晰，并保留用户给定的输出模块要求
- [x] 生成并检查 `agents/openai.yaml` 元数据
- [x] 运行 `quick_validate.py` 验证技能格式；若环境缺依赖，则记录失败原因并执行等价格式检查
- [x] 记录评审结果与验证证据

## 评审（创建淘宝童装详情页技能）
- 已创建全局技能目录：`C:\Users\89233\.codex\skills\taobao-kidswear-detail-page`。
- 已写入 `SKILL.md`，frontmatter 只包含 `name` 与 `description`，技能名符合小写连字符规则且长度小于 64。
- 已写入 `agents/openai.yaml`，包含 `display_name`、`short_description` 与显式引用 `$taobao-kidswear-detail-page` 的 `default_prompt`。
- 验证证据：
  - `quick_validate.py` 已尝试运行，但当前 Python 环境缺少 `yaml` 模块，失败原因为 `ModuleNotFoundError: No module named 'yaml'`。
  - 已执行等价格式检查，结果为 `frontmatter=True`、`name_format=True`、`name_length=True`、`has_required_sections=True`。
  - 已列出目标目录，确认存在 `SKILL.md` 与 `agents/openai.yaml`。

## 当前任务（BaseModel/BaseViewModel 队列驱动状态机架构设计）
- [x] 回顾 `docs/常见问题.md`、项目规则与既有 `docs/todo.md`，确认本次涉及架构决策，必须先走计划与规格流程
- [x] 阅读 BaseModel、BaseViewModel、ActorObserve、Observe/Mediator 与典型派生类，确认当前 ObserveData 入口和线程模型
- [x] 明确可验证目标：采用 opt-in 方案，BaseModel/BaseViewModel 提供状态机工具，具体派生类自行决定是否从 `ObserveData()` 入队
- [x] 提出 2-3 个架构方案，比较侵入性、测试性、线程安全与迁移成本，并按用户选择改为备选 2
- [x] 获得用户确认后，在 `docs/superpowers/specs/` 编写详细规格说明
- [ ] 规格通过后再进入实现计划，并把验证步骤纳入计划

## 评审（BaseModel/BaseViewModel 队列驱动状态机架构设计）
- 已确认当前 `ActorObserve::handleData()` 已负责线程切换与串行回调，因此状态机第一版不应创建额外线程。
- 已按用户选择采用 opt-in 方案：基类提供状态机 API，派生类在 `ObserveData()` 中显式调用 `EnqueueStateEvent(tag, value)`。
- 已新增规格文档：`docs/superpowers/specs/2026-05-18-base-observe-state-machine-design.md`。
- 规格覆盖范围：目标、非目标、API 草案、执行语义、MVVM 约束、文件边界、测试验收、迁移策略与风险。

## 当前任务（重设计状态表驱动状态机）
- [x] 记录用户修正：状态机核心目标是减少或消除 `if/else`，并快速区分当前状态
- [x] 将经验写入 `docs/常见问题.md`，避免后续继续把状态机设计成普通工具箱
- [ ] 重新设计 API，使派生类主要声明“状态 -> 事件 -> handler”表
- [ ] 获得用户确认后，重写 `docs/superpowers/specs/2026-05-18-base-observe-state-machine-design.md`

## 当前任务（修复 SinewaveDemo ViewModel protected 调用构建失败）
- [x] 明确可验证目标：`SinewaveDemo` Debug 构建不再因 `SineViewModel::onClicked/onValueChanged*` protected 访问失败而中断
- [x] 复核错误信息、`SineView.cpp`、`SineViewModel.h` 与 `BaseViewModel.h`，定位访问控制根因
- [x] 先复现 `SinewaveDemo` 构建失败，确认红灯来自 protected 成员访问
- [x] 采用最小改动修复 View 到 ViewModel 的公共输入入口调用，不扩大派生类 override 可见性
- [x] 重新构建 `SinewaveDemo` Debug 目标验证修复
- [x] 在评审部分记录根因、修改范围、验证证据与剩余风险

## 当前任务（生成 OpenCode skills 安装包）
- [x] 明确可验证目标：在现有 MVVM skills 包中新增 OpenCode 安装支持，并重新生成可分发压缩包
- [x] 查证 OpenCode 官方 skills 目录规范，确认支持 `.opencode/skills` 与全局 `~/.config/opencode/skills`
- [x] 新增 `install/opencode/install.ps1`，复用 core、governance、companions 分组安装逻辑
- [x] 更新 `dist/mvvm-skills-pack/README.md` 与 `MANIFEST.md`，说明 OpenCode 安装方式
- [x] 重新生成 `dist/mvvm-skills-pack.zip`
- [x] 验证 OpenCode 默认、`-CoreOnly`、`-NoCompanions` 安装结果和 zip 内容
- [x] 检查本次修改文本文件编码与可疑乱码
- [x] 在评审部分记录输出路径、验证证据和剩余风险

## 评审（生成 OpenCode skills 安装包）
- 修改范围：
  - 新增 OpenCode 安装器：`dist/mvvm-skills-pack/install/opencode/install.ps1`
  - 更新包说明：`dist/mvvm-skills-pack/README.md`、`dist/mvvm-skills-pack/MANIFEST.md`
  - 重新生成压缩包：`dist/mvvm-skills-pack.zip`
  - 更新计划与评审记录：`docs/todo.md`
- 主要结果：
  - OpenCode 默认安装目标为 `%USERPROFILE%\.config\opencode\skills`，如果设置了 `XDG_CONFIG_HOME` 则使用 `$XDG_CONFIG_HOME\opencode\skills`。
  - 支持项目安装到 `.opencode\skills`，通过 `-Destination` 显式指定。
  - 安装参数与 Codex/Claude Code 保持一致：默认安装 20 个 skills，`-CoreOnly` 安装 10 个核心 skills，`-NoCompanions` 安装 18 个 skills。
- 验证证据：
  - OpenCode 安装器临时验证通过：默认安装 20 个目录，`-CoreOnly` 安装 10 个目录，`-NoCompanions` 安装 18 个目录。
  - zip 检查通过：`dist/mvvm-skills-pack.zip` 包含 `install/opencode/install.ps1`，共 143 个条目，包含 core 10 个、governance 8 个、companions 2 个 `SKILL.md`。
  - 编码检查通过：本次修改的 4 个文本文件均可严格 UTF-8 解码、带 BOM，未发现约定的可疑乱码标记。
- 剩余风险：
  - 本次验证了安装脚本和包结构，没有实际启动 OpenCode 客户端读取 skills；目录规范已按 OpenCode 官方文档适配。

## 当前任务（发布前审查 MVVM skills 包并整理 GitHub README）
- [x] 明确可验证目标：审查 `dist/mvvm-skills-pack` 内全部 skills，找出发布到 GitHub 前不合理或需调整的问题
- [x] 自动扫描 skill frontmatter、目录结构、TODO/占位内容、路径引用、编码和包内容
- [x] 人工复核核心、governance、companion skills 的触发边界、职责拆分、跨工具兼容和发布风险
- [x] 根据审查结果做必要的最小修改，避免无关重写
- [x] 将包内 README 整理为适合 GitHub 发布的项目首页
- [x] 重新生成 zip，并验证安装脚本、zip 内容与编码
- [x] 在评审部分记录问题清单、修改范围、验证证据和剩余建议

## 评审（发布前审查 MVVM skills 包并整理 GitHub README）
- 发现的问题：
  - 多个 core/governance `SKILL.md` 存在中文乱码，属于 GitHub 发布阻塞项。
  - `skills/companions/taste-skill` 文件夹名与 frontmatter 中的 `design-taste-frontend` 不一致，不符合 skill 命名建议。
  - `ui-ux-pro-max/scripts/__pycache__/` 被打进分发包，属于不应发布的生成缓存。
  - 原 README 更像本地安装说明，缺少 GitHub 首页需要的定位、结构、推荐流程、架构约束和发布说明。
  - `create_project.py` 写出包含中文的文本时未保证 UTF-8 BOM，可能让新项目文档继续触发编码规则问题。
- 已修改：
  - 重写 core/governance 中受乱码影响的 `SKILL.md`，保持职责拆分并将 description 统一为 `Use when...` 触发格式。
  - 将 companion 目录 `taste-skill` 重命名为 `design-taste-frontend`。
  - 删除 `ui-ux-pro-max` 的 Python `__pycache__`。
  - 重写 `dist/mvvm-skills-pack/README.md` 为 GitHub-ready 首页。
  - 更新 `MANIFEST.md`，补充 `LICENSE` 和新的 companion 路径。
  - 将根目录 `LICENSE` 复制到包根目录。
  - 修改 `create_project.py`，当写出包含中文的文本时使用 UTF-8 BOM。
  - 重新生成 `dist/mvvm-skills-pack.zip`。
- 验证证据：
  - 等价 skill 结构校验通过：20 个 `SKILL.md`，20 个唯一 skill name，文件夹名与 frontmatter name 一致，description 均以 `Use when` 开头。
  - 官方 `quick_validate.py` 仍因当前 Python 环境缺少 `yaml` 模块失败，未作为通过证据。
  - `create_project.py --help` 通过。
  - `create_project.py` 临时创建项目通过，确认项目名替换、未选 demo 不复制、生成 README 带 UTF-8 BOM。
  - 安装器验证通过：Codex 默认安装 20 个 skills，Claude Code `-CoreOnly` 安装 10 个，OpenCode `-NoCompanions` 安装 18 个。
  - 编码检查通过：包内 134 个文本文件均可严格 UTF-8 解码；含中文文本文件均带 BOM；未发现约定的可疑乱码标记。
  - zip 检查通过：`dist/mvvm-skills-pack.zip` 共 141 个条目，包含 20 个 `SKILL.md`、README、MANIFEST、LICENSE、三套安装脚本，且不包含 `__pycache__` 或旧 `taste-skill` 路径。
- 剩余建议：
  - companion skills 体积较大，尤其 `design-taste-frontend` 超过 1200 行；后续若作为公共 GitHub 包长期维护，建议将其保持为 optional 或拆出 vendor/companion 来源说明。
  - 当前分发包验证了结构、脚本和模板创建，未实际在 Codex/Claude Code/OpenCode 客户端中加载 UI 列表。

## 当前任务（实施 Bootstrap 全局组件装配契约）
- [x] 复核提交 `524b9cf` 的规格与 `AppContext::AddComponent()`、Mediator 析构边界，识别失败回滚和 Shutdown 语义缺口
- [x] 修正规格：Bootstrap 位于应用层；InstallAll 仅主线程调用且幂等；部分组装失败不可重试；Shutdown 只做组件级反向关闭
- [x] 先新增 Bootstrap 行为测试，再实现 Sinewave Widgets/QML/双视图入口的应用层 Bootstrap
- [x] 将装配契约同步到 7 个 core/governance skills 与全局安装镜像
- [x] 将 Bootstrap 骨架同步到 Widgets/QML 两套模板及 README/MANIFEST/状态说明
- [x] 重新生成发布 zip，并执行构建、CTest、模板同步、skills 结构和安装验证
- [x] 在评审部分记录修改范围、验证证据、外部阻塞与剩余风险

## 评审（实施 Bootstrap 全局组件装配契约）
- 规格结论：应用专属 Bootstrap 位于 `demo/sinewave` 应用 target，避免 `MediatorRuntime` 反向依赖 `ext/logging` 和业务 Model；`InstallAll` 仅在主线程事件循环前调用，部分构造失败为不可恢复启动失败；`Shutdown` 只执行组件级反向关闭，Mediator 线程仍由 `AppContext` 析构负责。
- TDD 证据：RED 阶段 CMake 因缺少 `demo/sinewave/Bootstrap.cpp` 配置失败；GREEN 阶段 `BootstrapTests` 构建并通过，覆盖完整装配快照、重复安装和重复关闭。
- 实现范围：新增 `demo/sinewave/Bootstrap.h/.cpp`，三个入口统一调用 `InstallAll` / `Shutdown`；Dual Demo 的共享 ViewModel 仍由测试入口显式创建，不进入 Bootstrap；QML 目标补齐 `MediatorLogging` 与 Qt Sql 依赖。
- Skills/模板：7 个 core/governance Skills 与全局 Codex 镜像哈希一致；Widgets/QML 两套模板的 `Bootstrap.cpp` 与工作区源文件 SHA-256 一致；QML 模板只保留无 UI `LogModel`，未引入 Widgets/Binding。
- 构建与测试：仓库 x86 Debug 全构建通过；CTest 11/11 通过；Sinewave Widgets/QML/Dual 三目标构建通过；两种脚手架生成项目均使用 `vs2019-x86` preset 配置并成功构建 `SinewaveDemo`。
- 发布验证：Widgets/QML 模板同步均为 0 个内容差异；脚手架回归 2/2；Skills 结构校验 16 通过、0 失败、1 个既有不可分类片段跳过；Codex/OpenCode `-NoCompanions` 各安装 21 个，Claude Code `-CoreOnly` 安装 13 个；ZIP 共 213 个条目且不含 build/.git/__pycache__/二进制产物。
- 验证边界：`verify_skill_templates.py` 的完整独立翻译单元模式仍会把多项既有上下文片段误判为可独立编译，产生 14 个失败；本轮没有扩大范围重写该验证器，采用其 `--skip-cpp` 结构模式，并以真实 Demo/测试/生成项目构建作为 C++ 编译证据。
- 外部阻塞：Oracle 提供方连续返回超时及 `unsupported_country_region_territory`，未取得 Oracle 架构审查结果；本轮决策由实际 CMake 依赖图、AppContext 源码、Plan/Explore 审计和可执行验证共同约束。
- 独立审查第一轮：目标/上下文/代码质量通道判定失败，发现 QML Logger tag 与失败清理缺失、Qt Sql 依赖文档遗漏、跨线程组件未销毁、Bootstrap 静态状态不能安全重装、根 README 仍示范直接 AddComponent；安全通道因 team-mode 未启用而无结论。
- 审查修复：新增 `AppContext::RemoveComponent()` 与析构兜底清理；LogModel 在所属线程关闭 SQLite；Bootstrap 反向关闭并删除 SineModel/LogModel、清空指针/上下文、支持重装；QML/dual 失败路径统一 Shutdown，QML 补 Logger tag；根 README 与 QML Qt Sql 文档已同步。
- 修复验证：BootstrapTests 新增 Shutdown 后两个 `QPointer` 归零和关闭后重装用例；仓库 x86 Debug 全构建与 CTest 11/11 再次通过；最新 Widgets/QML 生成项目均成功构建 Demo；两套模板 0 内容差异；ZIP 213 条目门禁通过。
- 评审结论：修复后通过可执行质量门；安全专项通道因环境缺少 team-mode 保持未单独批准，但本轮无新外部依赖、凭据、网络或输入面。未提交 Git。工作区原有 `demo/CMakeLists.txt` 修改及 build/.qtcreator/.omo 等未跟踪目录未纳入本轮改动。

## 当前任务（增加 DeepSeek Harness 技能包安装器）
- [x] 检查现有 Codex、Claude Code、OpenCode 安装器、包结构和发布验证约定
- [x] 确认方案：新增显式 `-Destination` 安装器，不猜测 DeepSeek Harness 默认路径，不修改 Harness 配置，不转换未知原生格式
- [x] 编写并自审规格：`docs/superpowers/specs/2026-08-25-deepseek-harness-installer-design.md`
- [x] 用户复核规格后编写实施计划
- [x] 实现安装器、文档、ZIP 和验证

## 评审（增加 DeepSeek Harness 技能包安装器）
- 设计：采用显式 `-Destination`，不猜测 DeepSeek Harness 默认目录，不修改 Harness 配置，不转换未知原生格式。
- 实现：新增 `dist/mvvm-skills-pack/install/deepseek-harness/install.ps1`，复用 core/governance/companions 分组和无 BOM 规范化逻辑。
- 测试：安装器测试覆盖空目标失败、默认 23 个 Skills、CoreOnly 13 个、NoGovernance 15 个、NoCompanions 21 个、外部文件保留和 SKILL.md 无 BOM。
- 发布：README、MANIFEST、CHANGELOG 已同步；ZIP 已重新生成并检查禁止内容。
- 剩余边界：未启动 DeepSeek Harness 客户端；本次仅验证标准 `SKILL.md` 目录兼容性。

## 当前任务（BaseViewModel 注册式队列分发）
- [x] 用编译失败确认 `BaseViewModel` 缼少 `RegisterHandler(s)`
- [x] 补齐 `ObserveData -> Enqueue -> Drain -> handler` 分发链路
- [x] 迁移 Sine、Sensor 和日志列表 ViewModel，删除手写 tag 分派
- [x] 同步两套项目模板、`write-viewmodel` skill 与框架说明
- [x] 完成核心与日志 UI 行为验证、skill 结构验证；记录模板全量同步的既有日志模块差异

## 当前任务（校准框架与 MVVM skills）
- [x] 以框架源码为事实源审计 BaseModel、BaseViewModel、Bootstrap、日志与项目模板
- [x] 从脚手架及模板说明中删除 Modbus 入口
- [x] 将日志拆分为可选 LoggingCore/LoggingUi，并禁止 Logger 单例与日志宏
- [x] 同步 BaseModel/BaseViewModel 注册式队列分发契约及示例
- [x] 修复模板测试源漂移、Widgets Demo 强制日志 UI、QML 默认目标未加载三个构建缺陷
- [x] 重写框架 README、使用说明和两套模板 README
- [x] 生成并构建无日志 Widgets、LoggingCore、LoggingUi、QML+LoggingCore 四种项目
- [x] 同步仓库 core/governance skills 到本机顶层安装
- [ ] 删除本机嵌套重复 skills（安全策略阻止递归删除，需人工清理）
- [x] 重建发布 ZIP 并完成最终验证

## 评审（校准框架与 MVVM skills）
- 脚手架回归 6/6 通过，确认无 Modbus 参数、无旧 Logger 调用、模板测试源闭合且 QML 默认依赖完整。
- 两套模板内容级同步差异为 0；skills 结构验证 15 通过、0 失败、1 个非独立代码片段跳过。
- 四个新生成的 x86 Debug 项目均配置并构建通过：Widgets 无日志、Widgets+LoggingCore、Widgets+LoggingUi、QML+LoggingCore。
- 无日志 Widgets 生成项目 CTest 2/2 通过：TopicPolicyTests、SinewaveDemoTests。
- 本机顶层 21 个 core/governance skills 与发布包 SKILL.md 哈希一致；嵌套旧副本及 4 个误生成同名子目录因安全策略未删除。

## 当前任务（将可选 ext 模块并入 core）
- [x] 将 `ext/binding`、`ext/logging-core`、`ext/logging`、`ext/qml` 迁移为 `core/binding`、`core/logging`、`core/logging-ui`、`core/qml`
- [x] 移除根与两套模板的 `ext/` 构建入口，保留 Binding、LoggingCore、LoggingUi、Qml target 名称及独立门控
- [x] 将 AppContext 与全部可选模块加入统一 `MediatorCoreTargets` 安装导出，并补齐安装头文件与 Qt 依赖
- [x] 同步模板、演示、测试、模板同步校验器和相关 Skills/说明路径
- [x] 同步本机顶层及已存在重复安装副本中的受影响 Skills 路径
- [x] 新增安装树消费者测试，实际消费全部 `Mediator::*` 导出目标
- [x] 生成并构建 Widgets/QML 模板项目，完整可选模块 CTest 9/9 通过

## 评审（将可选 ext 模块并入 core）
- 目录迁移后源码根不再包含有效 `ext/` 目录或 `add_subdirectory(ext)`；QML 依赖在顶层门控中加载，保证 Runtime 先于 MediatorQml 定义。
- `verify_template_sync.py` 的 Widgets 与 QML 变体均为 0 个内容差异；脚手架回归 7/7，skills 结构校验 15 通过、0 失败、1 个不可分类片段跳过。
- 源码完整可选矩阵（Binding、LoggingCore、LoggingUi、Qml）配置/构建通过；CTest 9/9 通过；安装树消费者配置、编译并链接通过。
- 两套生成模板均实际配置并构建 Demo 通过。安装验证期间 MSBuild 仅报告临时目录增量构建警告，不影响结果。

## 2026-12-02 框架复核 CHG-20261202-002
- [x] 生命周期与首条命令
- [x] 日志重装
- [x] 同标签分型退订
- [x] Qt 发现、模板、安装消费及候选验证

### 评审

框架候选通过。已核对连接代际、接收者线程、关闭钩子顺序、SQLite 实例隔离、QML 类型退订及实际 Qt 导入库。复核命令、失败尝试和运行边界见 [CHG-20261202-002](tracking/changes/CHG-20261202-002.md)。下一阶段按候选提交验证可见 demo 和分发物。

## 2026-12-02 · FW-019 中文说明

- [x] 核对首次使用路径及片段归属，见 [CHG-20261202-004](tracking/changes/CHG-20261202-004.md)。
- [x] 验证 Widgets、公开接口与安装消费。
- [x] 评审验证证据并移交 demo 集成复验。

### 评审

文档候选自审通过。Widgets 与扩展配置的定向测试分别为 2/2 和 3/3；独立消费程序从安装包收到首条值并退出 0。技能围栏严格检查仍为 3/12/1，已保存诊断。最终桌面三种入口、生成器及参数交互在集成后复验。

## FW-012 正弦示例 CHG-20261202-003

- [x] 实现独立窗口、有效采样、状态与显示缓冲
- [x] 同步模板和技能入口
- [x] 干净构建，验证实际 UI、生成工程与退出

### 评审

执行者自审通过。核对了缓冲唯一所有者、历史调用、双窗口共享 VM 和真实窗口退出。源码 CTest 12/12、两个生成工程各 2/2，十组 UI 场景全部通过。受测范围和后续 Neon 复验见 [CHG-20261202-003](tracking/changes/CHG-20261202-003.md)。

## 2026-12-02 · CHG-20261202-006 示例与指南集成

- [x] 保留两个父提交及其变更记录，核对应用契约。
- [x] 在集成检出验证三个桌面入口、生成工程和安装消费。
- [x] 复核链接并关闭本轮，移交集成分支。

### 评审

集成自审通过。真实五种启动路径的窗口、按钮、显示缓冲和幅值验证通过，外部包收到首值 42。完整记录见 [CHG-20261202-006](tracking/changes/CHG-20261202-006.md)，后续为 skills 与 Neon 独立复验。

## CHG-20261202-007 · Neon 后续复核
- [x] 复验纯 QML 与全配置的目标依赖、发现清单及执行结果
- [x] 复验已停线程与正常移除
- [x] 核对采样夹具的线程、模板和最终日志

### 评审

通过。纯 QML 8/8、指南配置 12/12、全扩展 13/13；已停线程移除保留所有权并可重试。两种生成模板各 2/2。提交交协调者同步 skills 副本及安排 Neon 最终复验。

- [x] 复核 FW-019 十二月技能包两种生成工程与分发候选，见 [CHG-20261202-005](tracking/changes/CHG-20261202-005.md)。

评审通过。两种窗口均能启停和更新点列，tests-only 配置已通过独立构建；统一集成与本机正式安装待复核。

## CHG-20261202-008 候选联调

- [x] 合并 005 与 007，逐文件核对两种模板。
- [x] 验证下载包、安装与桌面工程，见 [联调记录](tracking/changes/CHG-20261202-008.md)。

联调评审通过。ARM、x86、Release 及 Neon 独立验收留待后续。
