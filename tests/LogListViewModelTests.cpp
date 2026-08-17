#include <QtTest/QtTest>

#include <QBrush>
#include <QFont>
#include <QModelIndex>

#include "LogListViewModel.h"

/*
 * LogListTableModel 的 QML 桥接测试：
 * 验证 roleNames() 角色映射完整，且 data() 对前景色/字体角色返回有效值。
 */
class LogListViewModelTests : public QObject {
    Q_OBJECT

private slots:
    /*
     * roleNames() 应包含 data() 处理的全部角色（display/foreground/font）。
     *
     * 说明：遗漏任一角色都会导致 QML delegate 无法访问对应属性。
     */
    void roleNamesContainsExpectedRoles()
    {
        LogListTableModel model;
        const QHash<int, QByteArray> roles = model.roleNames();

        QCOMPARE(roles.value(Qt::DisplayRole), QByteArrayLiteral("display"));
        QCOMPARE(roles.value(Qt::ForegroundRole), QByteArrayLiteral("foreground"));
        QCOMPARE(roles.value(Qt::FontRole), QByteArrayLiteral("font"));
        QCOMPARE(roles.size(), 3);
    }

    /*
     * data() 指定 ForegroundRole 应返回有效 QBrush（内部为级别颜色）。
     */
    void dataReturnsForegroundBrush()
    {
        LogListTableModel model;
        model.setLogEntries({ makeEntry(LogLevel::ERROR) });

        const QVariant value = model.data(model.index(0, 0), Qt::ForegroundRole);
        QVERIFY(value.isValid());
        QVERIFY(value.canConvert<QBrush>());
        QVERIFY(value.value<QBrush>().color().isValid());
    }

    /*
     * data() 指定 FontRole 时，ERROR/FATAL 行应返回加粗字体，其余级别返回默认字体。
     */
    void dataReturnsFontPerLevel()
    {
        LogListTableModel model;
        model.setLogEntries({ makeEntry(LogLevel::ERROR), makeEntry(LogLevel::INFO) });

        const QVariant errorFont = model.data(model.index(0, 0), Qt::FontRole);
        QVERIFY(errorFont.isValid());
        QVERIFY(errorFont.canConvert<QFont>());
        QVERIFY(errorFont.value<QFont>().bold());

        const QVariant infoFont = model.data(model.index(1, 0), Qt::FontRole);
        QVERIFY(infoFont.isValid());
        QVERIFY(infoFont.canConvert<QFont>());
        QVERIFY(!infoFont.value<QFont>().bold());
    }

    /*
     * 增量插入路径：追加 1 条日志必须触发 rowsAboutToBeInserted/rowsInserted，
     * 且不得触发 modelAboutToBeReset（QML ListView / QTableView 依赖增量语义避免整表重建闪烁）。
     *
     * 追加区间断言：first == last == 旧行数（即新行数 - 1）。
     */
    void appendOneRowEmitsInsertSignalsWithoutReset()
    {
        LogListTableModel model;
        QSignalSpy insertAboutSpy(&model, &QAbstractItemModel::rowsAboutToBeInserted);
        QSignalSpy insertSpy(&model, &QAbstractItemModel::rowsInserted);
        QSignalSpy resetSpy(&model, &QAbstractItemModel::modelAboutToBeReset);

        // 首次填充（空模型 → 全量加载）走 reset
        model.setLogEntries({ makeEntry(LogLevel::INFO, QStringLiteral("a")),
                              makeEntry(LogLevel::INFO, QStringLiteral("b")) });
        QCOMPARE(resetSpy.count(), 1);

        // 追加 1 条：只触发插入信号，不触发 reset
        model.setLogEntries({ makeEntry(LogLevel::INFO, QStringLiteral("a")),
                              makeEntry(LogLevel::INFO, QStringLiteral("b")),
                              makeEntry(LogLevel::INFO, QStringLiteral("c")) });

        QCOMPARE(insertAboutSpy.count(), 1);
        QCOMPARE(insertSpy.count(), 1);
        QCOMPARE(resetSpy.count(), 1); // 追加路径不得触发 modelAboutToBeReset

        const QList<QVariant> args = insertAboutSpy.takeFirst();
        QVERIFY(!qvariant_cast<QModelIndex>(args.at(0)).isValid());
        QCOMPARE(args.at(1).toInt(), 2); // first == 旧行数
        QCOMPARE(args.at(2).toInt(), 2); // last == 旧行数 == 新行数 - 1
        QCOMPARE(model.rowCount(), 3);
    }

    /*
     * 批量追加 3 条时，应使用一次 beginInsertRows 覆盖整个增量区间 [first, last]。
     */
    void appendThreeRowsReportsCorrectInsertRange()
    {
        LogListTableModel model;
        QSignalSpy insertAboutSpy(&model, &QAbstractItemModel::rowsAboutToBeInserted);
        QSignalSpy resetSpy(&model, &QAbstractItemModel::modelAboutToBeReset);

        model.setLogEntries({ makeEntry(LogLevel::INFO, QStringLiteral("a")),
                              makeEntry(LogLevel::INFO, QStringLiteral("b")) });
        QCOMPARE(resetSpy.count(), 1);

        model.setLogEntries({ makeEntry(LogLevel::INFO, QStringLiteral("a")),
                              makeEntry(LogLevel::INFO, QStringLiteral("b")),
                              makeEntry(LogLevel::INFO, QStringLiteral("c")),
                              makeEntry(LogLevel::INFO, QStringLiteral("d")),
                              makeEntry(LogLevel::INFO, QStringLiteral("e")) });

        QCOMPARE(insertAboutSpy.count(), 1); // 一次插入，不逐行 reset
        QCOMPARE(resetSpy.count(), 1);
        const QList<QVariant> args = insertAboutSpy.takeFirst();
        QCOMPARE(args.at(1).toInt(), 2); // first
        QCOMPARE(args.at(2).toInt(), 4); // last（覆盖整个增量区间）
        QCOMPARE(model.rowCount(), 5);
    }

    /*
     * 清空（空列表）属于全量重建场景，应保留 reset 路径。
     */
    void clearEntriesStillUsesReset()
    {
        LogListTableModel model;
        QSignalSpy insertSpy(&model, &QAbstractItemModel::rowsInserted);
        QSignalSpy resetSpy(&model, &QAbstractItemModel::modelAboutToBeReset);

        model.setLogEntries({ makeEntry(LogLevel::INFO, QStringLiteral("a")),
                              makeEntry(LogLevel::INFO, QStringLiteral("b")) });
        QCOMPARE(resetSpy.count(), 1);

        model.setLogEntries({});
        QCOMPARE(resetSpy.count(), 2);
        QCOMPARE(insertSpy.count(), 0);
        QCOMPARE(model.rowCount(), 0);
    }

    /*
     * 与旧内容完全无法对齐的新列表（如 SQLite 重新加载/数据重排）仍走 reset。
     */
    void reloadWithUnrelatedEntriesUsesReset()
    {
        LogListTableModel model;
        QSignalSpy insertSpy(&model, &QAbstractItemModel::rowsInserted);
        QSignalSpy resetSpy(&model, &QAbstractItemModel::modelAboutToBeReset);

        model.setLogEntries({ makeEntry(LogLevel::INFO, QStringLiteral("a")),
                              makeEntry(LogLevel::INFO, QStringLiteral("b")) });
        QCOMPARE(resetSpy.count(), 1);

        model.setLogEntries({ makeEntry(LogLevel::ERROR, QStringLiteral("x")),
                              makeEntry(LogLevel::ERROR, QStringLiteral("y")),
                              makeEntry(LogLevel::ERROR, QStringLiteral("z")) });

        QCOMPARE(resetSpy.count(), 2); // 无法增量对齐 → 全量重建
        QCOMPARE(insertSpy.count(), 0);
        QCOMPARE(model.rowCount(), 3);
    }

    /*
     * LogModel 按 timestamp DESC 发布（最新在前），新日志出现在列表头部。
     * 该真实路径同样必须走增量插入（头部 beginInsertRows），不触发 reset。
     */
    void prependNewRowsUsesInsertSignals()
    {
        LogListTableModel model;
        QSignalSpy insertAboutSpy(&model, &QAbstractItemModel::rowsAboutToBeInserted);
        QSignalSpy resetSpy(&model, &QAbstractItemModel::modelAboutToBeReset);

        model.setLogEntries({ makeEntry(LogLevel::INFO, QStringLiteral("a")),
                              makeEntry(LogLevel::INFO, QStringLiteral("b")),
                              makeEntry(LogLevel::INFO, QStringLiteral("c")) });
        QCOMPARE(resetSpy.count(), 1);

        model.setLogEntries({ makeEntry(LogLevel::INFO, QStringLiteral("d")),
                              makeEntry(LogLevel::INFO, QStringLiteral("a")),
                              makeEntry(LogLevel::INFO, QStringLiteral("b")),
                              makeEntry(LogLevel::INFO, QStringLiteral("c")) });

        QCOMPARE(insertAboutSpy.count(), 1);
        QCOMPARE(resetSpy.count(), 1);
        const QList<QVariant> args = insertAboutSpy.takeFirst();
        QCOMPARE(args.at(1).toInt(), 0); // 新行插在头部
        QCOMPARE(args.at(2).toInt(), 0);
        QCOMPARE(model.rowCount(), 4);
    }

    /*
     * 容量截断场景（等价于 LogModel 的 SQL LIMIT 上限）：新日志插入头部的同时，
     * 最旧的尾部行被移除。应分别发出 removeRows 与 insertRows，而不是整体 reset。
     */
    void prependWithTailTruncationRemovesAndInserts()
    {
        LogListTableModel model;
        QSignalSpy insertAboutSpy(&model, &QAbstractItemModel::rowsAboutToBeInserted);
        QSignalSpy removeAboutSpy(&model, &QAbstractItemModel::rowsAboutToBeRemoved);
        QSignalSpy resetSpy(&model, &QAbstractItemModel::modelAboutToBeReset);

        model.setLogEntries({ makeEntry(LogLevel::INFO, QStringLiteral("a")),
                              makeEntry(LogLevel::INFO, QStringLiteral("b")),
                              makeEntry(LogLevel::INFO, QStringLiteral("c")) });
        QCOMPARE(resetSpy.count(), 1);

        model.setLogEntries({ makeEntry(LogLevel::INFO, QStringLiteral("d")),
                              makeEntry(LogLevel::INFO, QStringLiteral("a")),
                              makeEntry(LogLevel::INFO, QStringLiteral("b")) });

        QCOMPARE(removeAboutSpy.count(), 1);
        QCOMPARE(insertAboutSpy.count(), 1);
        QCOMPARE(resetSpy.count(), 1);
        QCOMPARE(model.rowCount(), 3);

        const QList<QVariant> removeArgs = removeAboutSpy.takeFirst();
        QCOMPARE(removeArgs.at(1).toInt(), 2); // 移除旧列表尾部行
        QCOMPARE(removeArgs.at(2).toInt(), 2);
        const QList<QVariant> insertArgs = insertAboutSpy.takeFirst();
        QCOMPARE(insertArgs.at(1).toInt(), 0); // 新行插在头部
        QCOMPARE(insertArgs.at(2).toInt(), 0);
    }

private:
    // 构造一条已知数据行，供断言使用；message 用于区分对齐测试中的不同行
    static LogEntry makeEntry(LogLevel level, const QString& message = QStringLiteral("test message"))
    {
        LogEntry entry;
        entry.timestamp = QStringLiteral("2026-01-01 00:00:00");
        entry.modelName = QStringLiteral("TestModel");
        entry.logLevel = level;
        entry.logMessage = message;
        return entry;
    }
};

QTEST_MAIN(LogListViewModelTests)

#include "LogListViewModelTests.moc"
