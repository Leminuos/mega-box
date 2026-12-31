#pragma once

#include "TextField.h"

/**
 * Ô nhập tổ hợp phím: gõ tên phím như "Ctrl + Shift + B", hoặc ghi lại phím vừa bấm.
 */
class ShortcutField : public TextField
{
    Q_OBJECT

public:
    /**
     * Tạo ô nhập.
     *
     * @param name  Tên cho trình đọc màn hình
     */
    explicit ShortcutField(const QString &name, QWidget *parent = nullptr);

    /**
     * Lấy tổ hợp phím đang có.
     *
     * @return Dạng QKeySequence::PortableText như "Ctrl+Shift+B". Rỗng nếu chưa nhập đúng
     */
    QString shortcut() const;

    /**
     * Đổi tổ hợp phím đang hiện.
     *
     * @param shortcut  Dạng QKeySequence::PortableText
     */
    void setShortcut(const QString &shortcut);

    /**
     * Bắt đầu hoặc thôi ghi phím. Đang ghi thì tổ hợp bấm tiếp theo được đưa vào ô.
     *
     * @param isRecording  true để bắt đầu ghi
     */
    void setRecording(bool isRecording);

    /**
     * Kiểm tra có đang ghi phím không.
     *
     * @return true khi đang chờ người dùng bấm phím
     */
    bool isRecording() const;

signals:
    /**
     * Báo người dùng vừa đổi tổ hợp phím, bằng cách gõ hoặc ghi.
     */
    void shortcutEdited();

    /**
     * Báo bắt đầu hoặc thôi ghi phím.
     */
    void recordingChanged();

protected:
    bool event(QEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    void recordKey(const QKeyEvent *event);

    bool m_isRecording = false;
    QString m_textBeforeRecording;
};
