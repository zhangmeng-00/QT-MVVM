#pragma once

/*
 * QmlViewModelRegistration.h
 * ----------------------------------------------------------------------------
 * 模块职责：提供统一的 QML ViewModel 类型注册宏，供业务代码在 main.cpp 中
 * 把 C++ ViewModel 暴露给 QML 引擎使用。
 *
 * 为什么不用 QML_ELEMENT（Qt5.15 的选择）：
 *   1. Qt 5.15 中 QML_ELEMENT 只是展开为
 *      Q_CLASSINFO("QML.Element", "auto") 的死代码宏，
 *      它依赖 qmltyperegistrar（Qt6 新增工具）在编译期扫描 moc 元信息
 *      自动生成 qmltypes 注册链，而 Qt5.15 没有这条链路。
 *   2. qt_add_qml_module 是 Qt6 的 CMake API，Qt5.15 的 CMake 侧不存在。
 *   因此 Qt5.15 下 QML 类型注册的唯一正确方式是运行时显式调用
 *   qmlRegisterType<T>() —— 本头文件的宏正是它的薄封装。
 *
 * Qt6 升级后的切换路径：
 *   1. 在 ViewModel 类声明处加 QML_ELEMENT（或 QML_NAMED_ELEMENT(QmlName)）；
 *   2. CMake 中用 qt_add_qml_module 声明 URI 与版本；
 *   3. 删除 main.cpp 中的本宏调用。
 *   届时本头文件将退化为空壳，可整体删除。
 *
 * 失败语义：qmlRegisterType 在类型非法（重复注册同名、URI 非法等）时
 * 直接 qFatal/assert，属编程错误，应在开发期暴露，故不包 try/catch，
 * 也不吞掉返回值。
 */

#include <QtQml/qqml.h>

/*
 * MEDIATOR_REGISTER_QML_VIEWMODEL(ClassName, Uri, Major, Minor, QmlName)
 * ----------------------------------------------------------------------------
 * 参数说明：
 *   - ClassName：要注册的 ViewModel 类名（必须是 QObject 派生类，含 Q_OBJECT）
 *   - Uri：      QML 模块 URI，如 "MyFramework.Qml"
 *   - Major：    版本号主版本，如 1
 *   - Minor：    版本号次版本，如 0
 *   - QmlName：  QML 侧暴露的名称（字符串字面量），如 "TemperatureViewModel"
 *
 * 返回值：qmlRegisterType 返回的类型 id（一般无需使用）。
 * 副作用：把 ClassName 注册到 QML 引擎的类型系统，之后 QML 中即可用
 *          "import Uri Major.Minor" + QmlName 实例化该类型。
 */
#define MEDIATOR_REGISTER_QML_VIEWMODEL(ClassName, Uri, Major, Minor, QmlName) \
    qmlRegisterType<ClassName>(Uri, Major, Minor, QmlName)

/*
 * 用法示例（伪代码）：
 *
 * // ---- TemperatureViewModel.h ----
 * #include "BaseViewModel.h"
 *
 * class TemperatureViewModel : public BaseViewModel {
 *     Q_OBJECT
 *     Q_PROPERTY(double temperature READ temperature NOTIFY temperatureChanged)
 *     // ...
 * };
 *
 * // ---- main.cpp ----
 * #include <QGuiApplication>
 * #include <QQmlApplicationEngine>
 * #include "QmlViewModelRegistration.h"
 * #include "TemperatureViewModel.h"
 *
 * int main(int argc, char* argv[])
 * {
 *     QGuiApplication app(argc, argv);
 *
 *     // 注册：QML 中 import MyFramework.Qml 1.0 后可用 TemperatureViewModel
 *     MEDIATOR_REGISTER_QML_VIEWMODEL(TemperatureViewModel,
 *                                     "MyFramework.Qml", 1, 0,
 *                                     "TemperatureViewModel");
 *
 *     QQmlApplicationEngine engine;
 *     engine.load(QUrl("qrc:/main.qml"));
 *     return app.exec();
 * }
 */
