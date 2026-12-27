#include "discord_frame.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QtEndian>

namespace
{
constexpr quint32 OPCODE_OFFSET = 0;
constexpr quint32 LENGTH_OFFSET = 4;

quint32 readLittleEndian32(const char *data)
{
    return qFromLittleEndian<quint32>(reinterpret_cast<const uchar *>(data));
}

void writeLittleEndian32(char *data, quint32 value)
{
    qToLittleEndian<quint32>(value, reinterpret_cast<uchar *>(data));
}
} // namespace

DiscordIpcFrame::DiscordIpcFrame(Opcode opcode, const QByteArray &payload) : m_opcode(opcode), m_payload(payload)
{
}

QJsonObject DiscordIpcFrame::json() const
{
    return QJsonDocument::fromJson(m_payload).object();
}

QByteArray DiscordIpcFrame::encode() const
{
    QByteArray encoded(HeaderSize, '\0');
    writeLittleEndian32(encoded.data() + OPCODE_OFFSET, static_cast<quint32>(m_opcode));
    writeLittleEndian32(encoded.data() + LENGTH_OFFSET, static_cast<quint32>(m_payload.size()));
    encoded.append(m_payload);
    return encoded;
}

void DiscordIpcFrameDecoder::append(const QByteArray &data)
{
    if (!m_error) {
        m_buffer.append(data);
    }
}

QList<DiscordIpcFrame> DiscordIpcFrameDecoder::takeFrames()
{
    QList<DiscordIpcFrame> frames;
    if (m_error) {
        return frames;
    }

    while (m_buffer.size() >= DiscordIpcFrame::HeaderSize) {
        const quint32 opcode = readLittleEndian32(m_buffer.constData() + OPCODE_OFFSET);
        const quint32 length = readLittleEndian32(m_buffer.constData() + LENGTH_OFFSET);
        if (length > static_cast<quint32>(DiscordIpcFrame::MaxPayloadSize)) {
            m_error = true;
            m_buffer.clear();
            return frames;
        }
        if (m_buffer.size() < DiscordIpcFrame::HeaderSize + static_cast<int>(length)) {
            break;
        }

        const int frameSize = DiscordIpcFrame::HeaderSize + static_cast<int>(length);
        frames.append(DiscordIpcFrame(static_cast<DiscordIpcFrame::Opcode>(opcode),
                                      m_buffer.mid(DiscordIpcFrame::HeaderSize, static_cast<int>(length))));
        m_buffer.remove(0, frameSize);
    }

    return frames;
}

void DiscordIpcFrameDecoder::reset()
{
    m_buffer.clear();
    m_error = false;
}
