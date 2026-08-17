#pragma once

// ==========================================================
// MediatorMVAQt QML 性能基准工具
// ==========================================================
//
// 对比三条"消息 → UI"通道的吞吐与延迟：
//
//   1. Widgets Binding 通道
//      Mediator 发布 → BenchVM(valueChanged) → Binding::BindProperty
//      → BenchView::setText（QWidget 属性更新）
//   2. QML 声明式绑定通道
//      Mediator 发布 → BenchVM(valueChanged) → QML `property: vm.value`
//      声明式绑定 → onDummyChanged → rec.record()（JS → C++ 计数）
//   3. QmlMediatorBridge 通道
//      Mediator 发布 → Bridge（ActorObserve 跨线程迁移）→ QJSValue
//      callback（QVariant→JS 转换 + JS 函数调用）
//
// 三条通道共用相同的线程模型：Mediator 独立线程 + UI 主线程，
// 全部消息经 Qt::QueuedConnection 跨线程投递。因此测得差异
// 只来自"UI 侧更新机制"本身，对比是公平的。
//
// 测量项：
//   - 吞吐：N 条 QVariant 发布，UI 侧全部收到所需时间 → 条/s
//   - 延迟：单条消息从发布到 UI 侧回调执行的耗时（QElapsedTimer，
//     跨线程 QueuedConnection，200 个样本取 avg/p50/p95/max）
//
// 负载档位：1000 / 10000 / 100000 条。若 100000 档超时（默认 180s），
// 如实记录实际完成量并降档（结果中标注），不编造数字。
//
// 输出：控制台表格 + qml_perf_YYYYMMDD_HHMMSS.txt
//
// 构建与运行（需 MEDIATOR_ENABLE_QML=ON）：
//   cmake --preset vs2019-x64 -DMEDIATOR_ENABLE_QML=ON -DMEDIATOR_BUILD_TESTS=ON
//   cmake --build --preset vs2019-x64-release --target QmlPerfBenchmark
//   build\vs2019-x64\tests\Release\QmlPerfBenchmark.exe

#include <QApplication>
#include <QElapsedTimer>
#include <QAtomicInt>
#include <QThread>
#include <QWidget>
#include <QString>
#include <QStringList>
#include <QDebug>
#include <QMetaObject>
#include <QMessageLogContext>
#include <QQmlEngine>
#include <QQmlContext>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlError>
#include <QJSValue>

#include "Mediator.h"
#include "Observe.h"
#include "AlwaysPolicy.h"
#include "BaseViewModel.h"
#include "Binding.h"
#include "QmlMediatorBridge.h"
#include "QmlViewModelRegistration.h"

#include <iostream>
#include <iomanip>
#include <string>
#include <sstream>
#include <fstream>
#include <ctime>
#include <chrono>
#include <vector>
#include <functional>
#include <atomic>
#include <algorithm>

// ==========================================================
// 全局输出 — 同时写控制台和文件（范式同 MediatorBenchmark）
// ==========================================================

static std::ofstream g_logFile;

static void initOutput()
{
    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    struct tm local;
#ifdef _WIN32
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    char buf[64];
    strftime(buf, sizeof(buf), "qml_perf_%Y%m%d_%H%M%S.txt", &local);

    g_logFile.open(buf, std::ios::out);
    g_logFile << "MediatorMVAQt QML Performance Benchmark Results" << std::endl;
    g_logFile << "Started: " << buf << std::endl;
    g_logFile << std::endl;
}

static void out(const std::string& s)
{
    std::cout << s;
    if (g_logFile.is_open())
        g_logFile << s;
}

static void flush()
{
    std::cout << std::flush;
    if (g_logFile.is_open())
        g_logFile << std::flush;
}

// 千分位格式化（范式同 MediatorBenchmark）
static std::string fmtNum64(int64_t n)
{
    std::string s = std::to_string(n);
    std::string r;
    int cnt = 0;
    for (int i = (int)s.size() - 1; i >= 0; i--) {
        if (cnt > 0 && cnt % 3 == 0) r = ',' + r;
        r = s[i] + r;
        cnt++;
    }
    return r;
}

/*
 * 压测消息处理器：屏蔽 Mediator/Observe 连接日志（qDebug），
 * 保持控制台表格可读；qWarning 及以上仍输出，避免吞掉真实问题。
 */
static void benchMessageHandler(QtMsgType type,
                                const QMessageLogContext&,
                                const QString& msg)
{
    if (type == QtDebugMsg) return;
    fprintf(stderr, "%s\n", msg.toUtf8().constData());
}

// ==========================================================
// 常量
// ==========================================================

// 三通道共用的基准 Topic（int 类型，AlwaysPolicy）
static const QString kBenchTag = QStringLiteral("bench/value");
// 延迟样本数
static const int kLatencySamples = 200;
// 吞吐负载档位
static const std::vector<int> kLoads = { 1000, 10000, 100000 };

// 各负载档等待超时（ms）：100000 档超时则如实记录并降档
static int timeoutMsFor(int n)
{
    if (n <= 1000) return 15000;
    if (n <= 10000) return 60000;
    return 180000;
}

// ==========================================================
// 延迟探针：发布时刻起计，UI 侧终端在回调/更新时记录已过时间
// ==========================================================

struct LatencyProbe {
    QElapsedTimer timer;          // 每条消息发布前 restart
    std::atomic<qint64> lastNsec{ -1 }; // 终端记录的最后一次耗时(ns)
    std::atomic<bool> active{ false };  // 吞吐阶段关闭，避免计时开销污染吞吐
};

// ==========================================================
// 基准 ViewModel — 三个通道共享（消息 → Q_PROPERTY 变化）
// ==========================================================

class BenchVM : public BaseViewModel {
    Q_OBJECT
    Q_PROPERTY(int value READ value NOTIFY valueChanged)
public:
    explicit BenchVM(QObject* parent = nullptr)
        : BaseViewModel(parent) {}

    int value() const { return m_value; }

signals:
    void valueChanged();

protected:
    /* ObserveData：ActorObserve 保证在主线程执行；更新属性并通知绑定 */
    void ObserveData(const QString& tag, const QVariant& value) override
    {
        if (tag == kBenchTag) {
            m_value = value.toInt();
            emit valueChanged();
        }
    }

private:
    int m_value = 0;
};

// ==========================================================
// 独立发布者（Observe）：从主线程向 Mediator 发布
// ==========================================================

class TestPublisher : public Observe {
    Q_OBJECT
public:
    explicit TestPublisher(QObject* parent = nullptr)
        : Observe(parent) {}

    void publishTag(const QString& tag, const QVariant& value)
    {
        Publish(tag, value);
    }
};

// ==========================================================
// Widgets 通道终端：带计数 + 延迟记录的 QWidget 属性目标
// ==========================================================

class BenchView : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
public:
    explicit BenchView(QWidget* parent = nullptr)
        : QWidget(parent) {}

    QString text() const { return m_text; }

    // 绑定写入次数 = UI 侧更新次数（Binding::BindProperty 走 setProperty → setText）
    QAtomicInt updates{ 0 };
    LatencyProbe* probe = nullptr; // 延迟探针（吞吐阶段 probe->active=false 不记录）

    void setText(const QString& t)
    {
        m_text = t;
        updates.fetchAndAddRelaxed(1);
        if (probe && probe->active.load()) {
            probe->lastNsec.store(probe->timer.nsecsElapsed());
        }
        emit textChanged();
    }

signals:
    void textChanged();

private:
    QString m_text;
};

// ==========================================================
// QML/Bridge 通道终端：JS 可调用的 C++ 计数器（Q_INVOKABLE）
// ==========================================================

class BenchRecorder : public QObject {
    Q_OBJECT
public:
    QAtomicInt count{ 0 };
    LatencyProbe* probe = nullptr;

    // QML 回调 / QJSValue callback 每次执行都会走到这里
    Q_INVOKABLE void record(const QVariant& value)
    {
        Q_UNUSED(value);
        count.fetchAndAddRelaxed(1);
        if (probe && probe->active.load()) {
            probe->lastNsec.store(probe->timer.nsecsElapsed());
        }
    }
};

// ==========================================================
// Mediator 跨线程夹具（范式同 MediatorBenchmark）
// ==========================================================

struct MediatorFixture {
    Mediator* mediator;
    QThread* thread;

    MediatorFixture() {
        mediator = new Mediator();
        thread = new QThread();
        mediator->moveToThread(thread);
        QObject::connect(thread, &QThread::finished,
                         mediator, &QObject::deleteLater);
        thread->start();
    }

    /* 把观察者接入 Mediator（BlockingQueued：返回时信号已连接） */
    void connectObserve(Observe* obs) {
        QMetaObject::invokeMethod(mediator, [this, obs]() {
            mediator->ConnectObserve(obs);
        }, Qt::BlockingQueuedConnection);
    }

    /* 订阅（在 Mediator 线程触发，保证确定性；订阅事件先于发布事件入队） */
    void subscribe(Observe* obs, const QString& tag,
                   const QVariant& value, PolicyPtr policy)
    {
        QMetaObject::invokeMethod(mediator, [obs, tag, value, policy]() {
            obs->Subscribe(tag, value, policy);
        }, Qt::BlockingQueuedConnection);
    }

    ~MediatorFixture() {
        QMetaObject::invokeMethod(mediator, "deleteLater", Qt::QueuedConnection);
        thread->quit();
        if (!thread->wait(5000)) {
            thread->terminate();
            thread->wait();
        }
        delete thread;
    }
};

// ==========================================================
// 结果记录与打印
// ==========================================================

struct PerfResult {
    std::string channel;
    int numMessages = 0;
    double elapsedMs = 0.0;
    int64_t received = 0;
    int64_t expected = 0;
    bool timedOut = false;
};

struct LatencyStats {
    int samples = 0;
    double avgUs = 0.0;
    double p50Us = 0.0;
    double p95Us = 0.0;
    double maxUs = 0.0;
};

static void printHeader()
{
    out("\n");
    out("  ===========================================================\n");
    out("    MediatorMVAQt QML 性能基准（消息 → UI 三通道对比）\n");
    out("  ===========================================================\n");
    out("\n");
    out("  [环境]\n");
    out("    Qt 版本: ");
    out(qVersion());
    out("\n");
    out("    主线程 ID: ");
    out(std::to_string((uintptr_t)QThread::currentThreadId()));
    out("\n");
#ifdef QT_NO_DEBUG
    out("    构建模式: Release\n");
#else
    out("    构建模式: Debug\n");
#endif
    out("\n");
    flush();
}

static void printLatencyHeader()
{
    std::ostringstream hs;
    hs << "  "
       << std::left << std::setw(24) << "通道"
       << std::right
       << std::setw(10) << "avg(us)"
       << std::setw(10) << "p50(us)"
       << std::setw(10) << "p95(us)"
       << std::setw(10) << "max(us)"
       << std::setw(8) << "样本" << std::endl;
    out(hs.str());
    flush();
}

static void printLatency(const std::string& channel, const LatencyStats& s)
{
    if (s.samples == 0) {
        out("  " + channel + "  无有效样本（等待超时）\n");
        return;
    }
    std::ostringstream ss;
    ss << "  "
       << std::left << std::setw(24) << channel
       << std::right
       << std::setw(10) << std::fixed << std::setprecision(2) << s.avgUs
       << std::setw(10) << std::fixed << std::setprecision(2) << s.p50Us
       << std::setw(10) << std::fixed << std::setprecision(2) << s.p95Us
       << std::setw(10) << std::fixed << std::setprecision(2) << s.maxUs
       << std::setw(8) << s.samples << std::endl;
    out(ss.str());
    flush();
}

static void printThroughputHeader()
{
    std::ostringstream hs;
    hs << "  "
       << std::left << std::setw(24) << "通道"
       << std::right
       << std::setw(12) << "负载"
       << std::setw(12) << "耗时(ms)"
       << std::setw(18) << "吞吐(条/s)"
       << std::setw(12) << "每消息(us)"
       << std::setw(12) << "状态" << std::endl;
    out(hs.str());
    flush();
}

static void printResult(const PerfResult& r)
{
    double throughput = r.numMessages / (r.elapsedMs / 1000.0);
    double perMsgUs = r.elapsedMs * 1000.0 / r.numMessages;

    std::ostringstream ss;
    ss << "  "
       << std::left << std::setw(24) << r.channel
       << std::right
       << std::setw(12) << fmtNum64(r.numMessages)
       << std::setw(12) << std::fixed << std::setprecision(2) << r.elapsedMs
       << std::setw(18) << fmtNum64((int64_t)throughput)
       << std::setw(12) << std::fixed << std::setprecision(2) << perMsgUs
       << std::setw(12);
    if (r.timedOut) {
        // 如实记录：完成量 / 期望量，报告中注明降档
        ss << "超时(" << fmtNum64(r.received)
           << "/" << fmtNum64(r.expected) << ")";
    } else {
        ss << "\xE2\x9C\x93"; // ✓
    }
    ss << std::endl;
    out(ss.str());
    flush();
}

// ==========================================================
// 通用等待：processEvents 循环直到计数达标（QTRY_* 风格）
// ==========================================================

static bool pumpUntil(const std::function<int64_t()>& countFn,
                      int64_t expected, int timeoutMs)
{
    QElapsedTimer t;
    t.start();
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);

    while (t.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        if (countFn() >= expected)
            return true;
        QThread::yieldCurrentThread();
    }
    return false;
}

// ==========================================================
// 通用吞吐测量（发布 N 条 → UI 侧全部收到）
// ==========================================================

static PerfResult runThroughput(const std::string& channel,
                                TestPublisher& pub, const QString& tag, int n,
                                const std::function<void()>& resetCount,
                                const std::function<int64_t()>& count,
                                int timeoutMs)
{
    // 预热：先发一条（值 -1），让绑定/回调路径完全就绪后清零计数
    resetCount();
    pub.publishTag(tag, QVariant(-1));
    pumpUntil(count, 1, 15000);
    resetCount();

    QElapsedTimer t;
    t.start();
    for (int i = 0; i < n; ++i)
        pub.publishTag(tag, QVariant(i));
    bool ok = pumpUntil(count, n, timeoutMs);
    double elapsed = t.elapsed();

    PerfResult r;
    r.channel = channel;
    r.numMessages = n;
    r.elapsedMs = elapsed;
    r.received = count();
    r.expected = n;
    r.timedOut = !ok;
    return r;
}

// 吞吐取 3 轮中位数：单轮结果受线程调度抖动影响大，中位数更稳定
static PerfResult runThroughputMedian(const std::string& channel,
                                      TestPublisher& pub, const QString& tag, int n,
                                      const std::function<void()>& resetCount,
                                      const std::function<int64_t()>& count,
                                      int timeoutMs)
{
    const int kRounds = 3;
    std::vector<PerfResult> rounds;
    rounds.reserve(kRounds);
    for (int r = 0; r < kRounds; ++r) {
        PerfResult res = runThroughput(channel, pub, tag, n, resetCount, count, timeoutMs);
        if (res.timedOut)
            return res; // 超时如实返回，不做中位数掩盖
        rounds.push_back(res);
    }
    std::sort(rounds.begin(), rounds.end(),
              [](const PerfResult& a, const PerfResult& b) {
                  return a.elapsedMs < b.elapsedMs;
              });
    return rounds[kRounds / 2];
}

// ==========================================================
// 通用延迟测量（单条消息 × samples 次）
// ==========================================================

static LatencyStats measureLatency(TestPublisher& pub, const QString& tag,
                                   int samples,
                                   const std::function<void()>& resetCount,
                                   const std::function<int64_t()>& count,
                                   LatencyProbe* probe)
{
    LatencyStats st;
    std::vector<double> us;
    us.reserve(samples);

    for (int i = 0; i < samples; ++i) {
        resetCount();
        probe->timer.restart();
        // 值 i+1：确保与 VM 当前值（上一迭代结果）不同，触发 valueChanged
        pub.publishTag(tag, QVariant(i + 1));
        if (!pumpUntil(count, 1, 15000)) {
            out("  [warn] 延迟样本 " + std::to_string(i) + " 等待超时，提前结束\n");
            break;
        }
        us.push_back(probe->lastNsec.load() / 1000.0); // ns → us
    }

    if (us.empty()) return st;
    std::sort(us.begin(), us.end());
    double sum = 0.0;
    for (double v : us) sum += v;

    st.samples = static_cast<int>(us.size());
    st.avgUs = sum / us.size();
    st.p50Us = us[us.size() * 50 / 100];
    st.p95Us = us[us.size() * 95 / 100];
    st.maxUs = us.back();
    return st;
}

// ==========================================================
// 单通道完整测量：延迟 + 三档吞吐
// ==========================================================

static void runChannel(const std::string& channelLabel,
                       TestPublisher& pub, const QString& tag,
                       const std::function<void()>& resetCount,
                       const std::function<int64_t()>& count,
                       LatencyProbe* probe)
{
    out("\n");
    out("  ── "); out(channelLabel); out(" ──\n");
    flush();

    // --- 延迟（发布 → UI 侧回调）---
    out("\n  延迟（发布 → UI 侧收到，单条消息 × "
        + std::to_string(kLatencySamples) + " 样本，单位 us）\n");
    probe->active.store(true);
    LatencyStats ls = measureLatency(pub, tag, kLatencySamples, resetCount, count, probe);
    probe->active.store(false);
    printLatencyHeader();
    printLatency(channelLabel, ls);

    // --- 吞吐（三档负载）---
    out("\n  吞吐（N 条消息 → UI 侧全部收到）\n");
    printThroughputHeader();
    for (int n : kLoads) {
        PerfResult r = runThroughputMedian(channelLabel, pub, tag, n,
                                           resetCount, count, timeoutMsFor(n));
        printResult(r);
    }
    flush();
}

// ==========================================================
// [1/3] Widgets Binding 通道
// ==========================================================

static void runWidgetsChannel()
{
    const std::string label = "Widgets Binding";

    BenchView view;          // 绑定目标（带计数 + 延迟探针）
    BenchVM vm;              // ViewModel（ActorObserve，主线程）
    LatencyProbe probe;
    view.probe = &probe;

    MediatorFixture fix;     // Mediator 独立线程
    TestPublisher pub;       // 主线程发布者
    fix.connectObserve(&pub);
    fix.connectObserve(&vm);
    fix.subscribe(&vm, kBenchTag, QVariant(0), std::make_shared<AlwaysPolicy>());

    // VM.value → view.text 单向绑定（含初始同步，计数会在 warmup 时清零）
    Binding::BindProperty(&view, "text", &vm, "value");
    QCoreApplication::processEvents();

    auto resetCount = [&]() { view.updates.storeRelaxed(0); };
    auto count = [&]() -> int64_t { return view.updates.loadRelaxed(); };

    runChannel(label, pub, kBenchTag, resetCount, count, &probe);
}

// ==========================================================
// [2/3] QML 声明式绑定通道
// ==========================================================

static void runQmlChannel()
{
    const std::string label = "QML Declarative";

    BenchRecorder recorder;  // QML onBenchValueChanged 调用它计数 + 记录延迟
    LatencyProbe probe;
    recorder.probe = &probe;

    // 注册 BenchVM 到 QML 类型系统（必须在 loadData 之前）
    MEDIATOR_REGISTER_QML_VIEWMODEL(BenchVM, "MyFramework.Bench", 1, 0, "BenchVM");

    QQmlApplicationEngine engine; // 内嵌 QML 加载
    engine.rootContext()->setContextProperty(QStringLiteral("rec"), &recorder);

    // 内嵌 QML：qmlRegisterType 实例化 VM（作为根对象属性，规避 Qt 5.15
    // 下 C++ 类型对象作为 QtObject 默认属性(data)子项的编译错误）
    // + 声明式绑定 property: vm.value → onBenchValueChanged 计数
    const QByteArray qmlSource = R"QML(
        import QtQml 2.0
        import MyFramework.Bench 1.0
        QtObject {
            id: root
            property BenchVM vm: BenchVM { objectName: "benchVM" }
            property int benchValue: vm.value
            onBenchValueChanged: rec.record(vm.value)
        }
    )QML";
    // 先编译校验内嵌 QML，失败时输出完整错误清单再返回
    QQmlComponent probeComp(&engine);
    probeComp.setData(qmlSource, QUrl());
    if (probeComp.isError()) {
        const QList<QQmlError> errors = probeComp.errors();
        for (const auto& e : errors) {
            qWarning().noquote() << "[QML error]" << e.line() << e.column()
                                 << e.description();
        }
        qCritical("[QmlPerfBenchmark] QML 声明式绑定加载失败（内嵌 QML 编译错误）");
        return;
    }

    engine.loadData(qmlSource);
    if (engine.rootObjects().isEmpty()) {
        qCritical("[QmlPerfBenchmark] QML 声明式绑定对象创建失败");
        return;
    }

    // 取出 QML 实例化的 VM（范式同 demo/sinewave/qml/main_qml.cpp：
    // 根对象属性 vm 持有 QML 创建的 ViewModel），接入 Mediator 并订阅
    QObject* rootObj = engine.rootObjects().first();
    auto* vm = qobject_cast<BenchVM*>(rootObj->property("vm").value<QObject*>());
    if (!vm) {
        qCritical("[QmlPerfBenchmark] 未能在 QML 中定位 BenchVM 实例");
        return;
    }

    MediatorFixture fix;
    TestPublisher pub;
    fix.connectObserve(&pub);
    fix.connectObserve(vm);
    fix.subscribe(vm, kBenchTag, QVariant(0), std::make_shared<AlwaysPolicy>());
    QCoreApplication::processEvents();

    auto resetCount = [&]() { recorder.count.storeRelaxed(0); };
    auto count = [&]() -> int64_t { return recorder.count.loadRelaxed(); };

    runChannel(label, pub, kBenchTag, resetCount, count, &probe);
}

// ==========================================================
// [3/3] QmlMediatorBridge 通道
// ==========================================================

static void runBridgeChannel()
{
    const std::string label = "QmlMediatorBridge";

    BenchRecorder recorder;  // QJSValue callback 调用它计数 + 记录延迟
    LatencyProbe probe;
    recorder.probe = &probe;

    QQmlEngine engine;       // 供 toScriptValue / evaluate
    engine.globalObject().setProperty(QStringLiteral("rec"),
                                      engine.toScriptValue(&recorder));

    // 白名单放行 bench/ 前缀（默认白名单只有 sys/、user/logging、user/logList）
    QmlMediatorBridge bridge(&engine, nullptr,
                             QStringList{ QStringLiteral("bench/") });

    MediatorFixture fix;
    TestPublisher pub;
    fix.connectObserve(&pub);
    fix.connectObserve(&bridge);

    QJSValue cb = engine.evaluate(
        QStringLiteral("(function(tag, value) { rec.record(value); })"));
    if (!cb.isCallable()) {
        qCritical("[QmlPerfBenchmark] Bridge 回调创建失败");
        return;
    }
    bridge.subscribe(kBenchTag, QVariant(0), cb);
    QCoreApplication::processEvents();

    auto resetCount = [&]() { recorder.count.storeRelaxed(0); };
    auto count = [&]() -> int64_t { return recorder.count.loadRelaxed(); };

    runChannel(label, pub, kBenchTag, resetCount, count, &probe);
}

// ==========================================================
// 入口
// ==========================================================

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    qInstallMessageHandler(benchMessageHandler); // 屏蔽 qDebug 刷屏

    initOutput();
    out("[QmlPerfBenchmark] Started.\n");
    flush();
    printHeader();

    out("\n  >> [1/3] Widgets Binding 通道\n");
    flush();
    runWidgetsChannel();

    out("\n  >> [2/3] QML 声明式绑定通道\n");
    flush();
    runQmlChannel();

    out("\n  >> [3/3] QmlMediatorBridge 通道\n");
    flush();
    runBridgeChannel();

    out("\n");
    out("  ── 测试完成 ──\n");
    out("  结果已保存到 qml_perf_YYYYMMDD_HHMMSS.txt\n");
    out("\n");

    if (g_logFile.is_open()) {
        g_logFile << "\n-- Test Complete --\n";
        g_logFile.close();
    }

    return 0;
}

#include "QmlPerfBenchmark.moc"
