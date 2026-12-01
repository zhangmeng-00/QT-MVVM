#include "SineViewEventIdsQml.h"
#include "SineViewEventIds.h"

#include <QtQml/qqml.h>

SineViewEventIdsQml::SineViewEventIdsQml(QObject* parent)
    : QObject(parent)
{
}

// ===== 属性取值：全部直接返回 C++ 常量，杜绝字符串重复 =====

QString SineViewEventIdsQml::startButton() const
{
    return SineViewEventIds::StartButton;
}

QString SineViewEventIdsQml::pauseButton() const
{
    return SineViewEventIds::PauseButton;
}

QString SineViewEventIdsQml::stopButton() const
{
    return SineViewEventIds::StopButton;
}

QString SineViewEventIdsQml::frequencySlider() const
{
    return SineViewEventIds::FrequencySlider;
}

QString SineViewEventIdsQml::amplitudeSlider() const
{
    return SineViewEventIds::AmplitudeSlider;
}

QString SineViewEventIdsQml::phaseSlider() const
{
    return SineViewEventIds::PhaseSlider;
}

QString SineViewEventIdsQml::sampleCountSlider() const
{
    return SineViewEventIds::SampleCountSlider;
}

/*
 * 单例对象工厂：每次 QML 引擎首次访问 SineViewEventIds 时创建桥接实例。
 * 桥接实例无状态（只读属性），由 QML 引擎托管生命周期（JavaScriptOwnership），
 * 与引擎同生共死——不存在悬垂或双实例状态不同步的问题，
 * 因此用 qmlRegisterSingletonType（creator 版）而非 qmlRegisterSingletonInstance。
 */
static QObject* sineViewEventIdsProvider(QQmlEngine* engine, QJSEngine* scriptEngine)
{
    Q_UNUSED(engine);
    Q_UNUSED(scriptEngine);
    return new SineViewEventIdsQml();
}

void SineViewEventIdsQml::registerSingleton()
{
    qmlRegisterSingletonType<SineViewEventIdsQml>(
        "MyFramework.Qml", 1, 0, "SineViewEventIds", sineViewEventIdsProvider);
}
