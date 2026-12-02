---
name: write-view
description: "Use when implementing a Qt QWidget/View layer that creates controls, layouts, nested child Views, its own ViewModel, Binding::BindProperty bindings, event forwarding via BaseViewModel virtual methods, and stylesheet extension points without business logic."
---

# Write View

示例使用生成工程 `demo/sinewave/` 中同名应用头文件。成员定义放入对应类的 .cpp；应用自己的 `app/Tags.h` 与事件 ID 头均在该示例目录内。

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
1. 默认创建 ViewModel（`new MainViewModel(this)`，成员为 `BaseViewModel*`）。
2. `setupUI()`。
3. `setupDefaultStyle()`。
4. `setupBindings()`。
5. `setupConnections()`。
6. 自建 VM 由 View 接入并在销毁前注销；借用外部 VM 时接入、初始化、注销和销毁由其所有者负责。生成的单窗口示例保存具体 VM 指针，通过基类接口转发事件。框架双视图示例保存 BaseViewModel 指针。

## Binding 规则

- 例如 `Binding::BindProperty(m_statusLabel, "text", m_viewModel, "status")`：先给出目标控件和属性，再给出源 VM 和属性。
- 绑定方向是 ViewModel 属性到 View 控件属性（数据通道，属性声明在具体子类，经元对象访问）。
- 不做 Model 到 View 绑定。
- 复杂 UI 更新可通过 ViewModel signal 连接到 View 的 UI-only 方法（信号为子类特有，需局部 `qobject_cast` 具体类型后连接——数据通道允许）。

## 事件转发规则（虚方法契约）

- View 控件事件**只调用 `BaseViewModel` 虚方法**，不调用子类自定义方法：

```cpp
#include "SineView.h"
#include "SineViewModel.h"
#include "SineViewEventIds.h"

/* 事件经基类接口分派，连接随接收者释放。 */
void SineView::setupControls()
{
    BaseViewModel* vm = m_viewModel;
    connect(m_startBtn, &QPushButton::clicked, vm, [vm] {
        vm->onClicked(SineViewEventIds::StartButton);
    });
    connect(m_freqSlider, &QSlider::valueChanged, vm, [vm](int value) {
        vm->onValueChangedDouble(value, SineViewEventIds::FrequencySlider);
    });
}
```

- 虚方法均为 `Q_INVOKABLE virtual`，经元对象或直接调用均虚分派到子类 override。
- **数据通道例外**：需要连接子类特有信号（如 `pointsChanged`）或访问子类属性时，用局部 `qobject_cast`：

```cpp
#include "SineView.h"
#include "SineViewModel.h"

/* 对基类指针局部转换后连接具体数据信号。 */
void SineView::setupConnections()
{
    BaseViewModel* base = m_viewModel;
    if (auto* vm = qobject_cast<SineViewModel*>(base)) {
        connect(vm, &SineViewModel::pointsChanged, this, &SineView::updateChartFromPoints);
    }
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
#pragma once

#include <QWidget>
#include <QSlider>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>

class SineViewModel;

namespace QtCharts {
class QChart;
class QChartView;
class QLineSeries;
class QValueAxis;
}

/*
 * SineView
 * ============================================================
 * 正弦波 Demo 主界面
 *
 * 布局：
 * - 顶部：启动/暂停/停止 + 状态指示灯
 * - 中间：QChartView（左）+ 控制面板（右）
 */
class SineView : public QWidget {
    Q_OBJECT
public:
    explicit SineView(QWidget* parent = nullptr);
    ~SineView() override;

    SineViewModel* viewModel() const { return m_viewModel; }

private:
    void setupUI();
    void setupChart();
    void setupControls();
    void setupBindings();
    void setupConnections();
    void updateChartFromPoints();

    // ViewModel
    SineViewModel* m_viewModel = nullptr;

    // Chart 组件
    QtCharts::QChart*      m_chart      = nullptr;
    QtCharts::QChartView*  m_chartView  = nullptr;
    QtCharts::QLineSeries* m_series     = nullptr;
    QtCharts::QValueAxis*  m_axisX      = nullptr;
    QtCharts::QValueAxis*  m_axisY      = nullptr;

    // 控制控件
    QPushButton* m_startBtn  = nullptr;
    QPushButton* m_pauseBtn  = nullptr;
    QPushButton* m_stopBtn   = nullptr;
    QLabel*      m_statusLabel = nullptr;

    QSlider* m_freqSlider   = nullptr;
    QLabel*  m_freqLabel    = nullptr;

    QSlider* m_ampSlider    = nullptr;
    QLabel*  m_ampLabel     = nullptr;

    QSlider* m_phaseSlider  = nullptr;
    QLabel*  m_phaseLabel   = nullptr;

    QSlider* m_sampleSlider = nullptr;
    QLabel*  m_sampleLabel  = nullptr;
};
```

```cpp
#include "SineView.h"
#include "SineViewModel.h"
#include "AppContext.h"

SineView::SineView(QWidget* parent)
    : QWidget(parent)
    , m_viewModel(new SineViewModel(this))
{
    setupUI();
    setupChart();
    setupControls();
    setupBindings();
    setupConnections();

    // 将 ViewModel 注册到 Mediator
    AppContext::instance().ConnectObserve(m_viewModel);
    /* 仅注销自建 VM。若 VM 先被释放，Qt 自动移除这个连接。 */
    connect(this, &QObject::destroyed, m_viewModel, [vm = m_viewModel]() {
        AppContext::instance().DisconnectObserve(vm);
    });

    // 推送默认参数
    m_viewModel->publishDefaults();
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
