---
name: write-viewmodel
description: "Use when implementing a MediatorCore BaseViewModel subclass for UI state, Q_PROPERTY, getters, changed signals, Model-state subscriptions, and converting user events into Publish command tags without calling Model or View."
---

# Write ViewModel

示例使用生成工程 `demo/sinewave/` 中同名应用头文件。成员定义放入对应类的 .cpp；应用自己的 `app/Tags.h` 与事件 ID 头均在该示例目录内。

## 职责

编写 `BaseViewModel` 子类，负责 UI 状态、`Q_PROPERTY`、通知信号，以及用户事件到命令 tag 的转换。

## ViewModel 类型

先判断 ViewModel 类型：
- 页面 ViewModel：服务顶层或页面级 View。
- 子组件 ViewModel：服务局部控件或子 View。
- 列表/表格 ViewModel：暴露 model 或列表数据。
- 图表 ViewModel：维护图表点、范围、颜色、显示状态。
- 表单 ViewModel：维护输入值、校验状态、提交命令。

## 输入契约

编写前应明确：
- ViewModel 名称和对应 View。
- UI 状态属性清单。
- 用户事件清单。
- 订阅 tag 清单。
- 发布命令 tag 清单。
- `$design-mediator-message` 输出的 tag/type 契约。
- `$design-mediator-policy` 输出的 Policy 决策。
- 初始值。

## 规则

- 继承 `BaseViewModel`。
- UI 状态使用 `Q_PROPERTY(... READ ... NOTIFY ...)`。
- 更新属性时避免重复 emit。
- `SetupSubscriptions()` 只做 `Subscribe(...)` 和 `RegisterHandler(s)`。
- 注册 lambda 只转发到私有 handler；不重写 `ObserveData()`，基类统一入队并按 tag 分发。
- 订阅 Model 状态，在 handler 中更新 ViewModel 状态。
- 用户事件入口只转换为 `Publish()` 命令 tag，通过重写 `BaseViewModel` 虚方法实现（`onClicked` / `onValueChangedDouble` 等），按 `senderId` 路由到不同命令。
- 不直接调用 Model。
- 不创建或操作 View 控件。
- 不执行设备、数据库或长耗时业务。
- 遵循 `$design-mediator-message` 输出的 tag/type 契约。
- 遵循 `$design-mediator-policy` 输出的 Policy 决策。

## Q_PROPERTY 规则

每个 UI 状态属性：
- 必须有 READ。
- 可变属性必须有 NOTIFY。
- getter 必须是 const。
- update/set 方法必须比较旧值，变化后才 emit。
- 属性类型应适合 UI 消费，例如 `QString`、`bool`、`QColor`、`QVariantList`。
- 不把复杂业务对象直接暴露给 View。

示例：

```cpp
#include "BaseViewModel.h"

/* 将状态暴露给元对象系统，相同值不会触发通知。 */
class StatusViewModel : public BaseViewModel {
    Q_OBJECT
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
public:
    QString status() const { return m_status; }
    void updateStatus(const QString& value) {
        if (m_status == value) return;
        m_status = value;
        emit statusChanged();
    }
signals:
    void statusChanged();
private:
    QString m_status = QStringLiteral("stopped");
};
```

## 状态更新规则

允许：
- 将 Model 状态转为 UI 可显示状态。
- 保存颜色、文本、启用状态、列表数据等 UI 状态。
- 做轻量格式转换。

禁止：
- 设备操作。
- 数据库操作。
- 长耗时计算。
- 直接调用 Model。
- 直接操作 View 控件。

## 用户事件规则

用户事件入口通过重写 `BaseViewModel` 基类虚方法实现（`onClicked` / `onValueChangedDouble` / `onTextChanged` 等），View 只依赖基类虚方法契约，不依赖具体 ViewModel 类型：

- 重写对应虚方法，按 `senderId` 参数路由到不同命令。
- 将按钮、滑块、输入事件转换为命令 tag。
- 可更新必要的本地 UI 状态。
- 使用 `Publish()` 发命令。
- 不直接调用 Model。
- 不新增 `start()` / `stop()` 等子类语义方法——View 依赖基类契约，新增语义方法会破坏 View 与具体 VM 的解耦。

## 订阅 handler 规则

订阅 handler：
- 必须实现为语义清晰的私有成员函数，例如 `handleBusinessStatus(const QVariant& value)`。
- 具体业务、状态转换和属性更新都放在私有 handler 函数内。
- 读取 QVariant 并转换为 UI 状态。
- 调用私有 update/set 方法。
- 不直接操作控件。
- 不把业务逻辑写进 `RegisterHandler(s)` 的 lambda。

## 推荐输出

- ViewModel 头文件和实现文件。
- `Q_PROPERTY`、getter、signal。
- `SetupSubscriptions()`。
- `RegisterHandler(s)` 的 tag 映射。
- 每个订阅 tag 对应的私有 handler 函数。
- 状态更新方法。
- 用户事件入口实现。

## 推荐模式

```cpp
#pragma once

#include "BaseViewModel.h"

#include <QColor>
#include <QVariantList>
#include <QList>
#include <QPair>

/*
 * SineViewModel
 * ============================================================
 * 正弦波 Demo 的 ViewModel
 *
 * 订阅 sine/point、sine/status
 * 暴露 Qt Property 给 View Binding
 * 接收 View 控件事件，Publish sine/cmd/* 指令
 *
 * 分层（write-viewmodel）：
 *   - SetupSubscriptions() 声明订阅并注册 tag 到私有 handler 的映射；
 *   - BaseViewModel 负责队列化和按 tag 分发；
 *   - 业务逻辑（缓冲更新、状态转换）放在私有 handler；
 *   - 事件通道重写 BaseViewModel 虚方法（onClicked 等），senderId 走 EventIds 单源。
 */
class SineViewModel : public BaseViewModel {
    Q_OBJECT

    Q_PROPERTY(QVariantList points READ points NOTIFY pointsChanged)
    Q_PROPERTY(double amplitude READ amplitude WRITE setAmplitude NOTIFY amplitudeChanged)
    Q_PROPERTY(double frequency READ frequency WRITE setFrequency NOTIFY frequencyChanged)
    Q_PROPERTY(double phase READ phase WRITE setPhase NOTIFY phaseChanged)
    Q_PROPERTY(int sampleCount READ sampleCount WRITE setSampleCount NOTIFY sampleCountChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QColor statusColor READ statusColor NOTIFY statusColorChanged)

public:
    explicit SineViewModel(QObject* parent = nullptr);

    QVariantList points() const;
    double amplitude() const { return m_amplitude; }
    void setAmplitude(double val);
    double frequency() const { return m_frequency; }
    void setFrequency(double val);
    double phase() const { return m_phase; }
    void setPhase(double val);
    int sampleCount() const { return m_sampleCount; }
    void setSampleCount(int val);
    QString status() const { return m_status; }
    QColor statusColor() const { return m_statusColor; }

    // 初始化时推送默认参数到 Model
    Q_INVOKABLE void publishDefaults();

signals:
    void pointsChanged();
    void amplitudeChanged();
    void frequencyChanged();
    void phaseChanged();
    void sampleCountChanged();
    void statusChanged();
    void statusColorChanged();

protected:
    void SetupSubscriptions() override;

    // ===== View 输入事件（重写 BaseViewModel 虚方法契约） =====
    void onClicked(const QString& senderId) override;
    void onValueChangedDouble(double value, const QString& senderId) override;
    void onValueChanged(int value, const QString& senderId) override;

private:
    // ===== 订阅 handler =====
    void handlePoint(const QVariant& value);
    void handleStatus(const QVariant& value);

    void updateStatus(const QString& newStatus);
    QVariantList bufferToVariantList() const;

    // 滑动窗口缓冲区
    QList<QPair<double, double>> m_buffer;

    // 参数镜像
    double m_amplitude = 1.0;
    double m_frequency = 1.0;
    double m_phase     = 0.0;
    int    m_sampleCount = 100;

    QString m_status      = "stopped";
    QColor  m_statusColor = Qt::gray;
};
```

`SetupSubscriptions()` 表达订阅与 handler 映射：

```cpp
#include "SineViewModel.h"
#include "AlwaysPolicy.h"
#include "app/Tags.h"

void SineViewModel::SetupSubscriptions()
{
    // 兼容直接发布旧点数命令的调用方。显示容量仅由 VM 持有。
    Subscribe(SineTags::SampleCount, QVariant(100), std::make_shared<AlwaysPolicy>());
    Subscribe(SineTags::Point, QVariant::fromValue(QVariantMap()),
              std::make_shared<AlwaysPolicy>());
    Subscribe(SineTags::Status, QVariant("stopped"),
              std::make_shared<AlwaysPolicy>(true)); // sticky：晚订阅立即得到当前状态

    RegisterHandlers({
        {SineTags::SampleCount, [this](const QVariant& v) { setSampleCount(v.toInt()); }},
        {SineTags::Point,
         [this](const QVariant& value) { handlePoint(value); }},
        {SineTags::Status,
         [this](const QVariant& value) { handleStatus(value); }},
    });
}
```

业务逻辑放到私有 handler：

```cpp
#include "SineViewModel.h"

void SineViewModel::handleStatus(const QVariant& value)
{
    updateStatus(value.toString());
}

void SineViewModel::updateStatus(const QString& newStatus)
{
    if (m_status == newStatus) {
        return;
    }
    m_status = newStatus;

    if (m_status == "running") {
        m_statusColor = QColor("#2E7D32");  // green
    } else if (m_status == "paused") {
        m_statusColor = QColor("#F57C00");  // orange
    } else {
        m_statusColor = QColor("#9E9E9E");  // gray
    }

    emit statusChanged();
    emit statusColorChanged();
}
```

## QML 注册与调用（可选）

若项目使用 Qt Quick/QML View 而非 Qt Widgets View，ViewModel 必须暴露给 QML 引擎才能被 QML 文件实例化和绑定。

### 在引擎加载前注册类型

本模板在 Qt 5.15 下使用运行时显式 `qmlRegisterType<T>()`。框架在 `core/qml/QmlViewModelRegistration.h` 提供了薄封装宏 `MEDIATOR_REGISTER_QML_VIEWMODEL(ClassName, Uri, Major, Minor, QmlName)`。示例在 SineQmlRegistration.cpp 中集中注册，由 main.cpp 在 QQmlApplicationEngine::load() 前调用 registerSineQmlTypes()：

```cpp
#include "SineQmlRegistration.h"

#include "BaseViewModel.h"
#include "QmlViewModelRegistration.h"
#include "SineViewEventIdsQml.h"
#include "SineViewModel.h"

void registerSineQmlTypes()
{
    MEDIATOR_REGISTER_QML_VIEWMODEL(BaseViewModel,
                                    "MyFramework.Qml", 1, 0,
                                    "BaseViewModel");
    MEDIATOR_REGISTER_QML_VIEWMODEL(SineViewModel,
                                    "MyFramework.Qml", 1, 0,
                                    "SineViewModel");
    SineViewEventIdsQml::registerSingleton();
}
```

注册后，QML 侧 `import MyFramework.Qml 1.0` 即可实例化 `SineViewModel`。

本包的 Qt 5.15 CMake 工程使用上述运行时注册。qmlRegisterType 会生成派生包装类型，因此可实例化的 VM 类须能派生。

### QML 侧消费

QML View 中声明 ViewModel 属性并做声明式绑定（QML 侧完整写法见 `write-qml-view`）：

- 声明：`property BaseViewModel vm: SineViewModel {}`（基类类型声明 + 子类实例化，View 不依赖具体类型）
- 绑定：`text: vm.status`（声明式绑定，无需 `Binding::BindProperty`——那是 Widgets 机制）
- 事件：`onClicked: vm.onClicked(SineViewEventIds.startButton)`（基类虚方法契约）

### 事件虚方法契约

QML 路径的事件入口用基类虚方法契约，而非子类自定义语义方法：

- View 的控件操作调用 `BaseViewModel` 基类虚方法（`vm.onClicked(SineViewEventIds.startButton)` 等），虚分派到子类 override；
- ViewModel 重写对应虚方法，按 `senderId` 路由到不同命令：

```cpp
#include "SineViewModel.h"
#include "SineViewEventIds.h"
#include "app/Tags.h"

void SineViewModel::onClicked(const QString& senderId)
{
    if (senderId == SineViewEventIds::StartButton) {
        Publish(SineTags::Start, QVariant(true));
    } else if (senderId == SineViewEventIds::PauseButton) {
        Publish(SineTags::Pause, QVariant(true));
    } else if (senderId == SineViewEventIds::StopButton) {
        Publish(SineTags::Stop, QVariant(true));
    }
}
```

- `BaseViewModel` 内置 `Q_INVOKABLE virtual` 事件虚方法：`onClicked` / `onPressed` / `onReleased` / `onToggled` / `onStateChanged` / `onCurrentIndexChanged` / `onCurrentTextChanged` / `onValueChanged` / `onValueChangedDouble` / `onTextChanged` / `onTextEdited` / `onReturnPressed`。子类按需 override，不新增 `start()` / `stop()` 等语义方法——View 只依赖基类契约，新增语义方法会破坏 View 与具体 VM 的解耦。
- override 内按 **EventIds 契约常量**比较 senderId（`SineViewEventIds::StartButton` 等），不比较裸字符串；senderId 不是 Mediator tag，业务命令按比较结果另行 `Publish`。

**注意**：虚方法均无默认参数依赖——QML 通过 `invokeMethod` 调用时会忽略 C++ 默认参数，调用方必须显式传全部参数（senderId 等）。

## 不负责

- 不创建控件。
- 不直接操作 View。
- 不调用 Model。
- 不执行业务或设备操作。

## 自查清单

- [ ] 是否继承 `BaseViewModel`。
- [ ] 属性是否有 READ 和 NOTIFY。
- [ ] setter/update 方法是否避免重复 emit。
- [ ] `SetupSubscriptions()` 是否只包含 `Subscribe(...)` 和 `RegisterHandler(s)`。
- [ ] 是否未重写 `ObserveData()`，且注册 lambda 只转发到私有 handler。
- [ ] 用户事件是否通过重写基类虚方法（`onClicked` 等）实现，按 `senderId` 路由，只 Publish 命令 tag。
- [ ] 订阅 handler 是否更新 ViewModel 状态而非 View。
- [ ] 是否没有直接调用 Model/View。
- [ ] 是否遵循 tag/type/Policy 契约。
- [ ] QML 路径是否用 `qmlRegisterType`/`MEDIATOR_REGISTER_QML_VIEWMODEL` 注册（而非 `QML_ELEMENT`），且基类 `BaseViewModel` 与子类都注册。
- [ ] 重写的虚方法是否无默认参数依赖（QML 调用需显式传全参数）。

