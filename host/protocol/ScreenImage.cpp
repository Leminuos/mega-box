#include "ScreenImage.h"

#include <QList>
#include <QtEndian>

#include <algorithm>

namespace {

constexpr int Width = 320;
constexpr int Height = 240;
constexpr int HeaderSize = 3;
constexpr int PixelSize = 2;
constexpr int RepeatFlag = 0x80;
constexpr int MinRepeats = 2;

quint16 readU16(const QByteArray &data, qsizetype offset)
{
    return qFromLittleEndian<quint16>(data.constData() + offset);
}

// Trả về rỗng nếu dữ liệu hỏng
QList<quint16> decodePixels(const QByteArray &data)
{
    QList<quint16> pixels;
    qsizetype pos = HeaderSize;

    while (pos < data.size()) {
        const int control = quint8(data.at(pos++));
        const bool isRepeat = control >= RepeatFlag;
        const int stored = isRepeat ? 1 : control + 1;
        if (stored * PixelSize > data.size() - pos) return {};

        if (isRepeat) {
            pixels.resize(pixels.size() + control - RepeatFlag + MinRepeats, readU16(data, pos));
        } else {
            for (int i = 0; i < stored; ++i)
                pixels.append(readU16(data, pos + i * PixelSize));
        }
        pos += stored * PixelSize;
    }
    return pixels;
}

} // namespace

ScreenImage::Result ScreenImage::update(const QByteArray &payload)
{
    if (payload.size() <= HeaderSize) return Result::Invalid;

    const int firstRow = readU16(payload, 0);
    const bool isLast = payload.at(2) != 0;
    const QList<quint16> pixels = decodePixels(payload);
    const qsizetype rowCount = pixels.size() / Width;
    if (pixels.isEmpty() || pixels.size() % Width != 0) return Result::Invalid;
    if (firstRow + rowCount > Height) return Result::Invalid;

    if (m_image.isNull()) {
        m_image = QImage(Width, Height, QImage::Format_RGB16);
        m_image.fill(Qt::black);
    }
    for (qsizetype row = 0; row < rowCount; ++row) {
        auto *line = reinterpret_cast<quint16 *>(m_image.scanLine(int(firstRow + row)));
        std::copy_n(pixels.constData() + row * Width, Width, line);
    }
    return isLast ? Result::Complete : Result::Partial;
}

const QImage &ScreenImage::image() const
{
    return m_image;
}

void ScreenImage::clear()
{
    m_image = {};
}
