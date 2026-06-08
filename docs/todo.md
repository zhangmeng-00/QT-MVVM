# TODO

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
