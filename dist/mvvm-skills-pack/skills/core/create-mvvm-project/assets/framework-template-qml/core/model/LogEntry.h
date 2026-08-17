#pragma once

#include <QString>
#include <QMetaType>
#include <QList>

// Windows 遗留宏守卫：
// wingdi.h 定义 `#define ERROR 0`，在包含 <windows.h> 的翻译单元中，
// 任何 `LogLevel::ERROR` 都会被宏展开为 `LogLevel::0` 导致编译错误（C2059）。
// 此处显式 #undef，保证 LogLevel 枚举不受 Windows 宏污染（Qt 代码中
// LogLevel::ERROR 语义明确，无需保留该宏）。
#ifdef ERROR
#undef ERROR
#endif

// 日志级别枚举
enum class LogLevel {
    Debug,
    INFO,
    WARN,
    ERROR,
    FATAL
};

// 日志条目结构体
struct LogEntry {
    QString timestamp;
    QString modelName;
    LogLevel logLevel;
    QString logMessage;
};

/*
 * 按值相等比较。
 *
 * 用途：LogListTableModel 增量更新时需对齐新旧日志列表，
 * 以判断哪些行是新增、哪些行被截断，从而发出正确的增量信号。
 */
inline bool operator==(const LogEntry& lhs, const LogEntry& rhs)
{
    return lhs.timestamp == rhs.timestamp
        && lhs.modelName == rhs.modelName
        && lhs.logLevel == rhs.logLevel
        && lhs.logMessage == rhs.logMessage;
}

inline bool operator!=(const LogEntry& lhs, const LogEntry& rhs)
{
    return !(lhs == rhs);
}

// 为LogEntry结构体提供Q_DECLARE_METATYPE宏，使其可以在QVariant中使用
Q_DECLARE_METATYPE(LogEntry)
Q_DECLARE_METATYPE(QList<LogEntry>)
