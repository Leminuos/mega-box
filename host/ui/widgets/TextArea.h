#pragma once

#include <QPlainTextEdit>

/**
 * Ô nhập nhiều dòng, viền cam khi đang nhập.
 */
class TextArea : public QPlainTextEdit
{
    Q_OBJECT

public:
    /**
     * Tạo ô nhập.
     *
     * @param name  Tên cho trình đọc màn hình
     */
    explicit TextArea(const QString &name, QWidget *parent = nullptr);

protected:
    bool event(QEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    void drawBackground();
};
