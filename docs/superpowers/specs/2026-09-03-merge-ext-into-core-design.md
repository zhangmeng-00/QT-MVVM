# 将 ext 目录合并到 core 的设计规格

## 1. 背景

框架当前把基础消息能力放在 `core/`，把 Binding、Logging 和 QML 放在 `ext/`。这些模块虽然物理上位于扩展目录，但已经是框架正式维护和随模板发布的组成部分。用户希望取消 `ext/` 这一层目录，使框架代码统一位于 `core/` 下，同时不能让可选模块污染 `MediatorCore` 的轻量依赖边界。

## 2. 目标

- 删除源码、模板和文档中的 `ext/` 目录层级。
- 将现有扩展模块迁入 `core/` 的独立子目录。
- 保持现有 CMake target 名称、功能开关和 C++ include 方式兼容。
- 保持 `MediatorCore` 只依赖 Qt Core。
- 同步主仓库、Widgets/QML 模板、skills、验证脚本和发布 ZIP。

## 3. 非目标

- 不把 Binding、Logging 或 QML 的源文件直接编译进 `MediatorCore` target。
- 不改变 Mediator tag、Policy、BaseModel/BaseViewModel 队列语义或 View 事件契约。
- 不新增功能、不重写模块实现、不改变日志的可选定位。
- 不处理 Sensor Demo、DeepSeek Harness、IDE 配置或 build 产物。

## 4. 目录映射

| 当前目录 | 目标目录 | CMake target |
| --- | --- | --- |
| `ext/binding` | `core/binding` | `MediatorBinding` |
| `ext/logging-core` | `core/logging` | `MediatorLoggingCore` |
| `ext/logging` | `core/logging-ui` | `MediatorLoggingUi` |
| `ext/qml` | `core/qml` | `MediatorQml` |

迁移后删除空的 `ext/` 目录和根目录的 `add_subdirectory(ext)`。不保留转发目录或重复副本。

## 5. 构建架构

根 `CMakeLists.txt` 使用唯一且固定的目标声明顺序：

1. `add_subdirectory(core)`，只定义基础 `MediatorCore`；
2. `add_subdirectory(app)`，定义依赖 MediatorCore 的 `MediatorRuntime`；
3. 根据现有有效开关进入 `core/` 下的可选模块目录。

可选模块入口由根 CMake 在 `MediatorRuntime` 定义后统一管理：

- `MEDIATOR_BINDING_EFFECTIVE` → `add_subdirectory(core/binding)`
- `MEDIATOR_LOGGING_CORE_EFFECTIVE` → `add_subdirectory(core/logging)`
- `MEDIATOR_ENABLE_LOGGING_UI` → `add_subdirectory(core/logging-ui)`
- `MEDIATOR_ENABLE_QML` → 加载 Qt Qml/Quick 后 `add_subdirectory(core/qml)`

各子目录继续定义独立 target。其依赖保持如下：

| Target | 依赖 |
| --- | --- |
| `MediatorCore` | Qt Core |
| `MediatorBinding` | MediatorCore、Qt Widgets |
| `MediatorLoggingCore` | MediatorCore、Qt Core |
| `MediatorLoggingUi` | MediatorCore、MediatorLoggingCore、MediatorBinding、Qt Widgets、Qt Sql |
| `MediatorQml` | MediatorCore、MediatorRuntime、Qt Qml |

根 CMake 保留现有开关和有效值计算并移除 `add_subdirectory(ext)`。可选模块不在 `core/CMakeLists.txt` 内进入，避免 `MediatorQml` 创建时 `MediatorRuntime` 尚未定义。此顺序不得在实施阶段另行分叉。

### 5.1 安装边界

`core/CMakeLists.txt` 当前递归安装整个 `core/` 下的头文件。迁移前必须把该规则改为只安装基础目录 `actor/`、`mediator/`、`model/`、`policy/`、`viewmodel/`，确保可选模块不会进入 `include/MediatorCore`。

各 target 的安装头文件目录固定如下：

| Target | 安装目录 |
| --- | --- |
| `MediatorCore` | `include/MediatorCore` |
| `MediatorBinding` | `include/MediatorBinding` |
| `MediatorLoggingCore` | `include/MediatorLoggingCore` |
| `MediatorLoggingUi` | `include/MediatorLoggingUi` |
| `MediatorQml` | `include/MediatorQml` |

Binding、LoggingCore、LoggingUi、Qml 的 CMake 都必须声明 `BUILD_INTERFACE`、`INSTALL_INTERFACE`、头文件安装和 target 安装。不得依靠 Core 的递归安装顺带发布可选模块。

所有框架 targets 加入现有统一导出集 `MediatorCoreTargets`，通过一个 `find_package(MediatorCore CONFIG REQUIRED)` 提供以下 namespaced targets：

- `Mediator::MediatorCore`
- `Mediator::MediatorRuntime`
- `Mediator::MediatorBinding`（构建时启用才存在）
- `Mediator::MediatorLoggingCore`（构建时启用才存在）
- `Mediator::MediatorLoggingUi`（构建时启用才存在）
- `Mediator::MediatorQml`（构建时启用才存在）

`MediatorCoreConfig.cmake` 根据构建时启用的模块生成必要的 `find_dependency(Qt5 COMPONENTS ...)`，确保导入 target 的传递 Qt 依赖可解析。现有 `find_package(MediatorCore)` 和 `Mediator::MediatorCore` 用法保持兼容，不新增并行 package 名称。

## 6. API 与兼容性

- 保留所有 target 名称和开关名称。
- 保留 `#include "Binding.h"`、`#include "Logger.h"` 等现有 include 形式。
- 更新 target 的 `BUILD_INTERFACE` 和安装目录，使调用方不依赖源码物理路径。
- 仓库内所有 `${CMAKE_SOURCE_DIR}/ext/...` 和文档中的 `ext/...` 一次性迁移到 `core/...`。
- 不提供旧 `ext/` 路径兼容层，避免双来源和长期维护成本。

## 7. 运行时行为

本次只改变物理组织与构建入口，不改变运行时数据流：

```text
Publish -> Mediator -> Topic/Policy -> ActorObserve
        -> BaseModel/BaseViewModel queue -> registered handler
```

日志继续可选并由 AppContext 托管、显式注入。QML Bridge 继续只允许明确批准的系统级消息。Binding 继续是 ViewModel 到 Widgets View 的单向属性绑定。

## 8. 模板与 skills 同步

- Widgets 和 QML 模板采用相同目录映射。
- `create-mvvm-project` 生成结果不得包含 `ext/`。
- 更新 `create-mvvm-project`、`write-*`、`design-*` 和 governance skills 中的路径说明。
- 更新根 README、架构说明、使用说明、模板 README、包 README/MANIFEST。
- 修改模板同步脚本，使源码与模板的 `core/` 内容可以按变体 allowlist 正确比较。
- 重建 `dist/mvvm-skills-pack.zip`，禁止包含旧 `ext/` 路径、build、IDE 或缓存文件。

## 9. 错误处理与迁移风险

- 若移动后出现找不到头文件，优先修正对应 target 的公开 include 目录，不在消费者中增加大量相对路径。
- 若 QML 因 target 声明顺序失败，应调整可选模块进入时机，而不是让 `MediatorCore` 链接 Runtime/QML。
- 若安装导出冲突，应为各独立 target 保持各自安装边界，不把可选头文件混入 `include/MediatorCore`。
- 文件移动使用 Git 可识别的迁移，避免删除后手工重写造成历史丢失。

## 10. 验收标准

1. 仓库活动源码、CMake、模板、skills 和当前使用文档不再把 `ext/` 作为有效路径或构建入口，也不存在 `add_subdirectory(ext)`；本迁移规格及历史记录中的旧路径对照不计为失败。
2. 仓库根目录不存在 `ext/`。
3. `MediatorCore` 的链接依赖仍只有 Qt Core。
4. 原 target 名称和构建开关保持不变。
5. 主工程 x86 Debug 配置、完整构建和 CTest 通过，至少覆盖 BaseViewModel、Topic/Policy、Bootstrap、日志 UI 和 QML 相关现有测试。
6. 新生成并实际构建以下组合：
   - Widgets，无日志；
   - Widgets + LoggingCore；
   - Widgets + LoggingUi；
   - QML + LoggingCore。
7. 生成的无日志 Widgets 项目运行 CTest 通过。
8. 模板同步校验内容差异为 0，skills 校验无失败。
9. 发布 ZIP 不包含 `ext/`、Modbus、旧 Logger 单例/宏路径或构建产物。
10. 执行 CMake install 后，最小消费者只设置安装前缀，调用 `find_package(MediatorCore CONFIG REQUIRED)`，再分别链接已启用的 `Mediator::*` targets 并包含其公开头文件；验证安装树不依赖源码目录，也不会把可选头文件安装进 `include/MediatorCore`。

## 11. 交付边界

实施完成后先报告修改清单、构建测试证据和剩余风险。是否提交实现代码由用户在实施阶段另行决定；本规格文档按 brainstorming 流程单独提交。
