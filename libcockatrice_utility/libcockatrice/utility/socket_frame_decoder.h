#ifndef COCKATRICE_SOCKET_FRAME_DECODER_H
#define COCKATRICE_SOCKET_FRAME_DECODER_H

#include <QByteArray>
#include <QtGlobal>
#include <limits>

/**
 * @brief Splits a length-prefixed byte stream into frames.
 *
 * The wire format is a sequence of big-endian 32-bit lengths, each followed by
 * that many payload bytes. The client and both server socket readers used to
 * encode the two halves of that format with a bool plus a length. This class
 * names them: waiting for the next length (`Header`), and waiting for the body
 * of the frame whose length was already read (`Body`).
 *
 * The caller owns the buffer and the read offset. On `NeedMore` the offset
 * points just past whatever was consumed (a header, or nothing), so the caller
 * can keep the unconsumed suffix and try again after the next socket read. On
 * `Invalid` the offending length is left in getPendingLength(), the header is
 * not consumed, and the machine is back in `Header` so the caller can log and
 * close the connection. The default cap is the signed int range the protobuf
 * parsers accept; a reader with its own protocol limit passes it instead.
 */
class SocketFrameDecoder
{
public:
    enum class State
    {
        Header,
        Body,
    };

    enum class Result
    {
        NeedMore,
        Invalid,
    };

    explicit SocketFrameDecoder(quint32 maxFrameLength = static_cast<quint32>(std::numeric_limits<int>::max()))
        : maxFrameLength(maxFrameLength)
    {
    }

    /**
     * @brief Reads every complete frame from @p buffer at @p offset.
     *
     * Calls handler(frameOffset, frameLength) for each complete frame in order.
     * The offset always points past the last consumed frame or header, never
     * into the middle of a frame.
     */
    template <typename Handler> Result read(const QByteArray &buffer, qsizetype &offset, Handler &&handler)
    {
        while (true) {
            if (state == State::Header) {
                if (buffer.size() - offset < 4) {
                    return Result::NeedMore;
                }
                const auto *header = reinterpret_cast<const unsigned char *>(buffer.constData() + offset);
                const quint32 length = (static_cast<quint32>(header[0]) << 24) +
                                       (static_cast<quint32>(header[1]) << 16) +
                                       (static_cast<quint32>(header[2]) << 8) + static_cast<quint32>(header[3]);
                if (length > maxFrameLength) {
                    pendingLength = static_cast<qsizetype>(length);
                    state = State::Header;
                    return Result::Invalid;
                }
                pendingLength = static_cast<qsizetype>(length);
                offset += 4;
                state = State::Body;
            }
            if (buffer.size() - offset < pendingLength) {
                return Result::NeedMore;
            }
            const qsizetype frameOffset = offset;
            const qsizetype frameLength = pendingLength;
            offset += frameLength;
            state = State::Header;
            handler(frameOffset, frameLength);
        }
    }

    /**
     * @brief Declares that the next frame has @p length bytes and no header.
     *
     * The one caller that needs this is the legacy 60-byte XML preamble the v14
     * server sends before the first framed message.
     */
    void expectFrame(qsizetype length)
    {
        pendingLength = length;
        state = State::Body;
    }

    void reset()
    {
        state = State::Header;
        pendingLength = 0;
    }

    [[nodiscard]] qsizetype getPendingLength() const
    {
        return pendingLength;
    }

    [[nodiscard]] State getState() const
    {
        return state;
    }

private:
    quint32 maxFrameLength;
    qsizetype pendingLength = 0;
    State state = State::Header;
};

#endif // COCKATRICE_SOCKET_FRAME_DECODER_H
