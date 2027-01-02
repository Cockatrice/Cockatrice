#ifndef DISCORD_FRAME_H
#define DISCORD_FRAME_H

#include <QByteArray>
#include <QList>
#include <QString>

class QJsonObject;

/**
 * @brief One Discord IPC frame: a little-endian opcode, a little-endian length and a JSON body.
 *
 * Discord IPC is a local byte stream, and the project's existing SocketFrameDecoder is
 * big-endian, so this codec keeps its own header state instead of sharing that decoder.
 */
class DiscordIpcFrame
{
public:
    enum class Opcode : quint32
    {
        Handshake = 0,
        Frame = 1,
        Close = 2,
        Ping = 3,
        Pong = 4,
    };

    static constexpr int HeaderSize = 8;
    static constexpr int MaxPayloadSize = 1024 * 1024;

    DiscordIpcFrame() = default;
    DiscordIpcFrame(Opcode opcode, const QByteArray &payload);

    [[nodiscard]] Opcode opcode() const
    {
        return m_opcode;
    }

    [[nodiscard]] const QByteArray &payload() const
    {
        return m_payload;
    }

    [[nodiscard]] QJsonObject json() const;
    [[nodiscard]] QByteArray encode() const;

private:
    Opcode m_opcode = Opcode::Handshake;
    QByteArray m_payload;
};

/**
 * @brief Incremental decoder for Discord IPC frames.
 *
 * Accepts split headers and payloads as well as several frames from one read. A
 * declared payload over MaxPayloadSize poisons the decoder rather than allocating
 * it.
 */
class DiscordIpcFrameDecoder
{
public:
    void append(const QByteArray &data);
    [[nodiscard]] QList<DiscordIpcFrame> takeFrames();
    [[nodiscard]] bool hasError() const
    {
        return m_error;
    }
    void reset();

private:
    QByteArray m_buffer;
    bool m_error = false;
};

#endif // DISCORD_FRAME_H
