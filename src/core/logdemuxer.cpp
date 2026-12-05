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
    // Positions instead of removing from the front, since one read can hold thousands of frames.
    qsizetype pos = 0;
    while (m_framed == 1 && m_raw.size() - pos >= 8) {
        const quint32 size = (quint8(m_raw[pos + 4]) << 24) | (quint8(m_raw[pos + 5]) << 16) | (quint8(m_raw[pos + 6]) << 8) | quint8(m_raw[pos + 7]);
        if (m_raw.size() - pos < 8 + qsizetype(size))
            break;
        m_text.append(m_raw.constData() + pos + 8, size);
        pos += 8 + size;
    }
    if (m_framed == 0)
        pos = m_raw.size(), m_text.append(m_raw);
    m_raw.remove(0, pos);
    QStringList lines;
    qsizetype start = 0, newline;
    while ((newline = m_text.indexOf('\n', start)) >= 0) {
        lines.append(lineOf(m_text.sliced(start, newline - start)));
        start = newline + 1;
    }
    m_text.remove(0, start);
    return lines;
}

QStringList LogDemuxer::flush()
{
    const QByteArray rest = m_text;
    *this = {};
    return rest.isEmpty() ? QStringList() : QStringList{lineOf(rest)};
}

}
