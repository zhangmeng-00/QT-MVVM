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

## 自查清单

- [ ] 是否排除 `.git/`、`build/`、`outputs/`、`.cache/`。
- [ ] 是否排除编译产物。
- [ ] 是否替换 CMake `project(...)`。
- [ ] 是否按选项包含 demo/tests/modbus。
- [ ] 使用 `--qml` 时，是否正确复制 `framework-template-qml`（检查 `main.cpp` 为 `QGuiApplication` + `QQmlApplicationEngine`，而非 `QApplication`）。
- [ ] 是否输出下一步 skill 建议。
