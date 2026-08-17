#pragma once

#include <QString>
#include <QMetaType>
#include <QList>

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
