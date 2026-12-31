#pragma once

#include <QByteArray>
#include <QString>

/**
 * Đổi chữ thành kiểu str của giao thức: một byte độ dài rồi tới nội dung UTF-8.
 *
 * @param text      Nội dung, dài quá thì bị cắt bớt
 * @param maxBytes  Độ dài tối đa của nội dung, 0 đến 255 byte
 * @return Dữ liệu để ghép vào payload
 */
QByteArray toProtocolString(const QString &text, int maxBytes);
