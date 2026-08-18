---
name: create-mvvm-project
description: "Use when creating a new Qt/C++ MVVM project from the bundled framework template; 用于复制 assets/framework-template、替换项目名、可选包含 demo/tests/modbus，并提示下一步使用 design-mvvm-framework。"
---

# Create MVVM Project

## 职责

从本 skill 的 `assets/framework-template/` 复制当前 Qt/C++ MVVM 框架骨架，创建新的项目。
只负责项目骨架创建，不负责功能设计、Model/ViewModel/View 编写、Policy 选择或 tag 契约设计。

不要把 `MediatorCore`、`MediatorRuntime`、`MediatorBinding` 写成用户需求中的顶层框架概念。若模板的 CMake 中存在这些 target，它们只是当前模板内部构建目标；对外说明统一使用“当前 Qt/C++ MVVM 框架模板”或按实际目录 `core/`、`app/`、`ext/binding/` 描述。

## 使用流程

1. 确认新项目名和目标目录。
2. 确认界面技术：`--qml`（Qt Quick/QML 声明式 View）还是默认的 Qt Widgets。
3. 确认是否包含 `demo/`、`tests/`、`model/modbus/`。
4. 运行 `scripts/create_project.py`（必要时加 `--qml`）。
5. 检查新项目中的 `CMakeLists.txt`、`README.md`、应用名是否已替换。
6. 创建完成后，如需增加功能，继续使用 `$design-mvvm-framework`。

## 模板规则

两个模板变体，由 `--qml` 选择（默认 Widgets，非破坏性）：

- `assets/framework-template/`（默认，Widgets 版）：View 层为 QWidget，含 `ext/binding/`（MediatorBinding）与 `ext/logging/`（LogListView），`main.cpp` 使用 `QApplication`。
- `assets/framework-template-qml/`（`--qml` 时使用，QML 版）：View 层为 QML 声明式界面，含 `ext/qml/`（QmlMediatorBridge + 注册宏），不含 `ext/binding/`、`ext/logging/`；`main.cpp` 使用 `QGuiApplication` + `QQmlApplicationEngine`，构建需要 Qt 的 **Qml / Quick** 模块（demo 另需 Charts）。QML 变体的 README 已注明该依赖。

两个变体均须提供 **View 事件契约骨架**：
- 每个页面/功能一份事件 ID 契约：C++ 头文件集中定义 senderId 常量（如 `SineViewEventIds.h`，`inline const QString`），禁止在 `.cpp` / `.qml` 散落裸字符串。
- QML 变体额外提供对应的 QML singleton 骨架（如 `SineViewEventIdsQml`，只读 Q_PROPERTY 直接返回 C++ 常量），QML 侧经 `SineViewEventIds.startButton` 访问同一份定义，不重写字符串，防止双源漂移。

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

```powershell
# 默认 Widgets 模板
python scripts/create_project.py --name MyProject --target D:\Work\MyProject --include-demo --include-tests --include-modbus

# QML 变体模板（--qml）
python scripts/create_project.py --name MyQmlProject --target D:\Work\MyQmlProject --qml --include-demo --include-tests --include-modbus
```

参数：
- `--name`：新项目名。
- `--target`：目标目录。
- `--qml`：使用 QML 变体模板 `framework-template-qml`（默认使用 Widgets 模板 `framework-template`）。
- `--include-demo`：复制 `demo/`。
- `--include-tests`：复制 `tests/`。
- `--include-modbus`：复制 `model/modbus/`。

## 输出契约

必须输出：
- 新项目目录及已替换的项目名（CMake `project(...)`、README、应用名）。
- 使用的模板来源：默认 `assets/framework-template/`（Widgets）；使用 `--qml` 时输出 `assets/framework-template-qml/`（QML），并说明其依赖 Qt Qml/Quick 模块。
- 包含/排除项说明（demo / tests / modbus）。
- 下一步 skill 建议（`$design-mvvm-framework` 等）。
- 模板内 EventIds 契约与 QML singleton 骨架（QML 变体）已就位，页面事件无需重写裸字符串。

## 自查清单

- [ ] 是否排除 `.git/`、`build/`、`outputs/`、`.cache/`。
- [ ] 是否排除编译产物。
- [ ] 是否替换 CMake `project(...)`。
- [ ] 是否按选项包含 demo/tests/modbus。
- [ ] 使用 `--qml` 时，是否正确复制 `framework-template-qml`（检查 `main.cpp` 为 `QGuiApplication` + `QQmlApplicationEngine`，而非 `QApplication`）。
- [ ] 模板页面是否自带 EventIds 契约（C++ 集中常量）与 QML singleton 骨架，无裸 senderId。
- [ ] 是否说明模板来源（`framework-template` 或 `framework-template-qml`）及其依赖。
- [ ] 是否输出下一步 skill 建议。
