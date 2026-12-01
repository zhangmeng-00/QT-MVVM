# View 事件契约与 Mediator 消息类型设计

**创建日期**：2026-08-13  
**状态**：已确认，待实施  
**范围**：BaseViewModel 事件契约、senderId 管理、Mediator 发布订阅消息类型、相关 Skills 与模板/Demo 同步。

---

## 1. 目标

将 View 与具体 ViewModel 的**事件通道**解耦：View 只依赖 `BaseViewModel` 的虚方法契约，具体 ViewModel 子类重写对应虚方法处理业务。

同时统一 Mediator 消息载荷原则：优先使用 Qt 通用类型、`QVariantMap`、`QVariantList`，仅在必要时引入自定义元类型注册。

---

## 2. 核心架构契约

### 2.1 双通道边界

```text
事件通道（解耦）：
View → BaseViewModel::onClicked/onValueChanged 等虚方法 → 子类 override

数据通道（保留具体属性）：
具体 ViewModel Q_PROPERTY / signal → View
```

| 通道 | View 依赖 | 规则 |
|------|-----------|------|
| 事件通道 | `BaseViewModel` | 控件操作只调用基类 `Q_INVOKABLE virtual` 事件方法。|
| 数据通道 | 具体 ViewModel 的 Q_PROPERTY/signal | View 可通过元对象属性绑定读取 `status`、`points` 等子类属性；Widgets 连接子类特有 signal 时仅允许局部 `qobject_cast`。|

### 2.2 事件虚方法契约

`BaseViewModel` 是 View 层唯一允许直接依赖的事件接口，包含：

- `onClicked(senderId)`、`onPressed(senderId)`、`onReleased(senderId)`、`onToggled(checked, senderId)`
- `onStateChanged(state, senderId)`
- `onCurrentIndexChanged(index, senderId)`、`onCurrentTextChanged(text, senderId)`
- `onValueChanged(value, senderId)`、`onValueChangedDouble(value, senderId)`
- `onTextChanged(text, senderId)`、`onTextEdited(text, senderId)`、`onReturnPressed(senderId)`

所有方法均为 `Q_INVOKABLE virtual`。Widgets signal/slot 与 QML 元对象调用都会经 C++ 虚分派进入具体 ViewModel 子类的 override。

禁止 View 调用 `start()`、`stop()` 等子类业务语义方法；View 只表达 UI 事件，业务命令由具体 ViewModel 的虚方法 override 决定。

### 2.3 Widgets View 规则

```cpp
class MainView : public QWidget {
    // 事件通道：只持有基类契约
    BaseViewModel* m_viewModel = nullptr;
};

QObject::connect(button, &QPushButton::clicked, this, [this]() {
    m_viewModel->onClicked(MainViewEventIds::StartButton);
});
```

- 成员保存 `BaseViewModel*`。
- 控件事件只调用基类虚方法。
- 连接子类特有 signal 或读取子类 Q_PROPERTY 时，局部 `qobject_cast<ConcreteViewModel*>`，不得把成员重新定义为具体类型。

### 2.4 QML View 规则

```qml
property BaseViewModel vm: SineViewModel {}

Button {
    text: "启动"
    onClicked: vm.onClicked(SineViewEventIds.startButton)
}

Text {
    text: vm.status
}
```

- QML 属性声明为 `BaseViewModel` 类型，实际实例可以是已注册的具体 ViewModel 子类。
- C++ 启动器需先注册 `BaseViewModel`，再注册具体 ViewModel。
- QML 事件调用基类虚方法；具体数据绑定仍通过子类 Q_PROPERTY 名称走元对象访问。

---

## 3. senderId（事件来源标识）

### 3.1 定义

`senderId` 是 **View 内部 UI 事件来源的稳定标识**，用于区分同一类事件的不同控件。

它不是：

- Mediator tag；
- Model/ViewModel 间的发布订阅消息；
- 业务状态；
- 控件显示文本。

例如：

```cpp
namespace SineViewEventIds {
inline const QString StartButton = QStringLiteral("sine/start");
inline const QString PauseButton = QStringLiteral("sine/pause");
inline const QString StopButton = QStringLiteral("sine/stop");
inline const QString FrequencySlider = QStringLiteral("sine/frequency");
}
```

### 3.2 作用

同一个 `BaseViewModel::onClicked()` 可承接多个按钮事件；子类根据事件 ID 决定要发布哪个业务命令：

```cpp
void SineViewModel::onClicked(const QString& senderId)
{
    if (senderId == SineViewEventIds::StartButton) {
        Publish(QStringLiteral("sine/cmd/start"), true);
    }
}
```

View 只表达“哪个控件发生了什么 UI 事件”，不认识 `sine/cmd/start` 等业务 tag。

### 3.3 约束

1. senderId 必须集中定义，禁止在 `.cpp` 或 `.qml` 中散落裸字符串（如 `"startBtn"`）。
2. 每个功能/页面拥有一份事件 ID 契约。
3. Widgets 与 QML 必须复用同一份事件 ID 定义。
4. C++ 使用 `QStringLiteral` 常量；QML 通过对应的 QML singleton/只读属性访问同一份 ID。
5. senderId 改名是 UI 契约变更，需要同步 View 与具体 ViewModel override 并加测试。

### 3.4 C++ / QML 单源实现

每个页面采用一份 C++ 事件 ID 头文件作为唯一字符串来源，例如：

```cpp
namespace SineViewEventIds {
inline const QString StartButton = QStringLiteral("sine/start");
inline const QString StopButton = QStringLiteral("sine/stop");
}
```

为 QML 提供对应的 `QObject` singleton（例如 `SineViewEventIdsQml`），其只读属性直接返回上述 C++ 常量；启动器使用 `qmlRegisterSingletonInstance` 或 Qt5 等价注册方式暴露为 `SineViewEventIds`。禁止在 QML singleton 中重新写一份字符串，防止双源漂移。

---

## 4. Mediator 消息载荷类型

### 4.1 优先级

发布订阅消息的 QVariant 载荷按以下优先级选择：

| 优先级 | 类型 | 适用场景 |
|--------|------|---------|
| 1 | `bool` / `int` / `double` / `QString` / `QColor` / `QByteArray` | 单值状态、参数、命令、文本、颜色、二进制 |
| 2 | `QVariantMap` | 多字段轻量结构化载荷 |
| 3 | `QVariantList` | 集合；元素优先为基础类型或 QVariantMap |
| 4 | 自定义类型 | 仅在前三级无法清晰表达时使用 |

### 4.2 QVariantMap 规范

多字段消息优先 `QVariantMap`：

```cpp
QVariantMap point{
    {QStringLiteral("t"), elapsedSeconds},
    {QStringLiteral("y"), sampleValue},
};
Publish(QStringLiteral("sine/point"), point);
```

字段 key 必须：

- 使用稳定、清晰的 lowerCamelCase 或既有业务命名；
- 在 `design-mediator-message` 消息契约表中集中列出；
- 不得依赖控件 objectName 或 senderId；
- 对 QML 可直接使用 `point.t`、`point.y`。

### 4.3 自定义类型准入

仅满足任一条件时允许自定义类型：

- 字段复杂，`QVariantMap` 嵌套已严重损害可读性或类型安全；
- 同一结构跨多个模块复用且需要编译期约束；
- 类型承载不可由通用类型明确表达的业务语义。

准入后必须：

1. 集中定义在业务相邻目录；
2. `Q_DECLARE_METATYPE(TypeName)`；
3. 跨线程前 `qRegisterMetaType<TypeName>("TypeName")`；
4. 在首次 Subscribe/Publish 前注册；
5. 在消息契约中说明为什么通用类型或 QVariantMap 不足。

---

## 5. Skills 落实范围

| Skill/资产 | 必须落实的规则 |
|------------|----------------|
| `write-view` | `BaseViewModel*` 成员、虚方法事件转发、局部 qobject_cast 数据通道例外、EventIds 禁止裸字符串。|
| `write-qml-view` | `property BaseViewModel vm`、虚方法事件调用、QML EventIds singleton、Q_PROPERTY 数据绑定。|
| `write-viewmodel` | 子类 override 事件虚方法；按 EventIds 比较；禁止新增 View 调用的业务语义方法。|
| `design-mvvm-framework` | 跨层设计输出 View 事件契约表和数据属性表。|
| `design-mediator-message` | 输出载荷类型选择理由，通用类型/QVariantMap/QVariantList 优先。|
| `project-mvvm-contract` | 禁止 View 调具体 VM 业务方法、禁止裸 senderId、禁止无必要自定义消息类型。|
| `create-mvvm-project` 两模板 | 每个页面提供 EventIds 契约与 QML singleton 骨架。|
| Sinewave Demo | 作为 Widgets/QML 共用 EventIds 与虚分派验证样例。|

---

## 6. 验证标准

1. Widgets 与 QML 示例均不含事件 ID 裸字符串。
2. View 事件通过 `BaseViewModel*` 或 QML `BaseViewModel` 属性调用虚方法。
3. 单元测试验证：基类指针/元对象调用可虚分派到子类 override。
4. `design-mediator-message` 示例优先使用 Qt 基础类型、QVariantMap、QVariantList。
5. 新增自定义类型时，技能输出必须包含准入理由、声明、注册位置。
6. `verify_skill_templates.py` 与 `verify_template_sync.py` 通过。
