# 修改日志

## 2026-06-05

### 变更范围
- 统一 Observe 层的业务入口命名，消除 `handleData` / `ObserveData` 双入口混淆。
- 为退订信号增加 QVariant 参数，支持 `typeName + tag` 精确匹配退订。
- 修复 Logger 便捷宏（补全 LOG_FATAL，使用 do-while(0) 包裹）。
- 删除 ActorObserve 中未使用的 `onActorInvoke` slot。
- 更新 README 为准确的当前代码库状态（移除不存在的组件说明）。

### 主要修改

- 命名统一（`core/mediator/Observe.h`）：
  - 新增 `virtual void ObserveData(tag, value) {}` 作为统一业务入口。
  - `handleData` 由纯虚改为虚函数，默认实现调用 `ObserveData`。
  - 所有子类（BaseModel、BaseViewModel、LogModel、Logger、ModbusModuleBase）仍重写 `ObserveData`，完全向后兼容。
  - 涉及文件：`core/mediator/Observe.h`

- ActorObserve 精简（`core/actor/ActorObserve.h/cpp`）：
  - 移除不再声明的 `ObserveData` 纯虚函数（从 Observe 继承）。
  - 移除未使用的 `onActorInvoke` slot。
  - `handleData` 实现对 `ObserveData` 的线程投递逻辑不变。

- 精确退订（`core/mediator/Observe.h/cpp`、`core/mediator/Mediator.h/cpp`）：
  - 新增 `Unsubscribe(tag, value)` 重载，携带 QVariant 类型信息。
  - 新增 `RequestUnsubscribe(Observe*, QString, QVariant)` 信号。
  - `Mediator::OnUnsubscribe(obs, tag, value)` 按 typeName + tag 精确匹配和清理。
  - 旧的 `Unsubscribe(tag)` 保持遍历所有 typeName 的行为（向后兼容）。
  - 涉及文件：`core/mediator/Observe.h`、`core/mediator/Observe.cpp`、`core/mediator/Mediator.h`、`core/mediator/Mediator.cpp`

- Logger 宏修复（`app/log/Logger.h/cpp`）：
  - 修复截断的 `LOG_DEBUG` 宏，补全 `LOG_INFO`、`LOG_WARN`、`LOG_ERROR`、`LOG_FATAL`。
  - 所有宏使用 `do { ... } while(0)` 惯用法包裹。
  - 新增 `Logger::fatal()` 方法。
  - 涉及文件：`app/log/Logger.h`、`app/log/Logger.cpp`

- 文档更新（`README.md`）：
  - 改为准确描述当前库结构（MediatorCore、MediatorRuntime、MediatorBinding、MediatorLogging、MediatorModbus）。
  - 移除不存在组件的文档（Bootstrap、MainWindow、UserModel、SensorModel、AppConfig、Tags.h、app/di/ 等）。
  - 新增 `Unsubscribe(tag, value)` 精确退订的使用示例。
  - 涉及文件：`README.md`

### 备注
- 所有修改保持向后兼容：`handleData` 仍可被子类重写，`Unsubscribe(tag)` 行为不变。
- Topic::m_lastValue 保留：被 ValueChangedPolicy 在 Notify 中消费（比较新旧值）。
- 原计划删除 Topic::m_hasLastValue/m_lastValue 经复核确认不可行——Policy 过滤依赖此字段。

## 2026-04-29

### 变更范围
- 整理架构文档，保留根目录 `README.md` 作为唯一架构说明，删除重复架构文档。
- 修复 Mediator/Topic 核心消息链中的 sticky replay 与退订边界问题。
- 修复 Modbus 模块订阅时序问题，并为 ModbusMasterModel 增加基础空指针防护。
- 新增 Qt Test 测试骨架，覆盖核心消息链、Policy 与 Modbus 基础防护。
- 整理 Modbus 构建边界，让主程序和 Modbus 测试共用同一个 `MediatorModbus` 目标。

### 主要修改
- 文档整理：
  - 按源码修正 `README.md` 中 Actor、Mediator、AppContext、Bootstrap、DI、Modbus、日志、线程模型和目录结构说明。
  - 删除重复的 `docs/MediatorMVAQt 架构文档.md`。

- Mediator 修复：
  - 发布时始终按 `value.typeName() + tag` 缓存最近值，支持晚创建 sticky 订阅者 replay。
  - `OnUnsubscribe()` 遍历所有 typeName，清理同 tag 下同 observer 的全部订阅。
  - 涉及文件：`core/mediator/Mediator.cpp`

- Modbus 修复：
  - `PidPressureModule` 将命令订阅从构造函数移动到 `SetupSubscriptions()`，避免对象接入 Mediator 前订阅信号丢失。
  - `ModbusMasterModel` 在未 `startTcp()` 时安全忽略写操作，`poll()` 空 client 时直接返回，`addModule(nullptr)` 直接返回，重复 `startTcp()` 会释放旧 client。
  - 涉及文件：`model/modbus/PidPressureModule.h`、`model/modbus/PidPressureModule.cpp`、`model/modbus/ModbusMasterModel.cpp`

- 测试：
  - 新增 `tests/CMakeLists.txt`。
  - 新增 `TopicPolicyTests` 覆盖 sticky replay、退订清理和 `ValueChangedPolicy` 行为。
  - 新增 `ModbusModuleTests` 覆盖 PidPressureModule 订阅时序和 ModbusMasterModel 空指针防护。

- 构建边界：
  - 新增 `MediatorModbus` 静态库目标，集中承载 `model/modbus` 生产实现。
  - 主程序与 `ModbusModuleTests` 均改为链接 `MediatorModbus`，避免测试重复列出业务 `.cpp`。
  - 移除 Modbus 类中当前无实际元对象需求的 `Q_OBJECT`，降低无谓 automoc 依赖。

### 备注
- 已通过测试验证核心修复：`TopicPolicyTests`、`ModbusModuleTests` 与完整 `ctest` 均通过。
- 用户已在本机 VSCode 中确认 `MediatorMVAQt` 主程序构建成功；当前沙箱内的主程序构建失败点属于 CMake autogen 派生 `moc.exe/uic.exe` 的环境限制。
- 沙箱内构建需要通过 `/p:UserRootDir=<workspace>/.cache/msbuild-userroot/` 避免访问用户目录下的 MSBuild 属性文件。
- 仓库中已有的 build 目录、本地 IDE 配置和未跟踪临时文件未纳入本次整理范围。

## 2026-04-02

### 变更范围
- 将 x86/x64 与 Debug/Release 的构建切换统一到 `CMakePresets.json`，避免不同平台复用同一个 `build/` 目录。
- 补充 `CMakeLists.txt` 中的架构与 Qt 路径校验，降低错误配置导致的混合构建问题。
- 同步更新 VS Code 工程配置与 Superpowers 设计/实施文档，便于后续维护和复现。

### 主要修改
- 新增 CMake 预设文件，分别为 Win32 与 x64 提供独立构建目录和命名构建入口：
  - `CMakePresets.json`

- 调整项目构建脚本：
  - 保留 `ARCH` 作为校验提示，不再在项目内强行修改生成平台
  - 增加 MSVC 平台与 Qt 安装路径匹配检查
  - 增加 `MEDIATOR_BUILD_TESTS` 选项
  - 为 Windows 构建增加 `windeployqt` 自动部署逻辑
  - 涉及文件：`CMakeLists.txt`

- 更新 VS Code 工程配置：
  - 推荐安装 `ms-vscode.cmake-tools`
  - 强制 CMake Tools 使用 Presets
  - 涉及文件：`.vscode/extensions.json`、`.vscode/settings.json`

- 补充本次改造的设计文档与实施计划：
  - `docs/superpowers/specs/2026-04-02-cmake-presets-build-switching-design.md`
  - `docs/superpowers/plans/2026-04-02-cmake-presets-build-switching-implementation.md`

### 备注
- `.claude/settings.local.json`、`.superpowers/` 临时文件以及旧 `build/` 目录下的本地产物未纳入本次提交。

## 2026-03-24

### 变更范围
- 统一 Mediator Topic 的 Tag 定义，减少业务和核心代码中的硬编码字符串。
- 同步并完善当前框架实现对应的架构文档。
- 本次提交仅包含源码与文档，不包含构建产物和本地临时文件。

### 主要修改
- 新增统一 Tag 定义文件：
  - `app/Tags.h`
- 在构建脚本中纳入 Tag 头文件：
  - `CMakeLists.txt`

- 日志链路改为使用统一 Tag 常量：
  - `app/log/Logger.cpp`
  - `core/model/LogModel.cpp`
  - `core/viewmodel/LogListViewModel.cpp`

- 用户与传感器模块改为使用统一 Tag 常量：
  - `model/UserModel.cpp`
  - `viewmodel/UserViewModel.cpp`
  - `viewmodel/SensorViewModel.cpp`

- 调整核心头文件的 include 路径：
  - `core/actor/ActorObserve.h`
  - `core/mediator/Observe.h`
  - `core/mediator/Topic.h`

- 修改 Mediator 中与互斥锁相关的代码位置（当前为注释状态）：
  - `core/mediator/Mediator.cpp`

- 更新架构文档内容：
  - `docs/MediatorMVAQt 架构文档.md`

### 备注
- `run_trace.db` 删除以及 `build/`、`build_temp/` 等本地构建输出未纳入本次提交。
