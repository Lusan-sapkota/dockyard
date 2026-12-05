#include "inspector.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QJsonDocument>

#include "details.h"

Inspector::Inspector(QObject *parent) : QObject(parent)
{
    connect(&m_client, &dockyard::DockerClient::inspected, this, &Inspector::setDetails);
    connect(&m_client, &dockyard::DockerClient::logsReady, this, &Inspector::setLogs);
    connect(&m_client, &dockyard::DockerClient::failed, this, &Inspector::setError);
}

void Inspector::open(const QString &kind, const QString &id, const QString &title)
{
    m_kind = kind;
    m_id = id;
    m_title = title;
    m_facts.clear();
    m_raw.clear();
    m_logs.clear();
    m_logLines.clear();
    refresh();
}

void Inspector::close()
{
    m_id.clear();
    emit changed();
}

void Inspector::refresh()
{
    if (m_id.isEmpty())
        return;
    m_loading = true;
    m_error.clear();
    m_client.inspect(m_kind, m_id);
    if (m_kind == "container")
        m_client.logs(m_id, m_logTail);
    emit changed();
}

void Inspector::copyText(const QString &text) const
{
    QGuiApplication::clipboard()->setText(text);
}

void Inspector::setDetails(const QString &id, const QByteArray &json)
{
    if (id != m_id)
        return;
    m_facts.clear();
    for (const dockyard::Fact &fact : dockyard::summarize(m_kind, json))
        m_facts.append(QVariantMap{{"label", fact.label}, {"value", fact.value}});
    m_raw = QString::fromUtf8(QJsonDocument::fromJson(json).toJson(QJsonDocument::Indented));
    m_loading = false;
    emit changed();
}

void Inspector::setLogs(const QString &id, const QString &text)
{
    if (id != m_id)
        return;
    // Very large text makes the TextArea slow, so only the newest part is shown.
    m_logs = text.isEmpty() ? QStringLiteral("No log output yet.") : dockyard::keepTail(text, 1024 * 1024);
    m_logLines = m_logs.trimmed().split('\n');
    emit changed();
}

void Inspector::setError(const QString &message)
{
    m_error = message;
    m_loading = false;
    emit changed();
}
