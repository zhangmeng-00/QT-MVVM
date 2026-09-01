#include "BaseViewModel.h"
#include <QMetaObject>

void BaseViewModel::ObserveData(const QString& tag, const QVariant& value)
{
    Enqueue(tag, value);
}

void BaseViewModel::Enqueue(const QString& tag, const QVariant& value)
{
    if (m_shuttingDown.load()) return;
    {
        QMutexLocker lock(&m_queueMutex);
        m_queue.append({tag, value});
    }
    if (!m_drainScheduled.exchange(true)) {
        const bool scheduled = QMetaObject::invokeMethod(this, [this]() {
            m_drainScheduled.store(false);
            Drain();
        }, Qt::QueuedConnection);
        if (!scheduled) m_drainScheduled.store(false);
    }
}

void BaseViewModel::Drain()
{
    QList<QPair<QString, QVariant>> batch;
    {
        QMutexLocker lock(&m_queueMutex);
        batch.swap(m_queue);
    }
    for (const auto& item : batch) ProcessData(item.first, item.second);
}
