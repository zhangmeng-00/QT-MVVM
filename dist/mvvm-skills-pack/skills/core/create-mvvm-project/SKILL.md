---
name: create-mvvm-project
description: "Use when creating a new Qt/C++ MVVM project from the bundled Widgets or QML framework template with optional demo and tests."
---

# Create MVVM Project

## 职责

从本 skill 的 `assets/framework-template/` 复制当前 Qt/C++ MVVM 框架骨架，创建新的项目。
只负责项目骨架创建，不负责功能设计、Model/ViewModel/View 编写、Policy 选择或 tag 契约设计。

不要把 `MediatorCore`、`MediatorRuntime`、`MediatorBinding` 写成用户需求中的顶层框架概念。若模板的 CMake 中存在这些 target，它们只是当前模板内部构建目标；对外说明统一使用“当前 Qt/C++ MVVM 框架模板”或按实际目录 `core/`、`app/` 描述。

## 使用流程

1. 确认新项目名和目标目录。
2. 确认界面技术：`--qml`（Qt Quick/QML 声明式 View）还是默认的 Qt Widgets。
3. 确认是否包含 `demo/`、`tests/`。
4. 运行 `scripts/create_project.py`（必要时加 `--qml`）。
5. 检查新项目中的 `CMakeLists.txt`、`README.md` 的工程名是否已替换。
6. 创建完成后，如需增加功能，继续使用 `$design-mvvm-framework`。

## 模板规则

两个模板变体，由 `--qml` 选择（默认 Widgets，非破坏性）：

- `assets/framework-template/`（默认，Widgets 版）：View 层为 QWidget，含可选 `MediatorBinding`、`MediatorLoggingCore` 和 `MediatorLoggingUi`。
- `assets/framework-template-qml/`（`--qml` 时使用，QML 版）：View 层为 QML，含 `MediatorQml` 和可选 `MediatorLoggingCore`，不复制 Widgets 日志 UI。

两个变体均须提供 **View 事件契约骨架**：
- 每个页面/功能一份事件 ID 契约：C++ 头文件集中定义 senderId 常量（如 `SineViewEventIds.h`，`inline const QString`），禁止在 `.cpp` / `.qml` 散落裸字符串。
- QML 变体额外提供对应的 QML singleton 骨架（如 `SineViewEventIdsQml`，只读 Q_PROPERTY 直接返回 C++ 常量），QML 侧经 `SineViewEventIds.startButton` 访问同一份定义，不重写字符串，防止双源漂移。

两个变体的应用 target 均须提供 **应用层 Bootstrap 骨架**：
- `demo/sinewave/Bootstrap.h/.cpp` 与 `main.cpp` 同属应用 target，不放入 `app/` 框架目录。
- `main.cpp` 在创建 Widgets View 或加载 QML 前调用 `Bootstrap::InstallAll(ctx)`，在 `app.exec()` 返回后调用 `Bootstrap::Shutdown(ctx)`。
- Bootstrap 只装配全局 Model；关闭时按安装逆序在所属线程关闭资源、调用 `AppContext::RemoveComponent()` 销毁组件并清空装配状态以支持再次安装。它不创建 View/ViewModel，也不关闭 `AppContext` 或 Mediator。
- QML 加载失败时先调用 `Bootstrap::Shutdown(ctx)` 再返回。日志未启用时不得出现 Logger 依赖。

两个变体均须排除：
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

## 脚本

从本技能目录运行下列命令。选择 --include-demo 时，业务 Tag 位于 demo/sinewave/app/Tags.h。Widgets 和 QML Charts 示例都使用 QApplication；QML 的 Main.qml 承载顶层窗口。CTest 需在配置时开启 MEDIATOR_BUILD_TESTS。

```powershell
# 默认 Widgets 模板
python scripts/create_project.py --name MyProject --target D:\Work\MyProject --include-demo --include-tests

# QML 变体模板（--qml）
python scripts/create_project.py --name MyQmlProject --target D:\Work\MyQmlProject --qml --include-demo --include-tests
```

参数：
- `--name`：新项目名。
- `--target`：目标目录。
- `--qml`：使用 QML 变体模板 `framework-template-qml`（默认使用 Widgets 模板 `framework-template`）。
- `--include-demo`：复制 `demo/`。
- `--include-tests`：复制 `tests/`。单独使用时构建 TopicPolicyTests；与 demo 一起构建时还会登记 SinewaveDemoTests。

## 输出契约

必须输出：
- 新项目目录及已替换的项目名（CMake `project(...)` 与 README 中的工程名；示例可执行文件仍名为 SinewaveDemo）。
- 使用的模板来源：默认 `assets/framework-template/`（Widgets）；使用 `--qml` 时输出 `assets/framework-template-qml/`（QML），并说明其依赖 Qt Qml/Quick 模块。
- 包含/排除项说明（demo / tests）。
- 下一步 skill 建议（`$design-mvvm-framework` 等）。
- 模板内 EventIds 契约与 QML singleton 骨架（QML 变体）已就位，页面事件无需重写裸字符串。
- 应用 target 内的 `Bootstrap.h/.cpp` 已就位，并说明 `InstallAll` / `Shutdown` 反向关闭、移除、状态重置与重装生命周期。

## 自查清单

- [ ] 是否排除 `.git/`、`build/`、`outputs/`、`.cache/`。
- [ ] 是否排除编译产物。
- [ ] 是否替换 CMake `project(...)`。
- [ ] 是否按选项包含 demo/tests。
- [ ] 使用 `--qml` 时，是否正确复制 `framework-template-qml`（检查 Qt Charts 示例的 `main.cpp` 使用 `QApplication` + `QQmlApplicationEngine` 加载 `Main.qml` 窗口，示例目标链接 Widgets 和 Charts）。
- [ ] 模板页面是否自带 EventIds 契约（C++ 集中常量）与 QML singleton 骨架，无裸 senderId。
- [ ] 两个模板的应用 target 是否都包含 `Bootstrap.h/.cpp`，且 UI 加载前调用 `InstallAll`、事件循环返回后调用 `Shutdown`。
- [ ] Bootstrap 是否仅管理全局 Model，未放入 `app/`，也未创建 View/ViewModel。
- [ ] Bootstrap 是否反向关闭资源并 `RemoveComponent`、清空状态且支持再次安装。
- [ ] QML 加载失败时是否先执行 `Shutdown`，且默认路径没有 Logger 依赖。
- [ ] 是否说明模板来源（`framework-template` 或 `framework-template-qml`）及其依赖。
- [ ] 是否输出下一步 skill 建议。
