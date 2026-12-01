#include "LogListViewModel.h"

#include "AlwaysPolicy.h"

#include <QBrush>
#include <QFont>

LogListTableModel::LogListTableModel(QObject* parent)
    : QAbstractTableModel(parent)
{
}

int LogListTableModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_entries.size();
}

int LogListTableModel::columnCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return 4;
}

/*
 * QML 角色映射：必须与 data() 中处理的所有角色一一对应。
 *
 * 说明：Qt 默认仅映射 DisplayRole→"display"，缺失本重写时
 * QML delegate 无法通过 model.foreground / model.font 访问样式信息。
 */
QHash<int, QByteArray> LogListTableModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[Qt::DisplayRole] = QByteArrayLiteral("display");
    roles[Qt::ForegroundRole] = QByteArrayLiteral("foreground");
    roles[Qt::FontRole] = QByteArrayLiteral("font");
    return roles;
}

QVariant LogListTableModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid()) {
        return {};
    }

    const LogEntry& entry = m_entries.at(index.row());

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case 0: return entry.timestamp;
        case 1: return entry.modelName;
        case 2: return levelToText(entry.logLevel);
        case 3: return entry.logMessage;
        default: break;
        }
    }

    if (role == Qt::ForegroundRole) {
        return QBrush(levelToColor(entry.logLevel));
    }

    if (role == Qt::FontRole) {
        // 所有行都返回有效字体：ERROR/FATAL 加粗，其余级别默认（非粗体），
        // 保证 QML delegate 的 font 属性始终有值。
        QFont font;
        font.setBold(entry.logLevel == LogLevel::ERROR || entry.logLevel == LogLevel::FATAL);
        return font;
    }

    return {};
}

QVariant LogListTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) {
        return {};
    }

    switch (section) {
    case 0: return QStringLiteral("Time");
    case 1: return QStringLiteral("Source");
    case 2: return QStringLiteral("Level");
    case 3: return QStringLiteral("Message");
    default: return {};
    }
}

// 判断 newList 是否以 oldList 为前缀（纯追加场景：新列表 = 旧列表 + 增量）
static bool startsWithEntries(const QList<LogEntry>& newList, const QList<LogEntry>& oldList)
{
    if (newList.size() < oldList.size()) {
        return false;
    }
    for (int i = 0; i < oldList.size(); ++i) {
        if (newList.at(i) != oldList.at(i)) {
            return false;
        }
    }
    return true;
}

/*
 * 计算旧列表头部与新列表尾部对齐的最大公共长度 s（满足 new[m-s..m-1] == old[0..s-1]）。
 *
 * 背景：LogModel 按 timestamp DESC 发布（最新在前），新日志出现在头部，
 * 对齐关系为"旧列表头部保留在尾部、增量插在头部、可能截掉旧列表尾部"。
 *
 * 返回值：最大公共长度；0 表示无法增量对齐，调用方应回退到整体 reset。
 */
static int commonHeadTailSize(const QList<LogEntry>& oldList, const QList<LogEntry>& newList)
{
    const int oldSize = oldList.size();
    const int newSize = newList.size();
    const int maxCommon = qMin(oldSize, newSize);
    for (int s = maxCommon; s > 0; --s) {
        bool matched = true;
        for (int k = 0; k < s; ++k) {
            if (newList.at(newSize - s + k) != oldList.at(k)) {
                matched = false;
                break;
            }
        }
        if (matched) {
            return s;
        }
    }
    return 0;
}

/*
 * 更新日志列表（增量插入语义）。
 *
 * 说明：追加/前置等增量变化通过 beginInsertRows/beginRemoveRows 通知视图，
 * 避免 QML ListView / QTableView 因 modelAboutToBeReset 整表重建而闪烁；
 * 只有清空、首次加载或无法对齐（全量重新查询）时才整体 reset。
 */
void LogListTableModel::setLogEntries(const QList<LogEntry>& entries)
{
    // 内容未变化：不触发任何模型信号
    if (entries == m_entries) {
        return;
    }

    const int oldCount = m_entries.size();
    const int newCount = entries.size();

    // 清空或首次填充：全量重建（reset 语义）
    if (oldCount == 0 || newCount == 0) {
        beginResetModel();
        m_entries = entries;
        endResetModel();
        return;
    }

    // 增量路径 A：纯追加（新列表 = 旧列表 + 增量），一次 beginInsertRows 覆盖整个区间
    if (newCount > oldCount && startsWithEntries(entries, m_entries)) {
        beginInsertRows(QModelIndex(), oldCount, newCount - 1);
        m_entries += entries.mid(oldCount, newCount - oldCount);
        endInsertRows();
        return;
    }

    // 增量路径 B：头部插入，可能同时截掉旧列表尾部（容量上限场景）
    const int common = commonHeadTailSize(m_entries, entries);
    if (common > 0) {
        const int dropped = oldCount - common;    // 被截断的旧尾部行数
        const int deltaCount = newCount - common; // 前置插入的新行数
        if (dropped > 0) {
            beginRemoveRows(QModelIndex(), common, oldCount - 1);
            m_entries.erase(m_entries.begin() + common, m_entries.begin() + oldCount);
            endRemoveRows();
        }
        if (deltaCount > 0) {
            beginInsertRows(QModelIndex(), 0, deltaCount - 1);
            m_entries = entries.mid(0, deltaCount) + m_entries;
            endInsertRows();
        }
        return;
    }

    // 无法对齐（数据重排/全量重新查询）：整体 reset
    beginResetModel();
    m_entries = entries;
    endResetModel();
}

QString LogListTableModel::levelToText(LogLevel level) const
{
    switch (level) {
    case LogLevel::Debug: return QStringLiteral("Debug");
    case LogLevel::INFO:  return QStringLiteral("INFO");
    case LogLevel::WARN:  return QStringLiteral("WARN");
    case LogLevel::ERROR: return QStringLiteral("ERROR");
    case LogLevel::FATAL: return QStringLiteral("FATAL");
    default: return QStringLiteral("UNKNOWN");
    }
}

QColor LogListTableModel::levelToColor(LogLevel level) const
{
    switch (level) {
    case LogLevel::Debug: return QColor("#9E9E9E");
    case LogLevel::INFO:  return QColor("#2E7D32");
    case LogLevel::WARN:  return QColor("#F57C00");
    case LogLevel::ERROR: return QColor("#D32F2F");
    case LogLevel::FATAL: return QColor("#B71C1C");
    default: return QColor("#212121");
    }
}

LogListViewModel::LogListViewModel(QObject* parent,
                                   const QString& subscribeTag)
    : BaseViewModel(parent)
    , m_tableModel(new LogListTableModel(this))
    , m_subscribeTag(subscribeTag)
{
    emit tableModelChanged();
}

void LogListViewModel::SetupSubscriptions()
{
    // 使用 AlwaysPolicy(true) 实现 Sticky 功能（新订阅者能收到之前的值）
    Subscribe(m_subscribeTag, QVariant::fromValue(QList<LogEntry>()), std::make_shared<AlwaysPolicy>(true));

    RegisterHandler(m_subscribeTag,
                    [this](const QVariant& value) { handleLogEntries(value); });
}

void LogListViewModel::handleLogEntries(const QVariant& value)
{
    const QList<LogEntry> logs = value.value<QList<LogEntry>>();
    m_tableModel->setLogEntries(logs);
}

