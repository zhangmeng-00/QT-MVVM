#include "ActorObserve.h"

#include <QDebug>
#include <QMetaObject>
#include <QThread>

ActorObserve::ActorObserve(QObject* parent, bool useSeparateThread)
    : Observe(nullptr)
{
    qDebug() << "ActorObserve ctor thread:" << QThread::currentThreadId()
             << "useSeparateThread:" << useSeparateThread;

    if (useSeparateThread) {
        m_thread = new QThread(nullptr);
        moveToThread(m_thread);

        m_thread->start();
    } else {
        setParent(parent);
    }
}

ActorObserve::~ActorObserve()
{
    if (!m_thread) {
        return;
    }

    m_thread->quit();
    if (m_thread != QThread::currentThread()) {
        m_thread->wait();
    }
    // 工作线程自身析构时由创建线程回收控制对象。
    if (m_thread == QThread::currentThread()) {
        connect(m_thread, &QThread::finished, m_thread, &QObject::deleteLater, Qt::DirectConnection);
    } else if (m_thread->thread() == QThread::currentThread()) {
        delete m_thread;
    } else {
        m_thread->deleteLater();
    }
    m_thread = nullptr;
}

void ActorObserve::handleData(const QString& tag, const QVariant& value)
{
    if (QThread::currentThread() == thread()) {
        ObserveData(tag, value);
        return;
    }

    QMetaObject::invokeMethod(
        this,
        [this, tag, value]() {
            ObserveData(tag, value);
        },
        Qt::QueuedConnection);
}
