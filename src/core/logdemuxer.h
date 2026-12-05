#pragma once

#include <QByteArray>
#include <QStringList>

namespace dockyard {

// Splits a Docker log stream into lines, even when frames or lines are cut across reads.
class LogDemuxer
{
public:
    QStringList feed(const QByteArray &bytes);
    // Returns the last line when the stream ended without a newline.
    QStringList flush();

private:
    QByteArray m_raw;
    QByteArray m_text;
    int m_framed = -1;
};

}
