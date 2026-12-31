#pragma once

#include "Overlay.h"

class Button;

/**
 * Hộp hỏi lại trước một việc khó hoàn tác
 */
class ConfirmDialog : public Overlay
{
    Q_OBJECT

public:
    /**
     * Tạo hộp hỏi.
     *
     * @param title        Câu hỏi
     * @param message      Việc sẽ xảy ra nếu đồng ý
     * @param confirmText  Chữ trên nút đồng ý
     */
    ConfirmDialog(
        const QString &title,
        const QString &message,
        const QString &confirmText,
        QWidget *parent = nullptr
    );

    /**
     * Hiện hộp hỏi và chọn sẵn nút Hủy.
     */
    void open();

signals:
    /**
     * Báo người dùng đã đồng ý, lúc này hộp hỏi đã đóng.
     */
    void confirmed();

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    void confirm();
    QWidget *createPanel(const QString &title, const QString &message);

    Button *m_cancelButton;
    Button *m_confirmButton;
};
