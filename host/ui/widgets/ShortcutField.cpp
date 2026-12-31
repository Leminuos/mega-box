#include "ShortcutField.h"

#include <QKeyEvent>
#include <QKeySequence>
#include <QRegularExpression>

namespace {

const QString DisplaySeparator = " + ";
const QString RecordingText = "Nhấn tổ hợp phím…";

bool isModifierKey(int key)
{
    switch (key) {
    case Qt::Key_Control:
    case Qt::Key_Shift:
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
    case Qt::Key_Meta:
    case Qt::Key_Super_L:
    case Qt::Key_Super_R:
    case Qt::Key_CapsLock:
    case Qt::Key_NumLock:
    case Qt::Key_ScrollLock:
    case Qt::Key_unknown:
    case 0:
        return true;
    default:
        return false;
    }
}

QString toDisplayText(const QString &shortcut)
{
    if (shortcut.isEmpty()) return {};

    // Dấu + cuối cùng có thể chính là phím cần bấm
    QString text = shortcut.chopped(1);
    text.replace("+", DisplaySeparator);
    text.append(shortcut.back());
    static const QRegularExpression metaName("\\bMeta\\b");
    return text.replace(metaName, "Win");
}

QString toShortcut(const QString &text)
{
    static const QRegularExpression separator("\\s*\\+\\s*");
    static const QRegularExpression winName("\\bWin\\b", QRegularExpression::CaseInsensitiveOption);
    QString portable = text.trimmed();
    portable.replace(separator, "+");
    portable.replace(winName, "Meta");

    const QKeySequence sequence(portable, QKeySequence::PortableText);
    if (sequence.count() != 1 || isModifierKey(sequence[0].key())) return {};
    return sequence.toString(QKeySequence::PortableText);
}

} // namespace

ShortcutField::ShortcutField(const QString &name, QWidget *parent) : TextField(name, parent)
{
    connect(this, &QLineEdit::textEdited, this, &ShortcutField::shortcutEdited);
}

QString ShortcutField::shortcut() const
{
    return toShortcut(m_isRecording ? m_textBeforeRecording : text());
}

void ShortcutField::setShortcut(const QString &shortcut)
{
    setRecording(false);
    setText(toDisplayText(shortcut));
}

void ShortcutField::setRecording(bool isRecording)
{
    if (m_isRecording == isRecording) return;

    m_isRecording = isRecording;
    if (isRecording) {
        m_textBeforeRecording = text();
        setText(RecordingText);
        setFocus();
    } else {
        setText(m_textBeforeRecording);
    }
    setReadOnly(isRecording);
    emit recordingChanged();
}

bool ShortcutField::isRecording() const
{
    return m_isRecording;
}

bool ShortcutField::event(QEvent *event)
{
    if (!m_isRecording) return TextField::event(event);

    switch (event->type()) {
    case QEvent::ShortcutOverride:
        // Không để phím tắt của app chạy trong lúc ghi
        event->accept();
        return true;
    case QEvent::KeyPress:
        recordKey(static_cast<QKeyEvent *>(event));
        event->accept();
        return true;
    default:
        return TextField::event(event);
    }
}

void ShortcutField::focusOutEvent(QFocusEvent *event)
{
    TextField::focusOutEvent(event);
    setRecording(false);
}

void ShortcutField::recordKey(const QKeyEvent *event)
{
    if (isModifierKey(event->key())) return;

    // Shift+Tab được Qt báo thành một phím riêng
    const bool isBacktab = event->key() == Qt::Key_Backtab;
    const Qt::Key key = isBacktab ? Qt::Key_Tab : Qt::Key(event->key());
    const Qt::KeyboardModifiers modifiers = event->modifiers() & ~Qt::KeypadModifier;
    const QKeySequence sequence(QKeyCombination(modifiers, key));
    setShortcut(sequence.toString(QKeySequence::PortableText));
    emit shortcutEdited();
}
