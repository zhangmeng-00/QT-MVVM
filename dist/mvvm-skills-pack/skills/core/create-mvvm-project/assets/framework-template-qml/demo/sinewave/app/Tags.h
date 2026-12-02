#pragma once

#include <QString>

/* 正弦示例的 Mediator 命令与数据主题。UI 控件事件另见 SineViewEventIds。 */
namespace SineTags {
inline const QString Start = QStringLiteral("sine/cmd/start");
inline const QString Stop = QStringLiteral("sine/cmd/stop");
inline const QString Pause = QStringLiteral("sine/cmd/pause");
inline const QString Frequency = QStringLiteral("sine/cmd/frequency");
inline const QString Amplitude = QStringLiteral("sine/cmd/amplitude");
inline const QString Phase = QStringLiteral("sine/cmd/phase");
inline const QString SampleCount = QStringLiteral("sine/cmd/sampleCount");
inline const QString Point = QStringLiteral("sine/point");
inline const QString Status = QStringLiteral("sine/status");
}
