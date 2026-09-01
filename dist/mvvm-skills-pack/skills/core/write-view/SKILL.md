---
name: write-view
description: "Use when implementing a Qt QWidget/View layer that creates controls, layouts, nested child Views, its own ViewModel, Binding::BindProperty bindings, event forwarding via BaseViewModel virtual methods, and stylesheet extension points without business logic."
---

# Write View

## 职责

编写 QWidget/View 层，负责控件、布局、子 View、Binding、事件转发和样式表接口。View 只依赖 `BaseViewModel` 虚方法契约，不依赖具体 ViewModel 类型。

## View 类型

先判断 View 类型：
- 顶层 View：由 `main.cpp` 创建。
- 页面 View：由父 View 嵌套。
- 子组件 View：服务局部 UI。
- 图表 View：允许 UI-only 的绘图刷新。
- 表单 View：控件输入和校验提示展示。

## 输入契约

编写前应明确：
- View 名称。
- 对应 ViewModel 类型（及要使用的事件虚方法清单）。
- 控件清单。
- 布局结构。
- Binding 清单。
- 用户事件转发清单。
- 子 View 清单。
- 样式表配置需求。

## 规则

- View 在构造流程中创建自己的 ViewModel（可经具体类型 new，但成员持有 `BaseViewModel*`）。
- View 成员类型用 `BaseViewModel*` 保存 ViewModel，View 代码不依赖具体 ViewModel 类型。
- ViewModel 通过 `AppContext::instance().ConnectObserve(m_viewModel)` 注册。
- View 可创建和嵌套子 View。
- 使用 `Binding::BindProperty()` 做 ViewModel 属性到 View 控件属性的绑定（数据通道）。
- **控件事件调用 `BaseViewModel` 虚方法**（`onClicked(SineViewEventIds::StartButton)` / `onValueChangedDouble(value, SineViewEventIds::FrequencySlider)` 等），虚分派到具体 ViewModel 子类 override；不直接调用子类自定义方法。
- 预留 Qt 样式表接口，例如 `setStyleSheetPath()`、`setCustomStyleSheet()`。
- 不写业务逻辑。
- 不直接调用 Model。
- **不创建、不获取全局共享 Model**：全局 Model 由 `Bootstrap::InstallAll` 经 `AddComponent` 创建；View 不得调用 `Bootstrap` getter 获取 Model 并跨层直接调用。
- **只创建自己的 ViewModel**：View 在构造流程中创建自己的 ViewModel，不创建其他 View/ViewModel 的全局组件。
- 默认不直接 `Publish()`。
- 不让 Model/ViewModel 加载样式表或设置控件样式。

## 构造流程

推荐顺序：
1. 创建 ViewModel（`new MainViewModel(this)`，成员为 `BaseViewModel*`）。
2. `setupUI()`。
3. `setupDefaultStyle()`。
4. `setupBindings()`。
5. `setupConnections()`。
6. `AppContext::ConnectObserve(m_viewModel)`。

## Binding 规则

- 使用 `Binding::BindProperty()`。
- 绑定方向是 ViewModel 属性到 View 控件属性（数据通道，属性声明在具体子类，经元对象访问）。
- 不做 Model 到 View 绑定。
- 复杂 UI 更新可通过 ViewModel signal 连接到 View 的 UI-only 方法（信号为子类特有，需局部 `qobject_cast` 具体类型后连接——数据通道允许）。

## 事件转发规则（虚方法契约）

- View 控件事件**只调用 `BaseViewModel` 虚方法**，不调用子类自定义方法：

```cpp
// 按钮 → BaseViewModel::onClicked（虚分派到子类 override）
QObject::connect(m_startBtn, &QPushButton::clicked, this, [this]() {
    m_viewModel->onClicked(SineViewEventIds::StartButton);
});

// 滑块 → BaseViewModel::onValueChangedDouble（虚分派到子类 override）
QObject::connect(m_freqSlider, &QSlider::valueChanged, this, [this](int val) {
    m_viewModel->onValueChangedDouble(static_cast<double>(val), SineViewEventIds::FrequencySlider);
});
```

- 虚方法均为 `Q_INVOKABLE virtual`，经元对象或直接调用均虚分派到子类 override。
- **数据通道例外**：需要连接子类特有信号（如 `pointsChanged`）或访问子类属性时，用局部 `qobject_cast`：

```cpp
auto* vm = qobject_cast<MainViewModel*>(m_viewModel);
if (vm) {
    QObject::connect(vm, &MainViewModel::pointsChanged, this, &MainView::updateChart);
}
```

- 不新增 `start()`/`stop()` 等子类语义方法作为事件入口——事件一律走基类虚方法契约。
- **senderId 使用 EventIds 契约**：事件来源标识集中定义（如 `SineViewEventIds.h` 的 `inline const QString` 常量），禁止在 `.cpp` 散落裸字符串（如 `"startBtn"`）。

## 样式表接口规则

View 必须预留：
- `setStyleSheetPath(const QString& path)` 或等价接口。
- `setCustomStyleSheet(const QString& styleSheet)` 或等价接口。
- `setupDefaultStyle()`。

要求：
- 默认样式可作为 fallback。
- 外部或父 View 可覆盖样式。
- 空路径、读取失败、空样式字符串不崩溃。
- Model/ViewModel 不参与样式表加载。

## 推荐模式

```cpp
class MainView : public QWidget {
    Q_OBJECT
public:
    explicit MainView(QWidget* parent = nullptr);
    ~MainView() override;

    void setStyleSheetPath(const QString& path);
    void setCustomStyleSheet(const QString& styleSheet);

private:
    void setupUI();
    void setupDefaultStyle();
    void setupBindings();
    void setupConnections();

private:
    BaseViewModel* m_viewModel = nullptr;   // 只依赖基类契约
    QLabel* m_statusLabel = nullptr;
    QPushButton* m_startButton = nullptr;
};
```

```cpp
MainView::MainView(QWidget* parent)
    : QWidget(parent)
    , m_viewModel(new MainViewModel(this))
{
    setupUI();
    setupDefaultStyle();
    setupBindings();
    setupConnections();

    AppContext::instance().ConnectObserve(m_viewModel);
}

void MainView::setupConnections()
{
    // 事件通道：只调基类虚方法，虚分派到子类 override
    QObject::connect(m_startButton, &QPushButton::clicked, this, [this]() {
        m_viewModel->onClicked(SineViewEventIds::StartButton);
    });
}
```

## 不负责

- 不写业务逻辑。
- 不直接调用 Model。
- 不创建后台 Model。
- 不设计 Policy。

## 自查清单

- [ ] View 是否创建自己的 ViewModel。
- [ ] View 成员是否用 `BaseViewModel*` 持有（不依赖具体类型）。
- [ ] ViewModel 是否注册到 AppContext。
- [ ] 构造流程是否清晰。
- [ ] Binding 是否从 ViewModel 到 View（数据通道）。
- [ ] 控件事件是否只调用 `BaseViewModel` 虚方法（`onClicked(SineViewEventIds::StartButton)` 等），未调用子类自定义语义方法。
- [ ] 子类特有信号/属性访问是否用局部 `qobject_cast`（数据通道例外）。
- [ ] 是否预留样式表接口。
- [ ] UI-only 逻辑是否没有业务含义。
- [ ] 是否没有业务逻辑和 Model 调用。
- [ ] 是否未创建/获取全局共享 Model、未调用 `Bootstrap` getter（只创建自己的 ViewModel）。
