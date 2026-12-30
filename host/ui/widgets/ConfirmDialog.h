#pragma once

#include <QPointer>
#include <QWidget>

class Button;

/**
 * Hộp hỏi lại trước một việc khó hoàn tác, phủ mờ phần cửa sổ phía sau. Ban đầu đang ẩn.
 */
class ConfirmDialog : public QWidget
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

    /**
     * Đóng hộp hỏi, coi như người dùng không đồng ý.
     */
    void cancel();

signals:
    /**
     * Báo người dùng đã đồng ý, lúc này hộp hỏi đã đóng.
     */
    void confirmed();

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool focusNextPrevChild(bool next) override;

private:
    void confirm();
    QWidget *createPanel(const QString &title, const QString &message);

    Button *m_cancelButton;
    Button *m_confirmButton;
    QWidget *m_panel;
    QPointer<QWidget> m_previousFocus;
};
