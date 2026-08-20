# Sinewave Demo 覆盖式重写 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 按当前 MVVM Skills 精确模式覆盖式重写 `demo/sinewave/`，使 Model/ViewModel/View/Bootstrapper 全部满足 write-model / write-viewmodel / write-view / write-qml-view 的规则（handler 纯转发、ObserveData 只分派、BaseViewModel 虚方法契约、EventIds 单源、Qt 通用消息类型），并同步两套模板。

**Architecture:** 覆盖式重写 `demo/sinewave` 目录；核心差距是 handler 结构：SineModel 的 `RegisterHandlers` lambda 直接写业务（须改为纯转发到私有 handler，handler 首行 LOG_DEBUG）；SineViewModel 的 `ObserveData` 直接写 if/else（须改为只分派到私有 handler）。EventIds / QML singleton / SineQmlRegistration / View 虚方法契约已符合，保留并微调。

**Tech Stack:** Qt 5.15.2 / C++17 / CMake / Qt Charts / Qt Quick

**Spec:** `docs/superpowers/specs/2026-08-18-sinewave-demo-rewrite-design.md`

---

## 文件结构

```
demo/sinewave/
  CMakeLists.txt              修改：源列表微调（无新文件）
  main.cpp                    修改：注释与启动顺序对齐规格
  main_dual.cpp               保留（已符合规格）
  qml/main_qml.cpp            保留（已符合规格）
  qml/qml.qrc                 保留
  qml/SineView.qml            保留（已符合规格）
  SineModel.h/.cpp            重写：handler 纯转发 + 私有 handler
  SineViewModel.h/.cpp        重写：ObserveData 只分派 + 私有 handler
  SineView.h/.cpp             保留（已符合规格）
  SineViewEventIds.h          保留（EventIds 单源）
  SineViewEventIdsQml.h/.cpp  保留（QML singleton）
  SineQmlRegistration.h/.cpp  保留（统一注册）

dist/mvvm-skills-pack/skills/core/create-mvvm-project/assets/
  framework-template/demo/sinewave/      同步 SineModel/SineViewModel
  framework-template-qml/demo/sinewave/  同步 SineModel/SineViewModel
```

---

### Task 1: 重写 SineModel（handler 纯转发）

**Files:**
- Modify: `demo/sinewave/SineModel.h`
- Modify: `demo/sinewave/SineModel.cpp`
- Test: `tests/SinewaveDemoTests.cpp`

- [ ] **Step 1: 写失败测试（验证 handler 转发到私有方法）**

在 `tests/SinewaveDemoTests.cpp` 中新增私有 handler 可测性：由于 handler 是私有方法，测试通过公开 `deliverCommand` 触发 `ObserveData` → `Enqueue` → `Drain` → 调用私有 handler。断言 start 命令后发布 `sine/point` 且 `sine/status=running`。

```cpp
void sineModelHandlerPublishesStatusOnStart()
{
    TestableSineModel model(nullptr, true);
    QSignalSpy publishSpy(&model, SIGNAL(RequestPublish(QString,QVariant)));
    QVERIFY(publishSpy.isValid());
    QVERIFY(QMetaObject::invokeMethod(&model, [&model]() { model.setupForTest(); },
                                      Qt::BlockingQueuedConnection));
    model.deliverCommand(QStringLiteral("sine/cmd/start"), QVariant(true));
    QTRY_VERIFY_WITH_TIMEOUT(std::any_of(
        publishSpy.cbegin(), publishSpy.cend(),
        [](const QList<QVariant>& a) {
            return a.at(0).toString() == QStringLiteral("sine/status")
                && a.at(1).toString() == QStringLiteral("running");
        }), 250);
}
```

- [ ] **Step 2: 运行测试确认失败**

Run: `cmake --build --preset vs2019-x86-debug --target SinewaveDemoTests && ctest --test-dir build/vs2019-x86 -C Debug -R SinewaveDemoTests --output-on-failure`

Expected: 现状可能通过（旧 handler 内联逻辑也发布 status）；此测试用于锁定重构后行为不回归。

- [ ] **Step 3: 重写 SineModel.h — 声明私有 handler**

将 handler 从 lambda 内联业务改为私有成员函数：

```cpp
#pragma once
#include "BaseModel.h"
#include <QTimer>
#include <QVariantMap>

class SineModel : public BaseModel {
    Q_OBJECT
public:
    explicit SineModel(QObject* parent = nullptr, bool useSeparateThread = false);
    QString modelName() const override { return "SineModel"; }
    void initialize() override;
    void shutdown() override;

protected:
    void SetupSubscriptions() override;

private:
    void setupTimer();
    void startTimer();
    void stopTimer();
    void onTimerTick();

    // ===== 命令 handler（write-model：tag -> 私有成员函数）=====
    void handleStartCommand(const QVariant& value);
    void handleStopCommand(const QVariant& value);
    void handlePauseCommand(const QVariant& value);
    void handleFrequencyCommand(const QVariant& value);
    void handleAmplitudeCommand(const QVariant& value);
    void handlePhaseCommand(const QVariant& value);
    void handleSampleCountCommand(const QVariant& value);

    double m_frequency   = 100.0;
    double m_amplitude   = 1.0;
    double m_phase       = 0.0;
    int    m_sampleCount = 100;
    int    m_intervalMs  = 200;
    bool   m_running     = false;
    bool   m_paused      = false;
    double m_currentT    = 0.0;
    QTimer* m_timer = nullptr;
    bool m_timerConfigured = false;
    bool m_subscriptionsConfigured = false;
};
```

- [ ] **Step 4: 重写 SineModel.cpp — 纯转发 + 私有 handler**

`SetupSubscriptions()` 的 `RegisterHandlers` 中 lambda 只转发：

```cpp
void SineModel::SetupSubscriptions()
{
    setupTimer();
    if (m_subscriptionsConfigured) return;
    m_subscriptionsConfigured = true;

    Subscribe("sine/cmd/start", QVariant(false), std::make_shared<AlwaysPolicy>());
    Subscribe("sine/cmd/stop", QVariant(false), std::make_shared<AlwaysPolicy>());
    Subscribe("sine/cmd/pause", QVariant(false), std::make_shared<AlwaysPolicy>());
    Subscribe("sine/cmd/frequency", QVariant(100.0), std::make_shared<AlwaysPolicy>());
    Subscribe("sine/cmd/amplitude", QVariant(1.0), std::make_shared<AlwaysPolicy>());
    Subscribe("sine/cmd/phase", QVariant(0.0), std::make_shared<AlwaysPolicy>());
    Subscribe("sine/cmd/sampleCount", QVariant(100), std::make_shared<AlwaysPolicy>());

    RegisterHandlers({
        {"sine/cmd/start",      [this](const QVariant& v) { handleStartCommand(v); }},
        {"sine/cmd/stop",       [this](const QVariant& v) { handleStopCommand(v); }},
        {"sine/cmd/pause",      [this](const QVariant& v) { handlePauseCommand(v); }},
        {"sine/cmd/frequency",  [this](const QVariant& v) { handleFrequencyCommand(v); }},
        {"sine/cmd/amplitude",  [this](const QVariant& v) { handleAmplitudeCommand(v); }},
        {"sine/cmd/phase",      [this](const QVariant& v) { handlePhaseCommand(v); }},
        {"sine/cmd/sampleCount",[this](const QVariant& v) { handleSampleCountCommand(v); }},
    });
}
```

私有 handler 首行 LOG_DEBUG，业务逻辑放入方法体：

```cpp
void SineModel::handleStartCommand(const QVariant& value)
{
    LOG_DEBUG("SineModel", QString("sine/cmd/start = %1").arg(value.toBool() ? "true" : "false"));
    if (!value.toBool()) return;
    m_running = true;
    m_paused = false;
    startTimer();
    Publish("sine/status", QVariant("running"));
    LOG_INFO("SineModel", "Signal generation started");
}

void SineModel::handleStopCommand(const QVariant& value)
{
    LOG_DEBUG("SineModel", QString("sine/cmd/stop = %1").arg(value.toBool() ? "true" : "false"));
    if (!value.toBool()) return;
    m_running = false;
    m_paused = false;
    m_currentT = 0.0;
    stopTimer();
    Publish("sine/status", QVariant("stopped"));
    LOG_INFO("SineModel", "Signal generation stopped");
}

void SineModel::handlePauseCommand(const QVariant& value)
{
    LOG_DEBUG("SineModel", QString("sine/cmd/pause = %1").arg(value.toBool() ? "true" : "false"));
    if (!value.toBool()) return;
    m_paused = !m_paused;
    if (m_paused) {
        stopTimer();
        Publish("sine/status", QVariant("paused"));
        LOG_INFO("SineModel", "Signal generation paused");
    } else if (m_running) {
        startTimer();
        Publish("sine/status", QVariant("running"));
        LOG_INFO("SineModel", "Signal generation resumed");
    }
}

void SineModel::handleFrequencyCommand(const QVariant& value)
{
    LOG_DEBUG("SineModel", QString("sine/cmd/frequency = %1").arg(value.toDouble()));
    m_frequency = qMax(1.0, qMin(1000.0, value.toDouble()));
}

void SineModel::handleAmplitudeCommand(const QVariant& value)
{
    LOG_DEBUG("SineModel", QString("sine/cmd/amplitude = %1").arg(value.toDouble()));
    m_amplitude = qMax(0.0, qMin(10.0, value.toDouble()));
}

void SineModel::handlePhaseCommand(const QVariant& value)
{
    LOG_DEBUG("SineModel", QString("sine/cmd/phase = %1").arg(value.toDouble()));
    m_phase = qMax(0.0, qMin(360.0, value.toDouble()));
}

void SineModel::handleSampleCountCommand(const QVariant& value)
{
    LOG_DEBUG("SineModel", QString("sine/cmd/sampleCount = %1").arg(value.toInt()));
    m_sampleCount = qMax(10, qMin(500, value.toInt()));
}
```

`initialize()` / `shutdown()` / `setupTimer` / `startTimer` / `stopTimer` / `onTimerTick` 保持不变（onTimerTick 发布 `QVariantMap point{t,y}`，符合 Qt 通用类型规则）。

- [ ] **Step 5: 运行测试确认通过**

Run: `cmake --build --preset vs2019-x86-debug --target SinewaveDemoTests && ctest --test-dir build/vs2019-x86 -C Debug -R SinewaveDemoTests --output-on-failure`

Expected: PASS

- [ ] **Step 6: 提交**

```bash
git add demo/sinewave/SineModel.h demo/sinewave/SineModel.cpp tests/SinewaveDemoTests.cpp
git commit -m "refactor(demo): route SineModel handlers through private methods"
```

---

### Task 2: 重写 SineViewModel（ObserveData 只分派）

**Files:**
- Modify: `demo/sinewave/SineViewModel.h`
- Modify: `demo/sinewave/SineViewModel.cpp`
- Test: `tests/SineViewEventIdsQmlTests.cpp`（复用现有虚分派测试）

- [ ] **Step 1: 写失败测试（ObserveData 分派到私有 handler）**

新增测试验证 `ObserveData` 收到 `sine/point` 后更新 `points`：

在 `tests/BaseViewModelTests.cpp` 或新建 `tests/SineViewModelTests.cpp` 中：

```cpp
void observeDataDispatchesPointToHandler()
{
    SineViewModel vm;
    QSignalSpy spy(&vm, SIGNAL(pointsChanged()));
    QVERIFY(spy.isValid());
    QVariantMap p;
    p.insert(QStringLiteral("t"), 1.0);
    p.insert(QStringLiteral("y"), 0.5);
    vm.ObserveData(QStringLiteral("sine/point"), p);
    QCOMPARE(spy.count(), 1);
    QVERIFY(vm.points().size() == 1);
}
```

- [ ] **Step 2: 运行测试确认失败**

Run: `cmake --build --preset vs2019-x86-debug --target BaseViewModelTests && ctest --test-dir build/vs2019-x86 -C Debug -R BaseViewModelTests --output-on-failure`

Expected: 当前 `ObserveData` 内联处理也通过；此测试锁定重构后行为。

- [ ] **Step 3: 重写 SineViewModel.h — 声明私有 handler**

```cpp
#pragma once
#include "BaseViewModel.h"
#include <QColor>
#include <QVariantList>
#include <QList>
#include <QPair>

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
    void ObserveData(const QString& tag, const QVariant& value) override;

    // ===== View 输入事件（BaseViewModel 虚方法契约 override）=====
    void onClicked(const QString& senderId) override;
    void onValueChangedDouble(double value, const QString& senderId) override;
    void onValueChanged(int value, const QString& senderId) override;

private:
    // ===== 订阅 handler（write-viewmodel：ObserveData 只分派到私有函数）=====
    void handlePoint(const QVariant& value);
    void handleStatus(const QVariant& value);

    void updateStatus(const QString& newStatus);
    QVariantList bufferToVariantList() const;

    QList<QPair<double, double>> m_buffer;
    static const int MAX_BUFFER_SIZE = 500;

    double m_amplitude = 1.0;
    double m_frequency = 100.0;
    double m_phase     = 0.0;
    int    m_sampleCount = 100;

    QString m_status      = "stopped";
    QColor  m_statusColor = Qt::gray;
};
```

- [ ] **Step 4: 重写 SineViewModel.cpp — ObserveData 只分派**

```cpp
void SineViewModel::SetupSubscriptions()
{
    Subscribe("sine/point", QVariant::fromValue(QVariantMap()), std::make_shared<AlwaysPolicy>());
    Subscribe("sine/status", QVariant("stopped"), std::make_shared<AlwaysPolicy>(true));
}

void SineViewModel::ObserveData(const QString& tag, const QVariant& value)
{
    if (tag == "sine/point") {
        handlePoint(value);
    } else if (tag == "sine/status") {
        handleStatus(value);
    }
}

void SineViewModel::handlePoint(const QVariant& value)
{
    LOG_DEBUG("SineViewModel", QString("sine/point received"));
    QVariantMap point = value.toMap();
    double t = point["t"].toDouble();
    double y = point["y"].toDouble();
    m_buffer.append({t, y});
    while (m_buffer.size() > MAX_BUFFER_SIZE) m_buffer.removeFirst();
    emit pointsChanged();
}

void SineViewModel::handleStatus(const QVariant& value)
{
    LOG_DEBUG("SineViewModel", QString("sine/status = %1").arg(value.toString()));
    updateStatus(value.toString());
}
```

`onClicked` / `onValueChangedDouble` / `onValueChanged` / `publishDefaults` / `updateStatus` / `bufferToVariantList` 保持不变（已符合虚方法契约与 EventIds 单源）。

- [ ] **Step 5: 运行测试确认通过**

Run: `cmake --build --preset vs2019-x86-debug --target BaseViewModelTests SineViewEventIdsQmlTests && ctest --test-dir build/vs2019-x86 -C Debug -R "BaseViewModelTests|SineViewEventIdsQmlTests" --output-on-failure`

Expected: PASS

- [ ] **Step 6: 提交**

```bash
git add demo/sinewave/SineViewModel.h demo/sinewave/SineViewModel.cpp tests/BaseViewModelTests.cpp
git commit -m "refactor(demo): dispatch SineViewModel ObserveData to private handlers"
```

---

### Task 3: 同步两套模板

**Files:**
- Modify: `dist/mvvm-skills-pack/skills/core/create-mvvm-project/assets/framework-template/demo/sinewave/SineModel.h/.cpp`
- Modify: `dist/mvvm-skills-pack/skills/core/create-mvvm-project/assets/framework-template/demo/sinewave/SineViewModel.h/.cpp`
- Modify: `dist/mvvm-skills-pack/skills/core/create-mvvm-project/assets/framework-template-qml/demo/sinewave/SineModel.h/.cpp`
- Modify: `dist/mvvm-skills-pack/skills/core/create-mvvm-project/assets/framework-template-qml/demo/sinewave/SineViewModel.h/.cpp`

- [ ] **Step 1: 同步 Widgets 模板**

将工作区 `SineModel.h/.cpp`、`SineViewModel.h/.cpp` 复制到 `framework-template/demo/sinewave/`，保持与主 Demo 一致。

```bash
cp demo/sinewave/SineModel.h demo/sinewave/SineModel.cpp demo/sinewave/SineViewModel.h demo/sinewave/SineViewModel.cpp \
   dist/mvvm-skills-pack/skills/core/create-mvvm-project/assets/framework-template/demo/sinewave/
```

- [ ] **Step 2: 同步 QML 模板**

```bash
cp demo/sinewave/SineModel.h demo/sinewave/SineModel.cpp demo/sinewave/SineViewModel.h demo/sinewave/SineViewModel.cpp \
   dist/mvvm-skills-pack/skills/core/create-mvvm-project/assets/framework-template-qml/demo/sinewave/
```

- [ ] **Step 3: 校验模板同步**

Run: `py -3 scripts/verify_template_sync.py`

Expected: content differences = 0, exit 0

- [ ] **Step 4: 提交**

```bash
git add dist/mvvm-skills-pack/skills/core/create-mvvm-project/assets/
git commit -m "chore(template): sync rewritten demo Model/ViewModel"
```

---

### Task 4: 全量验证与发布包

**Files:**
- Modify: `docs/CHANGELOG.md`
- Modify: `docs/qml-extension-verification.md`（如测试数变化）
- Modify: `dist/mvvm-skills-pack.zip`（重新生成）

- [ ] **Step 1: 全量构建与测试**

Run: `cmake --preset vs2019-x86 -DMEDIATOR_BUILD_TESTS=ON -DMEDIATOR_ENABLE_QML=ON && cmake --build --preset vs2019-x86-debug && ctest --test-dir build/vs2019-x86 -C Debug --output-on-failure`

Expected: 10/10 passed

- [ ] **Step 2: 双视图冒烟**

Run: `QT_QPA_PLATFORM=offscreen` + Qt bin PATH 下运行 SinewaveDualDemo，验证 8 秒时间线完整（running points=14 → stopped points=29），无提前退出。

- [ ] **Step 3: Skills/模板校验**

Run: `py -3 scripts/verify_skill_templates.py --skip-cpp` 与 `py -3 scripts/verify_template_sync.py`

Expected: exit 0

- [ ] **Step 4: 更新 CHANGELOG**

在 `docs/CHANGELOG.md` 追加“Demo 重写实施”条目：Model/ViewModel handler 重构、模板同步、验证结果。

- [ ] **Step 5: 重新生成发布 zip 并提交**

```bash
Compress-Archive dist/mvvm-skills-pack -> dist/mvvm-skills-pack.zip
git add docs/CHANGELOG.md docs/qml-extension-verification.md dist/mvvm-skills-pack.zip
git commit -m "docs: record demo rewrite and republish package"
```

---

## 自审

**1. Spec coverage：**
- §4.1 SineModel：Task 1（handler 纯转发 + 私有方法）✓
- §4.2 SineViewModel：Task 2（ObserveData 只分派）✓
- §4.3-4.4 View/QML：已符合规格，保留 ✓
- §4.5 EventIds：保留 ✓
- §4.6 Bootstrapper：保留 ✓
- §7 测试：Task 1/2 测试 + Task 4 全量 ✓
- 模板同步：Task 3 ✓

**2. Placeholder scan：** 无 TBD/TODO；每步含具体代码与命令。

**3. Type consistency：** handler 签名均为 `void handleXxx(const QVariant&)`；`QVariantMap point{t,y}` 与 `bufferToVariantList` 一致；信号/属性名未改动。

**Gaps：** 规格 §4.4 QML 日志经 QmlMediatorBridge 展示已在现有 SineView.qml 实现，保留即可；无需新增任务。