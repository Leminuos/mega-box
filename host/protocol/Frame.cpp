#include "Frame.h"

#include <QLoggingCategory>
#include <QtEndian>

Q_LOGGING_CATEGORY(lcProtocol, "protocol")

namespace {

constexpr int HeaderSize = 8;
constexpr int CrcSize = 2;
constexpr int MaxPayloadSize = 1024;
constexpr int MaxFrameSize = HeaderSize + MaxPayloadSize + CrcSize;
constexpr int MaxEncodedSize = MaxFrameSize + MaxFrameSize / 254 + 1;
constexpr int MaxCobsCount = 0xFF;

// CRC-16/CCITT-FALSE
quint16 calculateCrc(const QByteArray &data)
{
    quint16 crc = 0xFFFF;
    for (const char byte : data) {
        crc ^= quint16(quint8(byte) << 8);
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc & 0x8000) ? quint16((crc << 1) ^ 0x1021) : quint16(crc << 1);
    }
    return crc;
}

void appendU16(QByteArray &data, quint16 value)
{
    data.append(char(value & 0xFF));
    data.append(char(value >> 8));
}

quint16 readU16(const QByteArray &data, qsizetype offset)
{
    return qFromLittleEndian<quint16>(data.constData() + offset);
}

QByteArray cobsEncode(const QByteArray &data)
{
    QByteArray encoded(1, '\0');
    qsizetype countPos = 0;
    int count = 1;

    for (qsizetype i = 0; i < data.size(); ++i) {
        const char byte = data.at(i);
        if (byte != 0) {
            encoded.append(byte);
            ++count;
        }

        const bool isLast = i + 1 == data.size();
        if (byte == 0 || (count == MaxCobsCount && !isLast)) {
            encoded[countPos] = char(count);
            countPos = encoded.size();
            encoded.append('\0');
            count = 1;
        }
    }

    encoded[countPos] = char(count);
    return encoded;
}

// Trả về rỗng nếu dữ liệu hỏng
QByteArray cobsDecode(const QByteArray &encoded)
{
    QByteArray data;
    qsizetype pos = 0;

    while (pos < encoded.size()) {
        const int count = quint8(encoded.at(pos++));
        if (count == 0 || count - 1 > encoded.size() - pos) return {};

        data.append(encoded.constData() + pos, count - 1);
        pos += count - 1;
        if (count != MaxCobsCount && pos < encoded.size()) data.append('\0');
    }
    return data;
}

} // namespace

QByteArray Frame::encode() const
{
    Q_ASSERT(payload.size() <= MaxPayloadSize);

    QByteArray data;
    data.append(char(version));
    data.append(char(type));
    data.append(char(flags));
    data.append('\0');
    appendU16(data, seq);
    appendU16(data, quint16(payload.size()));
    data.append(payload);
    appendU16(data, calculateCrc(data));

    // Byte 00 ở đầu tách frame này khỏi phần còn dở của frame trước
    return QByteArray(1, '\0') + cobsEncode(data) + QByteArray(1, '\0');
}

std::optional<Frame> Frame::decode(const QByteArray &encoded)
{
    const QByteArray data = cobsDecode(encoded);
    if (data.size() < HeaderSize + CrcSize) return std::nullopt;

    const int length = readU16(data, 6);
    if (length > MaxPayloadSize) return std::nullopt;
    if (data.size() != HeaderSize + length + CrcSize) return std::nullopt;

    const qsizetype crcPos = data.size() - CrcSize;
    if (readU16(data, crcPos) != calculateCrc(data.first(crcPos))) return std::nullopt;

    Frame frame;
    frame.version = quint8(data.at(0));
    frame.type = MessageType(quint8(data.at(1)));
    frame.flags = quint8(data.at(2));
    frame.seq = readU16(data, 4);
    frame.payload = data.sliced(HeaderSize, length);
    return frame;
}

QList<Frame> FrameReader::append(const QByteArray &data)
{
    QList<Frame> frames;

    for (const char byte : data) {
        if (byte != 0) {
            if (m_buffer.size() < MaxEncodedSize) m_buffer.append(byte);
            else m_isOverflow = true;
            continue;
        }

        if (!m_buffer.isEmpty()) {
            const std::optional<Frame> frame = m_isOverflow ? std::nullopt : Frame::decode(m_buffer);
            if (frame) frames.append(*frame);
            else qCWarning(lcProtocol) << "Dropped bad frame," << m_buffer.size() << "bytes";
        }
        clear();
    }
    return frames;
}

void FrameReader::clear()
{
    m_buffer.clear();
    m_isOverflow = false;
}
