#include "ProtocolString.h"

static bool isInsideCharacter(char byte)
{
    return (byte & 0xC0) == 0x80;
}

QByteArray toProtocolString(const QString &text, int maxBytes)
{
    // Font trên box chỉ có chữ dựng sẵn, không ghép được dấu rời
    QByteArray bytes = text.normalized(QString::NormalizationForm_C).toUtf8();
    if (bytes.size() > maxBytes) {
        qsizetype size = maxBytes;
        while (size > 0 && isInsideCharacter(bytes.at(size))) --size;
        bytes.truncate(size);
    }
    return bytes.prepend(char(bytes.size()));
}
