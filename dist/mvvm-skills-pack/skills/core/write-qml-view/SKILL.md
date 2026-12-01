---
name: write-qml-view
description: "Use when implementing a QML View layer (.qml file) with declarative bindings, event forwarding, component nesting, and QML style interfaces without business logic; 用于编写 Qt Quick/QML View 文件。"
---

# Write QML View

## 职责

编写 QML View 文件（.qml），负责控件、布局、子 View、声明式绑定、事件转发和样式接口。与 `write-view`（Qt Widgets）对应，但路径完全不同：View 是 `.qml` 文件而非 C++ 类，绑定用 QML 声明式绑定而非 `Binding::BindProperty`，事件用 `BaseViewModel` 基类虚方法契约（`onClicked` 等）而非子类语义方法。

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

- QML View 声明/引用自己的 ViewModel：`property BaseViewModel vm: SineViewModel {}`（基类类型声明 + 子类实例化，View 只依赖基类契约，不依赖具体类型）。
- ViewModel 通过 `AppContext::instance().ConnectObserve(vm)` 注册，可在 `Component.onCompleted` 中完成，也可由 C++ 侧统一注册。
- 使用 QML 声明式绑定（`text: vm.temperature`），**不使用** `Binding::BindProperty`——那是 Widgets 的绑定机制，QML 引擎自带绑定求值。
- 事件通道用基类虚方法契约：`onClicked: vm.onClicked(SineViewEventIds.startButton)`，虚分派到子类 override；**不用** `vm.start()` 等子类语义方法——基类契约中不存在，View 依赖它就会耦合具体类型。
- 数据通道用子类 Q_PROPERTY：`text: vm.status`、`points: vm.points`，属性声明在具体 ViewModel 子类。
- `Q_INVOKABLE` 方法调用注意：QML 调用 `invokeMethod` 时忽略 C++ 默认参数，调用必须显式传全部参数（或方法本身不依赖默认参数）。
- 预留 QML 样式接口（Material/Universal 主题、Palette、自定义样式文件），具体样式填充交给 `write-qml-style`。
- 不写业务逻辑。
- 不直接调用 Model。
- **不创建、不获取全局共享 Model**：全局 Model 由 `Bootstrap::InstallAll` 经 `AddComponent` 创建；QML View 不得调用 `Bootstrap` getter 获取 Model 并跨层直接调用。
- **只创建自己的 ViewModel**：QML View 声明/实例化自己的 ViewModel，不创建其他全局组件。
- 默认不直接 `publish()`，除非 QmlMediatorBridge 轻量场景明确需要。
- ViewModel 不应加载样式或设置控件样式。

## 构造流程

推荐顺序：
1. `import` 声明。
2. 根元素 + ViewModel 属性声明。
3. 布局（anchors / Row / Column / Grid / StackView）。
4. 绑定（声明式属性绑定）。
5. 事件（基类虚方法转发）。
6. 样式接口（主题 / Palette / 样式文件引用）。

## 绑定规则

- 使用 QML 声明式绑定，方向是 ViewModel 属性到 View 控件属性（VM → View）。
- 不做 Model 到 View 的绑定。
- 复杂 UI 更新可用 `Connections` 配合 UI-only 函数，绑定表达式里只放与 View 相关的取值逻辑。
- QML 绑定支持表达式、条件与格式化：`text: vm.temperature.toFixed(1) + " °C"`。

## 事件转发规则

控件事件通过 `BaseViewModel` 基类虚方法契约转发到 ViewModel，虚分派到子类 override 后，由子类按 `senderId` 路由到不同命令：

```qml
Button {
    text: "启动"
    onClicked: vm.onClicked(SineViewEventIds.startButton)   // 基类虚方法契约，senderId 标识控件
}
```

事件通道与数据通道分离：

- **事件通道**：控件操作调用 `BaseViewModel` 基类虚方法（`onClicked` / `onValueChangedDouble` / `onTextChanged` 等），虚分派到具体子类 override。View 只依赖基类虚方法签名，不依赖具体 ViewModel 类型。
- **数据通道**：View 通过 Q_PROPERTY 访问具体属性（`vm.status`、`vm.points`），属性声明在子类。

`BaseViewModel` 内置 `Q_INVOKABLE virtual` 事件虚方法：`onClicked` / `onPressed` / `onReleased` / `onToggled` / `onStateChanged` / `onCurrentIndexChanged` / `onCurrentTextChanged` / `onValueChanged` / `onValueChangedDouble` / `onTextChanged` / `onTextEdited` / `onReturnPressed`。View 只调用这些虚方法，不调用子类自定义语义方法（如 `vm.start()`）——语义方法不在基类契约中，View 依赖它就会耦合具体类型，破坏 View 与 VM 的解耦。

senderId 一律取 **EventIds 单例**（如 `SineViewEventIds.startButton`）：该单例由 C++ 事件 ID 头文件（`SineViewEventIds.h`）作为唯一字符串来源，只读属性直接返回 C++ 常量；禁止在 QML 中散落裸字符串，禁止在 singleton 中重写一份字符串（防双源漂移）。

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
    // 基类类型声明 + 子类实例化：View 只依赖 BaseViewModel 虚方法契约，
    // 数据属性（status/statusColor 等）通过 Q_PROPERTY 从子类读取
    property BaseViewModel vm: SineViewModel {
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
        onClicked: vm.onClicked(SineViewEventIds.startButton)   // 基类虚方法契约，senderId 路由
    }
}
```

注：qml 代码块语言标记用 `qml`，与 Widgets 的 `cpp` 区分；`Q_INVOKABLE` 方法在 QML 中调用时需显式传全部参数（C++ 默认参数被忽略）。

## 自查清单

- [ ] ViewModel 是否在 QML 中声明（`property BaseViewModel vm: SineViewModel {}`，基类类型 + 子类实例）。
- [ ] ViewModel 是否注册到 AppContext（`Component.onCompleted` 或 C++ 侧）。
- [ ] 绑定是否从 ViewModel 到 View，且用的是声明式绑定而非 `Binding::BindProperty`。
- [ ] 事件是否用基类虚方法转发（`onClicked: vm.onClicked(SineViewEventIds.startButton)`），未出现 `vm.start()` 等子类语义方法。
- [ ] senderId 是否全部来自 EventIds 单例，QML 无裸字符串。
- [ ] 是否预留样式接口（Material/Universal / Palette / 样式文件）。
- [ ] 是否没有业务逻辑和 Model 调用。
- [ ] 是否未创建/获取全局共享 Model、未调用 `Bootstrap` getter（只创建自己的 ViewModel）。
- [ ] `Q_INVOKABLE` 调用是否显式传全参数，未依赖 C++ 默认参数。

## 不负责

- 不写业务逻辑。
- 不直接调用 Model。
- 不创建后台 Model。
- 不设计 Policy。
- 不编写样式内容（交给 `write-qml-style`）。
