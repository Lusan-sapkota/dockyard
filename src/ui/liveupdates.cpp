#include "liveupdates.h"

#include <QJsonObject>

LiveUpdates::LiveUpdates(QString socketPath, QObject *parent)
    : QObject(parent), m_stream(std::move(socketPath))
{
    connect(&m_stream, &dockyard::EventStream::connected, this, &LiveUpdates::resync);
    connect(&m_stream, &dockyard::EventStream::dropped, this, &LiveUpdates::resync);
    connect(&m_stream, &dockyard::EventStream::event, this, &LiveUpdates::handle);
}

void LiveUpdates::watch(const QString &type, std::function<void()> refresh)
{
    auto *timer = new QTimer(this);
    timer->setSingleShot(true);
    timer->setInterval(300);
    connect(timer, &QTimer::timeout, this, std::move(refresh));
    m_timers.insert(type, timer);
}

void LiveUpdates::handle(const QJsonObject &event)
{
    const QString action = event["Action"].toString();
    // Health checks run as exec, so these fire every few seconds without changing anything shown.
    if (action.startsWith("exec_"))
        return;
    const QString type = event["Type"].toString();
    const QJsonObject actor = event["Actor"].toObject();
    if (QTimer *timer = m_timers.value(type); timer && !timer->isActive())
        timer->start();
    emit this->event(type, action, actor["ID"].toString(), actor["Attributes"].toObject().toVariantMap(),
                     event["timeNano"].toInteger());
}
