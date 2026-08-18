#pragma once

/*
 * SineViewEventIds.h —— View 事件 senderId 契约（单一字符串来源）
 * ====================================================================
 * 模块职责：集中定义 Sine Wave Demo 中 View → ViewModel 事件通道的
 * senderId 常量。View 层（Widgets / QML）与具体 ViewModel override 都
 * 引用本头文件的常量，禁止在 .cpp / .qml 中散落裸字符串。
 *
 * 约束（见 docs/superpowers/specs/2026-08-13-view-event-message-contract-design.md）：
 *   - senderId 是 View 内部 UI 事件来源的稳定标识，不是 Mediator tag，
 *     也不是业务状态（sine/cmd/* 等 Mediator tag 与 senderId 相互独立）；
 *   - C++ 使用 inline const QString（header-only，无 ODR 问题）；
 *   - QML 侧通过 SineViewEventIdsQml 桥接单例访问同一份常量，
 *     不得在 QML 或桥中重新书写字符串，防止双源漂移；
 *   - senderId 改名属 UI 契约变更，需同步 View 与 ViewModel override 并加测试。
 */
#include <QString>

namespace SineViewEventIds {

// 启动 / 暂停 / 停止 按钮
inline const QString StartButton = QStringLiteral("sine/start");
inline const QString PauseButton = QStringLiteral("sine/pause");
inline const QString StopButton  = QStringLiteral("sine/stop");

// 参数控制滑块
inline const QString FrequencySlider = QStringLiteral("sine/frequency");
inline const QString AmplitudeSlider = QStringLiteral("sine/amplitude");
inline const QString PhaseSlider     = QStringLiteral("sine/phase");
inline const QString SampleCountSlider = QStringLiteral("sine/sampleCount");

} // namespace SineViewEventIds
