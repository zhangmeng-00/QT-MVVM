---
name: write-qml-view
description: "Use when implementing a QML View layer (.qml file) with declarative bindings, event forwarding, component nesting, and QML style interfaces without business logic; 用于编写 Qt Quick/QML View 文件。"
---

# Write QML View

## 职责

编写 QML View 文件（.qml），负责控件、布局、子 View、声明式绑定、事件转发和样式接口。与 `write-view`（Qt Widgets）对应，但路径完全不同：View 是 `.qml` 文件而非 C++ 类，绑定用 QML 声明式绑定而非 `Binding::BindProperty`，事件用语义方法而非 senderId 统一入口。

## View 类型

先判断 View 类型：
- 顶层 View：由 `QQmlApplicationEngine` 加载的根 QML 文件（通常是 `ApplicationWindow`）。
- 页面 View：由 `StackView` / `Loader` 加载的页面级 QML 文件。
- 子组件 View：服务局部 UI，被其他 QML 文件实例化。
- 图表 View：允许 UI-only 的绘图刷新。
- 表单 View：控件输入和校验提示展示。

## 输入契约

编写前应明确：
- View 名称（`.qml` 文件名）。
- 对应 ViewModel 类型（`qmlRegisterType` 注册的类，如 `SineViewModel`）。
- 控件清单。
- 布局结构。
- 声明式绑定清单。
- 事件转发清单。
- 子 View 清单。
- 样式需求（Material/Universal 主题、Palette、自定义样式文件）。

## 规则

- QML View 声明/引用自己的 ViewModel：`property SineViewModel vm: SineViewModel {}`。
- ViewModel 通过 `AppContext::instance().ConnectObserve(vm)` 注册，可在 `Component.onCompleted` 中完成，也可由 C++ 侧统一注册。
- 使用 QML 声明式绑定（`text: vm.temperature`），**不使用** `Binding::BindProperty`——那是 Widgets 的绑定机制，QML 引擎自带绑定求值。
- 事件转发用语义方法：`onClicked: vm.start()`，**不用** `vm.onClicked("startBtn")` senderId 模式，那是 Widgets convention。
- `Q_INVOKABLE` 方法调用注意：QML 调用 `invokeMethod` 时忽略 C++ 默认参数，调用必须显式传全部参数（或方法本身不依赖默认参数）。
- 预留 QML 样式接口（Material/Universal 主题、Palette、自定义样式文件），具体样式填充交给 `write-qml-style`。
- 不写业务逻辑。
- 不直接调用 Model。
- 默认不直接 `publish()`，除非 QmlMediatorBridge 轻量场景明确需要。
- ViewModel 不应加载样式或设置控件样式。

## 构造流程

推荐顺序：
1. `import` 声明。
2. 根元素 + ViewModel 属性声明。
3. 布局（anchors / Row / Column / Grid / StackView）。
4. 绑定（声明式属性绑定）。
5. 事件（语义方法转发）。
6. 样式接口（主题 / Palette / 样式文件引用）。

## 绑定规则

- 使用 QML 声明式绑定，方向是 ViewModel 属性到 View 控件属性（VM → View）。
- 不做 Model 到 View 的绑定。
- 复杂 UI 更新可用 `Connections` 配合 UI-only 函数，绑定表达式里只放与 View 相关的取值逻辑。
- QML 绑定支持表达式、条件与格式化：`text: vm.temperature.toFixed(1) + " °C"`。

## 事件转发规则

控件事件直接转发到 ViewModel 的语义方法：

```qml
Button {
    text: "启动"
    onClicked: vm.start()   // 语义方法，非 onClicked(senderId)
}
```

为什么不复用 `onClicked(senderId)`：那是 Widgets 的 convention——多个控件共用一个统一入口，靠 senderId 区分来源。QML 每个控件自带 signal handler（`onClicked`、`onTextChanged`、`onValueChanged`），来源天然隔离，直接调用语义方法更简洁、可读性更高，也避免 ViewModel 出现 `if (senderId == "startBtn")` 式的分支。

## 样式接口规则

- 选择主题：Material（默认）或 Universal（Fluent 风格），在根元素设置 `Material.theme` / `Material.accent` 等 attached property。
- Palette 定义：需要全局颜色变量时用 Theme 单例（见 `write-qml-style`），控件颜色引用单例属性。
- 自定义样式文件：`qml/styles/` 下按主题分文件，View 通过属性或顶层配置引用。
- 默认样式 fallback：不配置主题时控件走 Qt 默认外观，不崩溃；外部或父 View 可覆盖。

## 推荐模式

```qml
// SineView.qml
import QtQuick 2.15
import QtQuick.Controls 2.15
import MyFramework.Qml 1.0

Item {
    id: root
    property SineViewModel vm: SineViewModel {
        Component.onCompleted: {
            // 注册到 AppContext（若 C++ 侧未注册）
            // AppContext.instance().ConnectObserve(this)
        }
    }

    Text {
        text: "● " + vm.status
        color: vm.statusColor
    }

    Button {
        text: "启动"
        onClicked: vm.start()   // 语义方法，非 onClicked(senderId)
    }
}
```

注：qml 代码块语言标记用 `qml`，与 Widgets 的 `cpp` 区分；`Q_INVOKABLE` 方法在 QML 中调用时需显式传全部参数（C++ 默认参数被忽略）。

## 自查清单

- [ ] ViewModel 是否在 QML 中声明（`property XxxViewModel vm: XxxViewModel {}`）。
- [ ] ViewModel 是否注册到 AppContext（`Component.onCompleted` 或 C++ 侧）。
- [ ] 绑定是否从 ViewModel 到 View，且用的是声明式绑定而非 `Binding::BindProperty`。
- [ ] 事件是否用语义方法转发（`onClicked: vm.start()`），未出现 senderId 模式。
- [ ] 是否预留样式接口（Material/Universal / Palette / 样式文件）。
- [ ] 是否没有业务逻辑和 Model 调用。
- [ ] `Q_INVOKABLE` 调用是否显式传全参数，未依赖 C++ 默认参数。

## 不负责

- 不写业务逻辑。
- 不直接调用 Model。
- 不创建后台 Model。
- 不设计 Policy。
- 不编写样式内容（交给 `write-qml-style`）。
