#include "BaseViewModel.h"
#include <QMetaObject>
#include <utility>

void BaseViewModel::ObserveData(const QString& tag, const QVariant& value)
{
    Enqueue(tag, value);
}

void BaseViewModel::RegisterHandler(const QString& tag, HandlerFunc handler)
{
    m_handlers.insert(tag, std::move(handler));
}

void BaseViewModel::RegisterHandlers(
    std::initializer_list<QPair<QString, HandlerFunc>> handlers)
{
    for (const auto& pair : handlers) {
        m_handlers.insert(pair.first, pair.second);
    }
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
    for (const auto& item : batch) {
        const auto it = m_handlers.constFind(item.first);
        if (it != m_handlers.constEnd()) {
            it.value()(item.second);
        }
    }
}
