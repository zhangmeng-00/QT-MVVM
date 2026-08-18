#pragma once

#include <QObject>
#include <QString>

/*
 * SineViewEventIdsQml —— QML 侧访问 SineViewEventIds 常量的桥接单例
 * ====================================================================
 * 模块职责：把 C++ 头文件 SineViewEventIds.h 中的 senderId 常量以只读
 * Q_PROPERTY 形式暴露给 QML（QML 名 SineViewEventIds，模块 MyFramework.Qml 1.0）。
 *
 * 单源原则（重要）：
 *   - C++ 字符串的唯一来源是 SineViewEventIds.h，本类的属性值直接
 *     return 对应常量，不复制字符串字面量；
 *   - 若在此重写字符串，改 senderId 时会出现双源漂移（一处漏改即静默失配），
 *     这正是本类要消灭的问题；
 *   - QML 侧使用 `SineViewEventIds.startButton` 等访问，禁止散落裸字符串。
 *
 * 属性命名：QML 面向 lowerCamelCase（startButton / frequencySlider 等），
 * 与 C++ 侧 UpperCamelCase 常量一一对应。
 *
 * 注册：qmlRegisterSingletonType 由 registerSingleton() 完成，
 * 启动器必须在 QML 引擎加载任何 QML 之前调用一次。
 */
class SineViewEventIdsQml : public QObject {
    Q_OBJECT

    // 按钮事件 ID（CONSTANT：值来自 C++ 编译期常量，QML 侧可安全内联）
    Q_PROPERTY(QString startButton READ startButton CONSTANT)
    Q_PROPERTY(QString pauseButton READ pauseButton CONSTANT)
    Q_PROPERTY(QString stopButton READ stopButton CONSTANT)

    // 参数滑块事件 ID
    Q_PROPERTY(QString frequencySlider READ frequencySlider CONSTANT)
    Q_PROPERTY(QString amplitudeSlider READ amplitudeSlider CONSTANT)
    Q_PROPERTY(QString phaseSlider READ phaseSlider CONSTANT)
    Q_PROPERTY(QString sampleCountSlider READ sampleCountSlider CONSTANT)

public:
    explicit SineViewEventIdsQml(QObject* parent = nullptr);

    // ===== 只读属性取值（直接返回 SineViewEventIds.h 中的常量） =====
    QString startButton() const;
    QString pauseButton() const;
    QString stopButton() const;
    QString frequencySlider() const;
    QString amplitudeSlider() const;
    QString phaseSlider() const;
    QString sampleCountSlider() const;

    /*
     * 注册 QML 单例：MyFramework.Qml 1.0 的 SineViewEventIds。
     * 必须在 engine.load() / setSource() 之前调用一次（重复注册会 qFatal）。
     */
    static void registerSingleton();
};
