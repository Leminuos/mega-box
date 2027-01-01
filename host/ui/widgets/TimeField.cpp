#include "TimeField.h"

namespace {

constexpr int Width = 80;
constexpr int MaxLength = 5;
const QString DisplayFormat = "HH:mm";
const QString InputFormat = "H:m";

} // namespace

TimeField::TimeField(const QString &name, QWidget *parent) : TextField(name, parent)
{
    setFixedWidth(Width);
    setMaxLength(MaxLength);
    showTime();
    connect(this, &QLineEdit::editingFinished, this, &TimeField::readText);
}

QTime TimeField::time() const
{
    return m_time;
}

void TimeField::setTime(const QTime &time)
{
    if (time == m_time) return;

    m_time = time;
    showTime();
}

void TimeField::readText()
{
    const QTime time = QTime::fromString(text().trimmed(), InputFormat);
    const bool isEdited = time.isValid() && time != m_time;
    if (isEdited) m_time = time;
    showTime();
    if (isEdited) emit timeEdited(time);
}

void TimeField::showTime()
{
    setText(m_time.toString(DisplayFormat));
}
