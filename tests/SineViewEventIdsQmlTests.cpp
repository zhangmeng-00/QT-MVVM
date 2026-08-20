#include <QtTest/QtTest>

#include <QQmlComponent>
#include <QQmlEngine>

#include "SineViewEventIds.h"
#include "SineViewEventIdsQml.h"
#include "SineQmlRegistration.h"

/*
 * SineViewEventIdsQmlTests —— 验证 QML 桥接单例与 C++ 常量单源一致
 * ====================================================================
 * 职责：
 *   - 验证 SineViewEventIdsQml 的每个只读 Q_PROPERTY（QML 名 SineViewEventIds）
 *     与 SineViewEventIds.h 中对应 C++ 常量完全一致；
 *   - 桥接类不复制字符串字面量，属性值直接 return 常量——
 *     若桥接或 QML 中出现第二份字符串，测试将抓出双源漂移。
 *
 * 三种读取路径都覆盖：
 *   1. 直接调用 C++ getter；
 *   2. 经 QMetaObject::property 读取（QML 引擎访问属性的底层路径）；
 *   3. 真实 QQmlEngine 注册单例后，由 QML 脚本读取属性值。
 */

class SineViewEventIdsQmlTests : public QObject {
    Q_OBJECT

private slots:
    /*
     * Given：SineViewEventIdsQml 桥接实例
     * When：调用 7 个只读属性 getter
     * Then：每个返回值与对应 C++ SineViewEventIds 常量相等
     */
    void qmlBridgeGettersMatchCppConstants()
    {
        SineViewEventIdsQml ids;

        QCOMPARE(ids.startButton(), SineViewEventIds::StartButton);
        QCOMPARE(ids.pauseButton(), SineViewEventIds::PauseButton);
        QCOMPARE(ids.stopButton(), SineViewEventIds::StopButton);
        QCOMPARE(ids.frequencySlider(), SineViewEventIds::FrequencySlider);
        QCOMPARE(ids.amplitudeSlider(), SineViewEventIds::AmplitudeSlider);
        QCOMPARE(ids.phaseSlider(), SineViewEventIds::PhaseSlider);
        QCOMPARE(ids.sampleCountSlider(), SineViewEventIds::SampleCountSlider);
    }

    /*
     * Given：SineViewEventIdsQml 桥接实例
     * When：经 QMetaObject::property 按 QML 属性名读取（QML 引擎底层路径）
     * Then：读到的 QVariant 与对应 C++ 常量相等
     */
    void qmlBridgeMetaObjectPropertiesMatchCppConstants()
    {
        SineViewEventIdsQml ids;
        const QMetaObject* mo = ids.metaObject();

        struct PropertyCase {
            const char* qmlName;
            QString cppValue;
        };
        const PropertyCase cases[] = {
            { "startButton",       SineViewEventIds::StartButton },
            { "pauseButton",       SineViewEventIds::PauseButton },
            { "stopButton",        SineViewEventIds::StopButton },
            { "frequencySlider",   SineViewEventIds::FrequencySlider },
            { "amplitudeSlider",   SineViewEventIds::AmplitudeSlider },
            { "phaseSlider",       SineViewEventIds::PhaseSlider },
            { "sampleCountSlider", SineViewEventIds::SampleCountSlider },
        };

        for (const auto& c : cases) {
            int idx = mo->indexOfProperty(c.qmlName);
            QVERIFY2(idx >= 0, c.qmlName);
            QCOMPARE(mo->property(idx).read(&ids).toString(), c.cppValue);
        }
    }

    /*
     * Given：已注册 SineViewEventIds 单例的 QQmlEngine
     * When：QML 脚本读取 SineViewEventIds.{startButton,...} 各属性
     * Then：读取值与对应 C++ 常量相等（端到端验证 QML 侧可用且同源）
     */
    void qmlSingletonExposesSameValues()
    {
        SineViewEventIdsQml::registerSingleton();

        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData(QByteArray(
            "import MyFramework.Qml 1.0\n"
            "import QtQml 2.15\n"
            "QtObject {\n"
            "    property string startButton: SineViewEventIds.startButton\n"
            "    property string pauseButton: SineViewEventIds.pauseButton\n"
            "    property string stopButton: SineViewEventIds.stopButton\n"
            "    property string frequencySlider: SineViewEventIds.frequencySlider\n"
            "    property string amplitudeSlider: SineViewEventIds.amplitudeSlider\n"
            "    property string phaseSlider: SineViewEventIds.phaseSlider\n"
            "    property string sampleCountSlider: SineViewEventIds.sampleCountSlider\n"
            "}\n"),
            QUrl(QStringLiteral("qrc:/SineViewEventIdsQmlTests.qml")));

        QVERIFY2(component.isReady(), qPrintable(component.errorString()));

        QScopedPointer<QObject> obj(component.create());
        QVERIFY(obj);

        QCOMPARE(obj->property("startButton").toString(), SineViewEventIds::StartButton);
        QCOMPARE(obj->property("pauseButton").toString(), SineViewEventIds::PauseButton);
        QCOMPARE(obj->property("stopButton").toString(), SineViewEventIds::StopButton);
        QCOMPARE(obj->property("frequencySlider").toString(), SineViewEventIds::FrequencySlider);
        QCOMPARE(obj->property("amplitudeSlider").toString(), SineViewEventIds::AmplitudeSlider);
        QCOMPARE(obj->property("phaseSlider").toString(), SineViewEventIds::PhaseSlider);
        QCOMPARE(obj->property("sampleCountSlider").toString(), SineViewEventIds::SampleCountSlider);
    }

    /*
     * Given：统一 QML 类型注册入口
     * When：QML 声明基类属性并实例化具体 ViewModel
     * Then：BaseViewModel / SineViewModel / EventIds 均可见，组件可创建
     */
    void centralRegistrationExposesBaseAndConcreteViewModel()
    {
        registerSineQmlTypes();

        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData(QByteArray(
            "import MyFramework.Qml 1.0\n"
            "import QtQml 2.15\n"
            "QtObject {\n"
            "    property BaseViewModel vm: SineViewModel {}\n"
            "    property string startId: SineViewEventIds.startButton\n"
            "}\n"),
            QUrl(QStringLiteral("qrc:/SineQmlRegistrationTests.qml")));

        QVERIFY2(component.isReady(), qPrintable(component.errorString()));
        QScopedPointer<QObject> obj(component.create());
        QVERIFY(obj);
        QVERIFY(obj->property("vm").value<QObject*>() != nullptr);
        QCOMPARE(obj->property("startId").toString(), SineViewEventIds::StartButton);
    }
};

QTEST_MAIN(SineViewEventIdsQmlTests)

#include "SineViewEventIdsQmlTests.moc"
