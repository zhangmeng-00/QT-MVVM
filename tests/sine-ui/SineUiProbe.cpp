/* Qt GUI 测试插件，在实际启动的 demo 事件循环中点击真实控件并检查绘制数据。 */
#include <QApplication>
#include <QGenericPlugin>
#include <QLabel>
#include <QPushButton>
#include <QQmlContext>
#include <QQmlExpression>
#include <QQuickItem>
#include <QQuickWidget>
#include <QQuickWindow>
#include <QSlider>
#include <QTimer>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtTest>

using namespace QtCharts;

/* 从独立窗口或双视图容器定位控件，以同一组交互验收两种展示。 */
class SineUiTest : public QObject {
    Q_OBJECT
public:
    explicit SineUiTest(const QString& mode) : mode(mode) {}

private:
    QString mode;
    QWidget* widgets = nullptr;
    QQuickWidget* embedded = nullptr;
    QQuickWindow* standalone = nullptr;
    QObject* page = nullptr;
    QLineSeries* widgetSeries = nullptr;
    QLineSeries* quickSeries = nullptr;

    /* 将页面控件坐标映射到实际接收输入的窗口。 */
    void clickQuick(const char* name, bool minimum = false)
    {
        auto* item = page->findChild<QQuickItem*>(name);
        QVERIFY2(item, name);
        QPointF position = item->boundingRect().center();
        if (minimum) position.setX(1);
        const QPoint point = item->mapToScene(position).toPoint();
        if (embedded) QTest::mouseClick(embedded, Qt::LeftButton, {}, point);
        else QTest::mouseClick(standalone, Qt::LeftButton, {}, point);
    }

    /* 通过控件输入触发正常 View → VM 链路。 */
    void click(const char* name, bool preferQuick = false)
    {
        if (widgets && !preferQuick) {
            auto* button = widgets->findChild<QPushButton*>(name);
            QVERIFY2(button, name);
            QTest::mouseClick(button, Qt::LeftButton);
        } else {
            clickQuick(name);
        }
    }

    /* 双视图必须同时满足状态绑定，且绘制相同的全部点。 */
    bool status(const QString& expected) const
    {
        auto* label = widgets ? widgets->findChild<QLabel*>("statusLabel") : nullptr;
        auto* quick = page ? page->findChild<QQuickItem*>("statusLabel") : nullptr;
        return (!widgets || (label && label->text() == expected))
            && (!page || (quick && quick->property("text") == expected));
    }

    QVector<QPointF> points() const
    {
        return (widgetSeries ? widgetSeries : quickSeries)->pointsVector();
    }

private slots:
    /* 顶层窗口及两个曲线对象都取自实际启动的应用。 */
    void initTestCase()
    {
        int visible = 0;
        for (auto* window : QGuiApplication::topLevelWindows()) {
            if (!window->isVisible()) continue;
            ++visible;
            if (auto* quick = qobject_cast<QQuickWindow*>(window)) standalone = quick;
        }
        QCOMPARE(visible, mode == "dual" ? 2 : 1);
        for (auto* widget : QApplication::topLevelWidgets()) {
            if (!widget->isVisible()) continue;
            if (auto* quick = qobject_cast<QQuickWidget*>(widget)) embedded = quick;
            else if (widget->findChild<QChartView*>()) widgets = widget;
        }
        QCOMPARE(widgets != nullptr, mode != "qml");
        QCOMPARE(standalone != nullptr, mode == "qml");
        QCOMPARE(embedded != nullptr, mode == "dual");
        if (widgets) {
            auto* chart = widgets->findChild<QChartView*>()->chart();
            widgetSeries = qobject_cast<QLineSeries*>(chart->series().value(0));
            QVERIFY(widgetSeries);
        }
        if (embedded) page = embedded->rootObject();
        if (standalone) page = standalone;
        if (page) {
            auto* start = page->findChild<QQuickItem*>("startButton");
            QVERIFY(start);
            QQmlExpression series(qmlContext(start), start, "lineSeries");
            quickSeries = qobject_cast<QLineSeries*>(series.evaluate().value<QObject*>());
            QVERIFY2(quickSeries, qPrintable(series.error().toString()));
        }
    }

    /* 同时检查状态、冻结期间的点列、缓冲裁剪及停机后重新启动。 */
    void operate()
    {
        QVERIFY(status("stopped"));
        click("pauseButton");
        click("pauseButton");
        QTest::qWait(180);
        QVERIFY(status("stopped"));
        QVERIFY(points().isEmpty());
        click("startButton");
        QTRY_VERIFY(status("running"));
        QTRY_VERIFY_WITH_TIMEOUT(points().size() >= 22, 5000);
        click("pauseButton", embedded != nullptr);
        QTRY_VERIFY(status("paused"));
        const auto frozen = points();
        QTest::qWait(180);
        QCOMPARE(points(), frozen);
        if (embedded) QCOMPARE(quickSeries->pointsVector(), frozen);
        const auto limits = std::minmax_element(frozen.begin(), frozen.end(),
            [](QPointF a, QPointF b) { return a.y() < b.y(); });
        qInfo() << mode << QGuiApplication::platformName() << "points" << frozen.size()
                << "range" << limits.first->y() << limits.second->y();
        QVERIFY(limits.first->y() < -0.8 && limits.second->y() > 0.8);

        if (page) clickQuick("sampleSlider", true);
        else {
            auto* slider = widgets->findChild<QSlider*>("sampleSlider");
            QVERIFY(slider);
            QTest::keyClick(slider, Qt::Key_Home);
        }
        QTRY_COMPARE(points().size(), 10);
        QCOMPARE(points(), frozen.mid(frozen.size() - 10));
        if (embedded) {
            QCOMPARE(quickSeries->pointsVector(), points());
            QCOMPARE(widgets->findChild<QSlider*>("sampleSlider")->value(), 10);
        }
        click("pauseButton");
        QTRY_VERIFY(status("running"));
        QTRY_VERIFY(points().last().x() > frozen.last().x());
        QCOMPARE(points().size(), 10);
        click("stopButton", embedded != nullptr);
        QTRY_VERIFY(status("stopped"));
        const auto stopped = points();
        QTest::qWait(180);
        QCOMPARE(points(), stopped);
        click("startButton");
        QTRY_VERIFY(points().size() < 10 && !points().isEmpty());
        QCOMPARE(points().first().x(), 0.0);
        click("stopButton");
        QTRY_VERIFY(status("stopped"));
    }

    /* 通过窗口关闭事件退出，由外层 CTest 断言进程在时限内正常返回。 */
    void cleanupTestCase()
    {
        if (widgets) QVERIFY(widgets->close());
        if (embedded) QVERIFY(embedded->close());
        if (standalone) QVERIFY(standalone->close());
    }
};

/* -plugin sineuitest:模式 仅在测试命令中加载，不改变应用入口。 */
class SineUiPlugin : public QGenericPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QGenericPluginFactoryInterface_iid FILE "plugin.json")
public:
    QObject* create(const QString&, const QString& mode) override
    {
        auto* test = new SineUiTest(mode);
        QTimer::singleShot(0, test, [test]() {
            const int result = QTest::qExec(test, QStringList{"SineUiTest"});
            if (result) QCoreApplication::exit(result);
        });
        return test;
    }
};

#include "SineUiProbe.moc"
