# 修改日志

## 2026-12-02 · CHG-20261202-008 最终候选联调

以 007 为第一父合入 005，保留模板独立测试生成与 Runtime 所属线程清理。候选 ZIP 从包目录重新生成。[变更与验证](tracking/changes/CHG-20261202-008.md)

## 2026-12-02 · CHG-20261202-007 纯 QML 测试与线程关闭

纯 QML 的两个功能测试可在关闭 Widgets Binding 和 demos 时构建。跨通道基准仅在 Binding 可用时注册。Runtime 对所属线程已停止的组件返回 false 并保留托管关系。采样测试及两套生成模板改用所属线程关闭计时器。构建组合、测试清单与基线失败记录见 [CHG-007](tracking/changes/CHG-20261202-007.md)。

## 2026-12-02 · CHG-20261202-004 中文入门与安装消费

更新使用说明、README 入口与 FAQ 历史日志宏说明。新增可复制的 Widgets 构建、正弦事件与状态路径、外部安装包消费者；区分业务约定与框架 API。基线 Widgets 定向测试 2/2、QML/日志配置 3/3、消费者退出 0。记录旧说明 final 类型注册失败和技能片段独编 3/12/1，最终 demo 桌面验收待统一集成。[变更与测试证据](tracking/changes/CHG-20261202-004.md)

## 2026-12-02 · CHG-20261202-005 十二月技能包候选

修订 13 个技能和打包说明，补齐真实应用类型与生命周期，校正 C++ 围栏识别和只生成测试时的示例门控。两套桌面生成工程可操作；23 份技能通过结构检查。范围、逐块验证和安装边界见 [变更记录](tracking/changes/CHG-20261202-005.md)。

## 2026-12-02 · CHG-20261202-003 可运行正弦示例

FW-012 示例及 FW-019 生成模板支持独立窗口、可观测的默认正弦波、暂停继续和即时显示缓冲裁剪。业务 Tag 归示例应用所有。Qt 5.15.2 x64 Debug 的仓库与生成工程通过桌面、离屏交互和关闭验证。[运行示例](../demo/README.md) · [验证记录](tracking/changes/CHG-20261202-003.md)

## 2026-12-02 · CHG-20261202-002 Qt 包选择与配置验收

源码与两个生成模板保留 ARCH 和生成器位数检查，用实际链接 qVersion 的结果验证 Qt 导入库。仅启用 Widgets Binding 时，按其实际依赖加载 Qt5::Widgets。

## 2026-12-02 · CHG-20261202-002 QML 桥的消息类型与退订

QmlMediatorBridge 以标签和 QVariant 元类型定位 JS 回调。新增按样板值退订，保留整组退订及原生 Subscribe 的 messageReceived 通知。QmlMediatorBridgeTests.exe 使用离屏 Qt 平台，13 项通过、零跳过。

## 2026-12-02 · CHG-20261202-002 可选日志重装

LogModel 在对象线程创建实例专属 SQLite 连接，在关闭时先释放句柄再移除连接。真实 Logger 在两次安装后分别写入 first、second；另一活动实例继续写入 independent。独立读连接按行号查到三条记录，每次移除后的进程连接集合与预期一致。

## 2026-12-02 · CHG-20261202-002 组件就绪和退出

Core、Runtime、示例接入和生成模板改为按连接持有排队请求。组件在所属线程完成订阅、关闭和析构，Bootstrap 回归覆盖首条命令及实际应用退出。

## 2026-12-02 · QT-MVVM 主线采用 12 月框架

主线引入 `8407770` 的模块化框架、Widgets/QML 示例、测试入口及分发模板。原有 3 月主线通过合并的第一父提交保留。构建使用 12 月版本的 CMake presets。版本范围、验证和回退方式见 [FW-019 / CHG-20261202-001](tracking/changes/CHG-20261202-001.md)。

## 2026-09-03（将可选模块并入 core）

### 变更范围
- 将 Binding、LoggingCore、LoggingUi 和 QML 从物理目录 `ext/` 迁移到 `core/`，保留原有可选 target 与门控。
- 同步两套项目模板、演示/测试、模板同步校验器、相关 Skills、说明文档和发布 ZIP。

### 主要修改
- `core/binding/`、`core/logging/`、`core/logging-ui/`、`core/qml/` — 承接原 `ext/*` 模块。
- 根 `CMakeLists.txt` — 按 `MediatorCore` → `MediatorRuntime` → 可选模块顺序构建，不再进入 `ext/`。
- `core/MediatorCoreConfig.cmake.in`、各模块 `CMakeLists.txt` — 统一安装导出 `Mediator::*` targets，补齐头文件和 Qt 依赖。
- `tests/InstallTreeConsumerTest.py` — 新增安装树外部消费者验证。

### 验证
- Widgets/QML 模板内容同步均为 0 个内容差异，生成项目 Demo 均成功构建。
- 完整可选模块构建通过；CTest 9/9 通过；安装树消费者配置、编译并链接通过。
- 发布 ZIP 已重建，不包含 `ext/`、Modbus、构建产物或缓存文件。

## 2026-08-25（增加 DeepSeek Harness 技能包安装器）

### 变更范围
- 新增 DeepSeek Harness 显式目标目录安装器，不猜测默认路径或修改 Harness 配置。
- 同步包 README、MANIFEST、ZIP 和安装器回归测试。

### 主要修改
- `dist/mvvm-skills-pack/install/deepseek-harness/install.ps1` — 支持 `-Destination`、`-CoreOnly`、`-NoGovernance`、`-NoCompanions`。
- `tests/DeepSeekHarnessInstallerTests.ps1` — 覆盖空目标失败、四种分组、目标目录外部文件保留和 SKILL.md 无 BOM。

### 验证
- DeepSeek Harness 安装器测试通过。
- 模板同步、Skills 结构、脚手架和现有安装器回归通过。
- ZIP 内容检查确认包含新安装器且不含构建产物、缓存或 IDE 文件。

## 2026-08-24（实施 Bootstrap 全局组件装配）

### 变更范围
- 在 Sinewave Widgets、QML、双视图入口落实应用层 `Bootstrap::InstallAll(AppContext&)` / `Bootstrap::Shutdown(AppContext&)`。
- 将同一生命周期契约同步到两套项目模板、7 个核心/治理 Skills、包级文档与全局 Codex 安装镜像。

### 主要修改
- `demo/sinewave/Bootstrap.h/.cpp`（新增）— 幂等装配 LogModel/SineModel，并在组件所属线程执行幂等反向关闭。
- `app/AppContext.h/.cpp` — 新增 `RemoveComponent()`，跨线程组件先迁移到调用线程再删除；析构时反向清理未显式移除的托管组件。
- `ext/logging/LogModel.h/.cpp` — 新增所属线程内 SQLite 关闭入口。
- `tests/BootstrapTests.cpp`（新增）— 覆盖完整装配结果、重复安装与重复关闭。
- `docs/superpowers/specs/2026-08-18-bootstrap-assembly-design.md` — 修正无回滚条件下的失败语义、应用层归属和 AppContext/Mediator 关闭边界。
- `dist/mvvm-skills-pack/` — 更新启动、设计、Model、Widgets/QML View、分层与实施 Skills；两套模板新增应用 target Bootstrap 骨架，QML 模板保留无 UI LogModel 持久化切片。

### 验证
- BootstrapTests RED：首次配置因缺少 `demo/sinewave/Bootstrap.cpp` 失败；GREEN：目标构建并通过 1/1 CTest。
- SinewaveDemo、SinewaveQmlDemo、SinewaveDualDemo Debug 构建通过。
- 独立审查首次发现跨线程组件泄漏、静态状态未重置、QML 失败分支漏清理与 Logger/Qt Sql 文档缺口；均已修复，并新增 Shutdown 后 QPointer 归零和关闭后重装测试。
- Widgets/QML 脚手架生成项目均使用 x86 preset 配置并完成 SinewaveDemo Debug 构建。
- 最终全量 CTest、Skills 编译校验、模板同步、安装器与 ZIP 内容验证见 `docs/todo.md` 评审记录。

## 2026-08-18（规格：Bootstrap 全局组件装配）

### 变更范围
- 定义 `Bootstrap::InstallAll(AppContext&)` / `Bootstrap::Shutdown(AppContext&)` 全局 Model、设备与服务组装规则。

### 主要修改
- `docs/superpowers/specs/2026-08-18-bootstrap-assembly-design.md`（新增）— 固定启动流程、职责边界、CoreObjects、幂等/生命周期/配置规则、Sinewave 示例、Skills 落点和验证标准。

### 验证
- 规格自审通过：无占位、与 AppContext::AddComponent/ConnectObserve 实际行为一致、Widgets/QML 启动顺序一致。

## 2026-08-18（Demo 重写：按 Skills 覆盖式重构）

### 变更范围
- 按当前 MVVM Skills 覆盖式重写 Sinewave Demo 的 Model/ViewModel，使其严格满足 write-model / write-viewmodel 模式。
- 同步两套框架模板并重新发布技能包。

### 主要修改
- `demo/sinewave/SineModel.h/.cpp` — RegisterHandlers 的 lambda 改为纯转发到私有 handler（handleStartCommand 等），业务逻辑移入私有函数且首行 LOG_DEBUG。
- `demo/sinewave/SineViewModel.h/.cpp` — ObserveData 只按 tag 分派到私有 handler（handlePoint / handleStatus）；SetupSubscriptions 只做 Subscribe；status 订阅改 AlwaysPolicy(true)（晚订阅立即获得当前状态）。
- `tests/SinewaveDemoTests.cpp` — 新增 start 命令发布 running 状态回归测试。
- `tests/CMakeLists.txt` — 为 QML 测试补 app/log 头路径（SineViewModel 依赖 Logger）。
- 模板 framework-template / framework-template-qml — 同步重写后的 Model/ViewModel。
- `dist/mvvm-skills-pack.zip` — 重新生成。

### 验证
- 全量构建通过（含 SinewaveDemo / SinewaveQmlDemo / SinewaveDualDemo）。
- `ctest` 10/10 通过。
- DualDemo 双视图冒烟：完整跑过同步时间线（running points=14 → stopped points=29）。
- `verify_skill_templates.py` 13/0；`verify_template_sync.py` 内容差异 0；脚手架 Python 回归 2/2。
- QML 脚手架生成项目 x64 CMake 配置成功。

## 2026-08-18（计划：Sinewave Demo 覆盖式重写）

### 变更范围
- 为 Sinewave Demo 覆盖式重写制定分步实施计划。

### 主要修改
- `docs/superpowers/plans/2026-08-18-sinewave-demo-rewrite.md`（新增）— 4 个任务：SineModel handler 纯转发重构、SineViewModel ObserveData 分派重构、两套模板同步、全量验证与发布包。

### 验证
- 计划自审通过：规格 §4.1/4.2/7 全部覆盖，无占位，类型一致。

## 2026-08-18（规格：Sinewave Demo 覆盖式重写）

### 变更范围
- 按当前 MVVM Skills 覆盖式重写 Sinewave Demo 的规格设计。

### 主要修改
- `docs/superpowers/specs/2026-08-18-sinewave-demo-rewrite-design.md`（新增）— 固定消息契约、Policy、组件职责、EventIds、Widgets/QML/双视图三入口、分层红线、Skills 调用顺序与测试范围。

### 验证
- 规格自审通过：无占位、契约与职责一致、范围限定在 demo 与两套模板、无歧义。

## 2026-08-18（发布包：审查修复同步）

### 变更范围
- 重新生成 Skills 发布包，纳入统一 QML 类型注册、脚手架无 BOM 修复与文档契约修正。

### 主要修改
- `dist/mvvm-skills-pack.zip` — 包含 QML 模板的 `SineQmlRegistration.h/.cpp`、修复后的 `create_project.py` 及最新 Skills/README/模板文档。

### 验证
- zip 共 206 个条目；统一注册入口 2 个文件、项目生成脚本 1 个文件均存在。

## 2026-08-18（审查修复：文档契约同步）

### 变更范围
- 修正全面审查发现的 Model/ViewModel 订阅契约、QML 样式归属、测试计数与历史经验条目。

### 主要修改
- `dist/mvvm-skills-pack/README.md` — 分开说明 BaseModel 与 BaseViewModel 的 SetupSubscriptions 契约，避免再次向 ViewModel 教授 `RegisterHandlers`。
- `docs/常见问题.md` — 标记 2026-07-21 ViewModel RegisterHandlers 条目为历史方案，不再作为实现指导。
- `docs/qml-extension-verification.md` — 更新为 10/10 测试、write-qml-style 位于 core、统一 QML 注册入口与脚手架编码回归证据。
- `docs/skills-pack-current-state.md` — 修正为 13 core + 2 companions，并记录 Model/ViewModel 不同订阅契约。

### 验证
- 文档扫描无 `write-qml-style` 位于 companions、旧 12+3 计数或未区分的 SetupSubscriptions 规则残留。

## 2026-08-18（模板修复：统一 QML 类型注册）

### 变更范围
- 将主项目的 `registerSineQmlTypes()` 统一注册入口同步到 QML 项目模板，避免模板重新引入 BaseViewModel 漏注册。

### 主要修改
- `framework-template-qml/demo/sinewave/SineQmlRegistration.h/.cpp`（新增）— 统一注册 BaseViewModel、SineViewModel 与 EventIds。
- QML 模板 `main.cpp` 与 CMakeLists 改用统一注册入口；README 示例同步。

### 验证
- `verify_template_sync.py` 内容差异 0。
- `create-mvvm-project --qml` 生成项目 x64 CMake 配置成功。

## 2026-08-18（审查修复：QML 脚手架 CMake 编码）

### 变更范围
- 修复 `create-mvvm-project --qml` 生成的根 CMakeLists 带 UTF-8 BOM、导致 CMake 无法解析的问题。

### 主要修改
- `create_project.py` — CMakeLists/.cmake/.in 始终写无 BOM UTF-8；其他中文文档保留项目既有 BOM 策略。
- `tests/CreateProjectScriptTests.py`（新增）— 锁定 CMake 无 BOM与中文 Markdown BOM 策略，并接入 CTest。

### 验证
- Python 回归测试 2/2 通过。
- `--qml` 生成项目根 CMakeLists 无 BOM，x64 CMake 配置成功。

## 2026-08-18（审查修复：统一 QML 类型注册）

### 变更范围
- 修复全面 QA 发现的 DualDemo QML 基类漏注册问题。

### 主要修改
- `demo/sinewave/SineQmlRegistration.h/.cpp`（新增）— 统一注册 BaseViewModel、SineViewModel 与 EventIds，供 QML/Dual 两个入口复用，防止注册列表漂移。
- `main_qml.cpp` / `main_dual.cpp` — 改用统一注册入口；DualDemo 不再报 `BaseViewModel is not a type`。
- `tests/SineViewEventIdsQmlTests.cpp` — 新增统一注册入口的真实 QQmlEngine 回归测试。

### 验证
- `SineViewEventIdsQmlTests`：统一注册后 QML 可创建 `property BaseViewModel vm: SineViewModel {}`。
- DualDemo：offscreen + Qt bin 环境完整跑过 8 秒同步时间线（running points=14 → stopped points=29）。
- QML/Dual 两个目标构建通过。

## 2026-08-18（Skills 结构：write-qml-style 归入 core）

### 变更范围
- 将 `write-qml-style` 从 companions/ 迁入 core/，与 `write-view-style` 对称，并确保 CoreOnly 安装包含完整 QML View 样式能力。

### 主要修改
- `skills/core/write-qml-style/` — 迁入 SKILL.md 与 `agents/openai.yaml`。
- `README.md` / `MANIFEST.md` — 计数更新为 13 core + 2 companions + 8 governance，Skill 分组表同步。
- `docs/skills-pack-current-state.md` — D9 归类偏差标记为已解决。

### 验证
- 全仓扫描无旧路径 `companions/write-qml-style`、`12 core`、`3 companion` 或旧中文计数残留。
- install 脚本按 core 子目录遍历复制，`-CoreOnly` 自动包含 write-qml-style。
- 发布 zip 共 204 个条目；core/write-qml-style 含 SKILL.md + agents/openai.yaml（2 条），companions/write-qml-style 为 0 条。

## 2026-08-18（发布包：QML Skills 与 EventIds 同步）

### 变更范围
- 重新生成 MVVM Skills 分发压缩包，使其包含 QML Skills、QML 模板与 EventIds 契约的全部已提交内容。

### 主要修改
- `dist/mvvm-skills-pack.zip` — 从当前 `dist/mvvm-skills-pack/` 重新生成；包含 12 个 core skills、3 个 companions、8 个 governance skills、`framework-template-qml/`、EventIds 契约和三份 QML skill 的 Codex 元数据。

### 验证
- zip 总计 204 个条目。
- 包内确认存在 write-qml-view、design-qml-binding、write-qml-style 和 framework-template-qml 相关条目（64 个 QML 相关条目）。

## 2026-08-18（Skills 包规则与 QML 编排同步）

### 变更范围
- 按 `2026-08-13-view-event-message-contract-design.md` 同步 EventIds、虚方法事件契约与 Qt 通用消息类型规则至 Skills、governance、包级文档与 Codex 元数据。
- 修复 Skills 包当前状态审计中标出的 MANIFEST/README/QML 编排缺失。

### 主要修改
- `MANIFEST.md` / `README.md` — 清单更新为 12 个 core、3 个 companions、8 个 governance；补齐 QML skills、QML 模板变体、QML 工作流、事件/数据双通道、EventIds、消息载荷优先级和 QML 红线。
- `project-design`、`project-planning`、`project-mvvm-contract`、`project-message-design`、`project-implementation`、`project-verification`、`project-review`、`project-retrospective` — 同步 QML 调用编排、EventIds 契约、载荷类型选择与验证/审查规则。
- `design-mvvm-framework`、`design-qml-binding`、`write-model`、`create-mvvm-project`、`write-view`、`write-qml-view`、`write-viewmodel`、样式 skills — 同步 EventIds 单源和 Qt 通用类型优先教法。
- 新增 `agents/openai.yaml`：write-qml-view、design-qml-binding、write-qml-style 的 Codex 元数据。
- `docs/skills-pack-current-state.md` — 更新审计状态：MANIFEST/README、governance 编排和 QML agents 元数据偏差已解决，保留结构偏好待决项。

### 验证
- `verify_skill_templates.py --skip-cpp`：13 通过 / 0 失败 / 1 跳过。
- `verify_template_sync.py`：内容差异 0，退出码 0。
- `ctest`：9/9 通过（含 SineViewEventIdsQmlTests）。
- grep：Skills 中无正向裸 senderId 或 `vm.start()`/`vm.stop()` 语义方法教法残留。

## 2026-08-18（实施：EventIds 单源 senderId 契约）

### 变更范围
- 落实 `docs/superpowers/specs/2026-08-13-view-event-message-contract-design.md`：Sinewave Demo 的 View 事件 senderId 改为单源 C++ 常量，QML 经单例访问同一份常量，消除 `.cpp`/`.qml` 中的裸字符串。

### 主要修改
- `demo/sinewave/SineViewEventIds.h`（新增）— `namespace SineViewEventIds` 内联 `const QString` 常量（start/pause/stop 按钮 + 4 个滑块），senderId 的唯一字符串来源。
- `demo/sinewave/SineViewEventIdsQml.h/.cpp`（新增）— QObject 桥接单例，7 个只读 Q_PROPERTY（lowerCamel 名）直接 return 上述 C++ 常量；`registerSingleton()` 用 `qmlRegisterSingletonType<T>`（creator 版，无状态实例由 QML 引擎托管）注册为 `MyFramework.Qml 1.0` 的 `SineViewEventIds`。
- `demo/sinewave/SineView.cpp` / `SineViewModel.cpp` — 裸 senderId 字符串替换为 `SineViewEventIds::*` 常量。
- `demo/sinewave/qml/SineView.qml` — `onClicked("startBtn"/"stopBtn")` 替换为 `SineViewEventIds.startButton/.stopButton`。
- `demo/sinewave/qml/main_qml.cpp`、`main_dual.cpp` — 在 QML 加载前调用 `SineViewEventIdsQml::registerSingleton()`；dual harness 的自动验证时间线改用常量。
- `demo/sinewave/CMakeLists.txt` — 三个 demo 目标（Widgets/QML/dual）按 QML 门控加入新文件。
- `tests/SineViewEventIdsQmlTests.cpp`（新增）— 验证每个 QML 单例属性与对应 C++ 常量一致（getter / QMetaObject / QQmlEngine 三路径）。
- `tests/BaseViewModelTests.cpp` — 用例字符串改用常量；新增 `onClickedEventIdReachesSineViewModelOverride` 虚分派用例（`BaseViewModel*` 传入 `SineViewEventIds::StartButton` → 子类发布 `sine/cmd/start`）。
- `tests/CMakeLists.txt` — `BaseViewModelTests` 引入 `SineViewModel.cpp`；`SineViewEventIdsQmlTests` 在 QML 门控内注册。
- 模板 `framework-template` / `framework-template-qml` — 同步 demo 的 EventIds 契约（含 QML 单例骨架），两模板均无裸事件 ID。

### 验证
- 全量构建通过（SinewaveDemo / SinewaveQmlDemo / SinewaveDualDemo + 全部测试目标）。
- `ctest` 全绿（含新增 SineViewEventIdsQmlTests 与虚分派用例）。
- `verify_template_sync.py`：通过。
- grep 确认 demo/与模板路径无裸 legacy senderId（`"startBtn"` 等）；剩余命中均为成员名/属性名/单例引用，非事件 ID 字符串值。

## 2026-08-13（规格：View 事件契约与消息类型）

### 变更范围
- 新增 View 事件虚方法契约、senderId 集中管理与 Mediator 消息载荷类型规则规格。

### 主要修改
- `docs/superpowers/specs/2026-08-13-view-event-message-contract-design.md`（新增）— 定义事件/数据双通道边界、12 个 BaseViewModel 事件虚方法、senderId/EventIds 单源 C++/QML 实现、Qt 通用类型与 QVariantMap/QVariantList 优先级、自定义类型准入、Skills/模板/Demo 落实范围与验证标准。

## 2026-08-13（架构补：write-view 虚方法契约）

### 变更范围
- 补齐 Widgets 路径 `write-view` skill 的虚方法契约教法（与 QML 路径一致）。

### 主要修改
- `dist/mvvm-skills-pack/skills/core/write-view/SKILL.md` — 明确 View 依赖倒置：
  - View 成员用 `BaseViewModel*` 持有 ViewModel（不依赖具体类型）
  - 新增「事件转发规则（虚方法契约）」章节：控件事件只调 `BaseViewModel` 虚方法（`onClicked("startBtn")` 等），虚分派到子类；子类特有信号/属性经局部 `qobject_cast`（数据通道例外）
  - 推荐模式代码块更新为基类指针 + 虚方法调用示例
  - 自查清单新增：成员是否 `BaseViewModel*`、事件是否只调基类虚方法、数据通道 qobject_cast

### 验证
- `verify_skill_templates.py`：13 通过 / 0 失败。
- grep 确认：全局 skills 无「公共事件入口」旧教法残留。

## 2026-08-13（架构：View 依赖倒置 + 消息类型原则）

### 变更范围
- View 与 ViewModel 解耦：View 只依赖 `BaseViewModel` 虚方法契约（事件通道），数据通道保留子类 Q_PROPERTY。
- 消息载荷类型原则：优先 Qt 通用类型，自定义类型为例外。

### 主要修改
- `core/viewmodel/BaseViewModel.h` — 移除 `start()/stop()` 语义方法，回归纯虚方法契约（12 个 `Q_INVOKABLE virtual` 事件虚方法），注释定义 View/VM 解耦边界。
- `demo/sinewave/SineViewModel.h/.cpp` — 移除 start/stop override，保留 onClicked/onValueChanged* 虚方法重写。
- `demo/sinewave/qml/SineView.qml` — `property BaseViewModel vm: SineViewModel {}`（基类类型声明）+ `onClicked("startBtn")` 虚方法调用。
- `demo/sinewave/qml/main_qml.cpp` — 注册 BaseViewModel + SineViewModel 两类型；移除 publishDefaults 具体类型依赖。
- `demo/sinewave/SineView.h/.cpp` — `m_viewModel` 改 `BaseViewModel*`；事件走虚方法（去除 static_cast）；数据经局部 `qobject_cast<SineViewModel*>`（数据通道留子类）。
- `demo/sinewave/main_dual.cpp` — 双视图 harness 改用 `onClicked("startBtn")` 虚方法契约。
- `dist/mvvm-skills-pack/skills/core/design-mediator-message/SKILL.md` — 新增「类型选择原则」：优先 Qt 通用类型（bool/int/double/QString/QColor/QVariantList/QVariantMap），自定义类型仅必要例外（含准入条件）。
- `dist/mvvm-skills-pack/skills/core/write-qml-view/SKILL.md`、`write-viewmodel/SKILL.md`、`design-qml-binding/SKILL.md` — 教法改为虚方法契约模式（删除 `vm.start()` 语义方法教法）。
- `tests/BaseViewModelTests.cpp` — start/stop 用例改为 onClicked/onValueChangedDouble 虚分派用例（基类指针 invokeMethod → 子类 override）。
- 模板 `framework-template{,-qml}/core/viewmodel/BaseViewModel.h` — 同步虚方法契约版本。

### 验证
- 全量构建通过（SinewaveDemo / SinewaveQmlDemo / SinewaveDualDemo）。
- `ctest` 8/8 通过（含 BaseViewModelTests 虚分派用例 + QmlPerfBenchmark）。
- `verify_skill_templates.py`：11 通过 / 0 失败；`verify_template_sync.py`：内容差异 0。
- grep 确认：skills 无 `vm.start()` 教法残留（仅反面示例）；模板无 start/stop。

## 2026-08-13（修改说明）

### 变更范围
- 新增 QML 扩展整体修改说明文档。

### 主要修改
- `docs/修改说明_QML扩展.md`（新增）— QML 扩展全流程说明：P0 修复、框架增强、Skills 双轨、demo 验证、关键决策、使用方式、提交清单、已知限制。

## 2026-08-13（收尾：基准 + 宏冲突根治）

### 变更范围
- 补做 QML 性能基准（遗留项 §8 解决）。
- 根治 LogEntry.h 的 Windows ERROR 宏冲突。

### 主要修改
- `tests/QmlPerfBenchmark.cpp`（新增）— 三通道基准（Widgets Binding / QML 声明式绑定 / QmlMediatorBridge），吞吐 + 延迟，实测 QML 声明式绑定略快于 Widgets。
- `tests/CMakeLists.txt` — `MEDIATOR_ENABLE_QML` 门控内注册 QmlPerfBenchmark。
- `docs/qml-perf-benchmark.md`（新增）— 基准方法、对比表、结论。
- `core/model/LogEntry.h` — 增加 `#undef ERROR` 守卫，根治 windows.h ERROR 宏对 `LogLevel::ERROR` 的污染（QML+Widgets 混合翻译单元不再需要 include 顺序规避）。
- `demo/sinewave/main_dual.cpp` — 更新注释（宏冲突已根治，include 顺序仅为可读性）。
- 模板 `framework-template/` 与 `framework-template-qml/` — 同步 LogEntry.h。

### 验证
- MediatorCore/MediatorLogging 编译通过。
- 基准实测（Release / Qt 5.15.2）：Widgets 393k 条/s、QML 476k 条/s、Bridge 434k 条/s；端到端延迟 ~95-120μs p50。
- `docs/qml-extension-verification.md` §8 遗留项标记已解决。

## 2026-08-13（审查修复 2）

### 变更范围
- 修复审查发现的 BaseModel 竞态隐患与 demo 硬依赖问题。

### 主要修改
- `core/model/BaseModel.h/.cpp` — `m_drainScheduled` 由普通 `bool` 改为 `std::atomic<bool>`，Enqueue 用 `exchange(true)` 原子排期，消除锁外读改写的潜在数据竞争（注释与实现一致）。
- `CMakeLists.txt` — 新增 `MEDIATOR_BUILD_DEMOS` 门控（默认 ON 保持既有行为），关闭可跳过 demo 及其 Qt5::Charts 硬依赖。
- `framework-template/` 与 `framework-template-qml/` — 同步 BaseModel.h/.cpp 改动。

### 验证
- MediatorCore/MediatorRuntime 编译通过；ctest 7/7 通过（无回归）。
- `-DMEDIATOR_BUILD_DEMOS=OFF` 配置成功且无 Charts 依赖报错；恢复 ON 正常。
- `verify_template_sync.py`：内容差异 0，退出码 0。

## 2026-08-13（审查修复）

### 变更范围
- 代码审查（双轴：Standards + Spec，基点 9ed017c）后修复 QML 扩展相关问题。

### 主要修改
- `dist/mvvm-skills-pack/skills/core/write-qml-view/SKILL.md` — 修正 `connectObserve` 为 `ConnectObserve`（两处，防再生失效）。
- `ext/qml/CMakeLists.txt` — 清理 `if(EXISTS QmlMediatorBridge.cpp)` 临时脚手架与过期注释（同步至 framework-template-qml）。
- `dist/mvvm-skills-pack/skills/core/refactor-to-mvvm-project/SKILL.md` — 修正 QML 迁移指引：ViewModel 用 `MEDIATOR_REGISTER_QML_VIEWMODEL` 注册 + QML 属性声明实例化，明确不用 `setContextProperty` 注入 ViewModel（仅限全局单例服务）。
- `docs/qml-extension-verification.md` — 修正测试计数（QmlMediatorBridgeTests/LogListViewModelTests 11→9）。

### 验证
- `verify_skill_templates.py`：10 通过 / 0 失败 / 1 跳过，退出码 0。
- `verify_template_sync.py`：内容差异 0，退出码 0。
- grep 确认：write-qml-view 无小写 `connectObserve` 残留；ext/qml/CMakeLists.txt 无 `if(EXISTS)` 残留；文档无 11/11 残留。

## 2026-08-13

### 变更范围
- P0 修复：Skills 包契约断裂（`write-viewmodel` 教的 `Enqueue/RegisterHandlers` 在 `BaseViewModel` 中不存在；`write-app-bootstrapper` 引用不存在的 `ModelBootstrapper`）。
- P0 修复：Mediator sticky replay 语义失效（`OnPublish` 仅在无订阅者时写 cache，晚订阅 sticky 订阅者拿不到历史值）。
- 新增防再生机制：`scripts/verify_skill_templates.py` 提取 SKILL.md 代码块做语法校验，防止手写文档与框架源码漂移。

### 主要修改
- `dist/mvvm-skills-pack/skills/core/write-viewmodel/SKILL.md` — 移除 `Enqueue/RegisterHandlers` 教法，改为真实 `ObserveData` tag 分派模式。
- `dist/mvvm-skills-pack/skills/core/write-app-bootstrapper/SKILL.md` — 移除 `ModelBootstrapper` 引用，改为 `AppContext::AddComponent<T>()` 真实启动路径。
- `dist/mvvm-skills-pack/skills/core/write-app-bootstrapper/agents/openai.yaml` — 同步清理 `ModelBootstrapper` 残留。
- `dist/mvvm-skills-pack/MANIFEST.md`、`dist/mvvm-skills-pack/README.md`、`dist/mvvm-skills-pack/skills/core/refactor-to-mvvm-project/SKILL.md` — 同步清理 `ModelBootstrapper` 残留。
- `scripts/verify_skill_templates.py`（新增）— SKILL.md 代码块语法校验脚本。
- `core/mediator/Mediator.cpp` — `OnPublish` 无条件写 state cache；`OnSubscribe` 对 sticky 订阅者 replay 历史值。
- `tests/TopicPolicyTests.cpp` — 重写 sticky replay 测试（覆盖无订阅者缓存 + 有订阅者时更新 cache 两场景）+ 新增非 sticky 门控测试。
- `docs/todo.md` — 更新第 50 行 sticky replay 记录为已修复。
- `docs/常见问题.md` — 追加 sticky replay 经验教训条目。

### 验证
- `ctest -R TopicPolicyTests`：6/6 通过（RED 阶段 5 pass 1 fail → GREEN 阶段全绿）。
- 完整测试套件：4/4 通过（TopicPolicyTests、MediatorBenchmark、ModbusModuleTests、SinewaveDemoTests）。
- `grep Enqueue/RegisterHandlers/ModelBootstrapper`：skills 包内零残留。
- `verify_skill_templates.py` 注入测试：假 `Enqueue` 调用被编译器捕获（`error C3861`），退出码 1。

## 2026-08-11

### 变更范围
- 修复 MVVM skills 包安装到 ChatGPT/Codex 后不生效的问题。
- 调整三套安装脚本，复制后自动移除 `SKILL.md` 与 `agents/openai.yaml` 的 UTF-8 BOM。
- 将分发包内 skill 入口文件规范为无 BOM，并重新安装到 `C:\Users\89233\.codex\skills`。
- 补充 README 中 PowerShell 执行方式和安装后刷新说明。

### 主要修改
- `dist/mvvm-skills-pack/install/codex/install.ps1`
- `dist/mvvm-skills-pack/install/claude-code/install.ps1`
- `dist/mvvm-skills-pack/install/opencode/install.ps1`
- `dist/mvvm-skills-pack/skills/**/SKILL.md`
- `dist/mvvm-skills-pack/skills/**/agents/openai.yaml`
- `dist/mvvm-skills-pack/README.md`
- `dist/mvvm-skills-pack.zip`

### 验证
- 全局 ChatGPT/Codex 安装验证通过：`C:\Users\89233\.codex\skills` 下 20 个 MVVM skills 均存在。
- `SKILL.md` header 验证通过：关键技能和包内 20 个 `SKILL.md` 前三个字节均为 `2D 2D 2D`。
- 重复 skill name 检查通过：移走旧 `taste-skill` 后，全局 skills 无重复 frontmatter `name`。
- zip 检查通过：`dist/mvvm-skills-pack.zip` 共 141 个条目，包含 20 个 skills。
- 临时 Codex 安装验证通过：安装脚本复制 20 个 skills，入口文件均以 `---` 开头。

## 2026-07-23

### 变更范围
- 修正 `create-mvvm-project` 技能对框架名称的表述。
- 同步更新全局技能、分发包技能、OpenAI 元数据、脚本帮助文案、README、MANIFEST 与压缩包。

### 主要修改
- 将对外描述从 `MediatorCore/MediatorRuntime/MediatorBinding` 收敛为“当前 Qt/C++ MVVM 框架模板”。
- 明确 `MediatorCore`、`MediatorRuntime`、`MediatorBinding` 若存在于模板中，仅作为内部 CMake target 或实现细节，不作为用户需求中的顶层框架概念。

### 验证
- frontmatter 与关键文案检查通过：全局和分发包内 `create-mvvm-project` 均使用新的 Qt/C++ MVVM 模板描述。
- 脚本帮助检查通过：`py -3 create_project.py --help` 在全局和分发包脚本中均输出新描述。
- 旧组合名称扫描通过：技能正文、OpenAI 元数据、脚本帮助、README 与 MANIFEST 中不再出现 `MediatorCore/MediatorRuntime/MediatorBinding` 组合描述。
- zip 检查通过：`dist/mvvm-skills-pack.zip` 共 141 个条目，包含 20 个 skills。
- 编码检查通过：本次修改的中文文本文件均为严格 UTF-8 并带 BOM。

## 2026-07-21

### 变更范围
- 发布前审查并整理 MVVM skills 分发包。
- 修复分发包内 core/governance skills 的中文乱码。
- 将 skill `description` 统一调整为 `Use when...` 触发格式。
- 将 companion skill 目录 `taste-skill` 重命名为 `design-taste-frontend`，保持目录名与 skill name 一致。
- 清理 `ui-ux-pro-max` 中不应发布的 Python `__pycache__`。
- 将包内 README 改写为适合 GitHub 发布的项目首页。
- 将根目录 `LICENSE` 复制到分发包根目录。
- 调整 `create_project.py`，生成含中文的文本文件时写出 UTF-8 BOM。
- 重新生成 `dist/mvvm-skills-pack.zip`。

### 主要修改
- 分发包结构：
  - `dist/mvvm-skills-pack/README.md`
  - `dist/mvvm-skills-pack/MANIFEST.md`
  - `dist/mvvm-skills-pack/LICENSE`
  - `dist/mvvm-skills-pack.zip`
- MVVM core skills：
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
- governance skills：
  - `project-design`
  - `project-planning`
  - `project-mvvm-contract`
  - `project-message-design`
  - `project-implementation`
  - `project-verification`
  - `project-review`
  - `project-retrospective`
- companion skills：
  - `design-taste-frontend`
  - `ui-ux-pro-max`

### 验证
- 等价 skill 结构校验通过：20 个 `SKILL.md`，20 个唯一 skill name，目录名与 frontmatter `name` 一致。
- `create_project.py` 临时创建项目通过，确认项目名替换、未选择 demo 时不复制 demo，生成 README 带 UTF-8 BOM。
- 安装脚本验证通过：Codex 默认安装 20 个 skills，Claude Code `-CoreOnly` 安装 10 个，OpenCode `-NoCompanions` 安装 18 个。
- 编码检查通过：分发包内 134 个文本文件均可严格 UTF-8 解码，含中文文件均带 BOM。
- zip 检查通过：`dist/mvvm-skills-pack.zip` 共 141 个条目，包含 20 个 `SKILL.md`、README、MANIFEST、LICENSE 和三套安装脚本。

### 备注
- 官方 `quick_validate.py` 仍因当前 Python 环境缺少 `yaml` 模块无法运行，本次使用不依赖 PyYAML 的等价结构校验替代。
- `design-taste-frontend` 作为 optional companion 体积较大，后续可考虑拆成独立 companion/vendor 包。

## 2026-06-05

### 变更范围
- 统一 Observe 层业务入口命名，减少 `handleData` / `ObserveData` 双入口混淆。
- 为退订信号增加 QVariant 参数，支持按 `typeName + tag` 精确匹配退订。
- 修复 Logger 便捷宏，补全 `LOG_FATAL` 并使用 `do { ... } while (0)` 包装。
- 删除 `ActorObserve` 中未使用的 `onActorInvoke` slot。
- 更新 README，使其更准确描述当前代码库状态。

### 备注
- 相关修改保持向后兼容：`handleData` 仍可被子类重写，旧的 `Unsubscribe(tag)` 行为保留。
- `Topic::m_lastValue` 保留，用于 `ValueChangedPolicy` 的新旧值比较。

## 2026-04-29

### 变更范围
- 整理架构文档，保留根目录 `README.md` 作为主要架构说明。
- 修复 Mediator/Topic 核心消息链中的 sticky replay 与退订边界问题。
- 修复 Modbus 模块订阅时序问题，并为 `ModbusMasterModel` 增加基础空指针防护。
- 新增 Qt Test 测试骨架，覆盖核心消息链、Policy 和 Modbus 基础防护。
- 整理 Modbus 构建边界，让主程序和 Modbus 测试共用 `MediatorModbus` 目标。

### 验证
- `TopicPolicyTests`、`ModbusModuleTests` 与完整 `ctest` 通过。
- 用户已在本机 VSCode 中确认 `MediatorMVAQt` 主程序构建成功。

## 2026-04-02

### 变更范围
- 将 x86/x64 与 Debug/Release 构建切换统一到 `CMakePresets.json`。
- 在根 `CMakeLists.txt` 中补充架构与 Qt 路径校验。
- 更新 VS Code 工程配置和 Superpowers 设计/实施文档。

### 备注
- 本地构建输出、IDE 配置和临时文件未纳入提交范围。

## 2026-03-24

### 变更范围
- 统一 Mediator Topic 的 tag 定义，减少业务和核心代码中的硬编码字符串。
- 同步完善当前框架实现对应的架构文档。
- 本次提交仅包含源码与文档，不包含构建产物和本地临时文件。

## 2026-12-02 · CHG-20261202-004 远端候选复验

补记文档实现提交及其远端克隆复验。使用说明中的默认目录通过干净构建、两项 Widgets 测试和外部消费。[关闭记录](tracking/changes/CHG-20261202-004.md)

## 2026-12-02 · CHG-20261202-006 联调入口

合并指南和示例历史，保留 CHG-003/004 的记录与结论。统一源码版本、三个运行入口、显示缓冲说明及两种生成工程的步骤。[集成验证](tracking/changes/CHG-20261202-006.md)

## 2026-12-02 · CHG-20261202-006 集成验证

指南加入可复现双亲提交，明确双视图共享 VM 的拥有者。仓库 CTest 12/12、两种生成工程各 2/2，外部三文件消费者退出 0；桌面五个入口的幅值减半后，实际折线峰值均为 0.5。[命令与观测](tracking/changes/CHG-20261202-006.md)
