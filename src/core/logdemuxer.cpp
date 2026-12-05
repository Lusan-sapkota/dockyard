#include "logdemuxer.h"

namespace dockyard {

static QString lineOf(const QByteArray &bytes)
{
    return QString::fromUtf8(bytes.endsWith('\r') ? bytes.chopped(1) : bytes);
}

QStringList LogDemuxer::feed(const QByteArray &bytes)
{
    m_raw.append(bytes);
    // Containers without a TTY send frames with an 8 byte header: stream 0 to 2, three zero bytes, big endian size.
    if (m_framed < 0 && !m_raw.isEmpty())
        m_framed = quint8(m_raw[0]) <= 2;
    while (m_framed == 1 && m_raw.size() >= 8) {
        const quint32 size = (quint8(m_raw[4]) << 24) | (quint8(m_raw[5]) << 16) | (quint8(m_raw[6]) << 8) | quint8(m_raw[7]);
        if (m_raw.size() < 8 + qsizetype(size))
            break;
        m_text.append(m_raw.mid(8, size));
        m_raw.remove(0, 8 + size);
    }
    if (m_framed == 0) {
        m_text.append(m_raw);
        m_raw.clear();
    }
    QStringList lines;
    int newline;
    while ((newline = m_text.indexOf('\n')) >= 0) {
        lines.append(lineOf(m_text.left(newline)));
        m_text.remove(0, newline + 1);
    }
    return lines;
}

QStringList LogDemuxer::flush()
{
    const QByteArray rest = m_text;
    *this = {};
    return rest.isEmpty() ? QStringList() : QStringList{lineOf(rest)};
}

}
