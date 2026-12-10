/** @file socket_frame_decoder_test.cpp
 *  @brief Tests for the socket frame decoder's state machine.
 *  @ingroup Tests
 */

#include <QByteArray>
#include <QList>
#include <gtest/gtest.h>
#include <libcockatrice/utility/socket_frame_decoder.h>

namespace
{
QByteArray header(quint32 length)
{
    QByteArray out;
    out.append(static_cast<char>((length >> 24) & 0xff));
    out.append(static_cast<char>((length >> 16) & 0xff));
    out.append(static_cast<char>((length >> 8) & 0xff));
    out.append(static_cast<char>(length & 0xff));
    return out;
}

QByteArray frame(const QByteArray &body)
{
    return header(static_cast<quint32>(body.size())) + body;
}

struct ReceivedFrame
{
    qsizetype offset;
    qsizetype length;
};

QList<ReceivedFrame> framesOf(const QByteArray &buffer, SocketFrameDecoder &decoder)
{
    QList<ReceivedFrame> frames;
    qsizetype offset = 0;
    const auto result = decoder.read(buffer, offset, [&frames](qsizetype frameOffset, qsizetype frameLength) {
        frames.append(ReceivedFrame{.offset = frameOffset, .length = frameLength});
    });
    EXPECT_EQ(result, SocketFrameDecoder::Result::NeedMore);
    return frames;
}
} // namespace

TEST(SocketFrameDecoder, StartsWaitingForAHeader)
{
    SocketFrameDecoder decoder;
    EXPECT_EQ(decoder.getState(), SocketFrameDecoder::State::Header);
    EXPECT_EQ(decoder.getPendingLength(), 0);
}

TEST(SocketFrameDecoder, ReadsTwoFramesFromOneBuffer)
{
    SocketFrameDecoder decoder;
    const QByteArray buffer = frame("ab") + frame("cde");

    const auto frames = framesOf(buffer, decoder);

    ASSERT_EQ(frames.size(), 2);
    EXPECT_EQ(frames.at(0).offset, 4);
    EXPECT_EQ(frames.at(0).length, 2);
    EXPECT_EQ(frames.at(1).offset, 10);
    EXPECT_EQ(frames.at(1).length, 3);
    EXPECT_EQ(decoder.getState(), SocketFrameDecoder::State::Header);
}

TEST(SocketFrameDecoder, KeepsWaitingOnAPartialHeader)
{
    SocketFrameDecoder decoder;
    QByteArray buffer = header(2).left(2);
    qsizetype offset = 0;

    EXPECT_EQ(decoder.read(buffer, offset, [](qsizetype, qsizetype) {}), SocketFrameDecoder::Result::NeedMore);
    EXPECT_EQ(offset, 0);
    EXPECT_EQ(decoder.getState(), SocketFrameDecoder::State::Header);

    buffer.append(header(2).mid(2) + "ab");
    const auto frames = framesOf(buffer, decoder);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.at(0).offset, 4);
    EXPECT_EQ(frames.at(0).length, 2);
}

TEST(SocketFrameDecoder, RemembersTheLengthAcrossReads)
{
    SocketFrameDecoder decoder;
    qsizetype offset = 0;
    QByteArray buffer = header(5) + "abc";

    EXPECT_EQ(decoder.read(buffer, offset, [](qsizetype, qsizetype) {}), SocketFrameDecoder::Result::NeedMore);
    EXPECT_EQ(offset, 4); // the header is consumed, the body is not
    EXPECT_EQ(decoder.getState(), SocketFrameDecoder::State::Body);
    EXPECT_EQ(decoder.getPendingLength(), 5);

    // The caller drops the consumed prefix, so the next read starts at zero.
    buffer = buffer.mid(offset) + "de";
    offset = 0;
    QList<ReceivedFrame> frames;
    EXPECT_EQ(decoder.read(buffer, offset,
                           [&frames](qsizetype frameOffset, qsizetype frameLength) {
                               frames.append(ReceivedFrame{.offset = frameOffset, .length = frameLength});
                           }),
              SocketFrameDecoder::Result::NeedMore);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.at(0).offset, 0);
    EXPECT_EQ(frames.at(0).length, 5);
    EXPECT_EQ(decoder.getState(), SocketFrameDecoder::State::Header);
}

TEST(SocketFrameDecoder, AcceptsAnEmptyFrame)
{
    SocketFrameDecoder decoder;
    QByteArray buffer = header(0);

    const auto frames = framesOf(buffer, decoder);

    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.at(0).offset, 4);
    EXPECT_EQ(frames.at(0).length, 0);
}

TEST(SocketFrameDecoder, RejectsALengthAboveTheCap)
{
    SocketFrameDecoder decoder(4);
    QByteArray buffer = header(5) + "abcde";
    qsizetype offset = 0;

    EXPECT_EQ(decoder.read(buffer, offset, [](qsizetype, qsizetype) {}), SocketFrameDecoder::Result::Invalid);
    EXPECT_EQ(offset, 0); // the bad header stays in the buffer for the caller's log
    EXPECT_EQ(decoder.getPendingLength(), 5);
    EXPECT_EQ(decoder.getState(), SocketFrameDecoder::State::Header);
}

TEST(SocketFrameDecoder, AcceptsALengthAtTheCap)
{
    SocketFrameDecoder decoder(5);
    const QByteArray buffer = frame("abcde");

    const auto frames = framesOf(buffer, decoder);

    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.at(0).length, 5);
}

TEST(SocketFrameDecoder, ExpectsAPreambleWithoutAHeader)
{
    SocketFrameDecoder decoder;
    decoder.expectFrame(3);
    EXPECT_EQ(decoder.getState(), SocketFrameDecoder::State::Body);

    QByteArray buffer = "abc";
    qsizetype offset = 0;
    QList<ReceivedFrame> frames;
    EXPECT_EQ(decoder.read(buffer, offset,
                           [&frames](qsizetype frameOffset, qsizetype frameLength) {
                               frames.append(ReceivedFrame{.offset = frameOffset, .length = frameLength});
                           }),
              SocketFrameDecoder::Result::NeedMore);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.at(0).offset, 0);
    EXPECT_EQ(frames.at(0).length, 3);
    EXPECT_EQ(decoder.getState(), SocketFrameDecoder::State::Header);

    buffer = buffer.mid(offset) + frame("x");
    offset = 0;
    frames.clear();
    EXPECT_EQ(decoder.read(buffer, offset,
                           [&frames](qsizetype frameOffset, qsizetype frameLength) {
                               frames.append(ReceivedFrame{.offset = frameOffset, .length = frameLength});
                           }),
              SocketFrameDecoder::Result::NeedMore);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.at(0).offset, 4);
    EXPECT_EQ(frames.at(0).length, 1);
}

TEST(SocketFrameDecoder, ResetForgetsAPartialBody)
{
    SocketFrameDecoder decoder;
    qsizetype offset = 0;
    QByteArray buffer = header(5) + "ab";

    EXPECT_EQ(decoder.read(buffer, offset, [](qsizetype, qsizetype) {}), SocketFrameDecoder::Result::NeedMore);
    EXPECT_EQ(decoder.getState(), SocketFrameDecoder::State::Body);

    decoder.reset();
    EXPECT_EQ(decoder.getState(), SocketFrameDecoder::State::Header);
    EXPECT_EQ(decoder.getPendingLength(), 0);

    const auto frames = framesOf(frame("xy"), decoder);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.at(0).offset, 4);
    EXPECT_EQ(frames.at(0).length, 2);
}
