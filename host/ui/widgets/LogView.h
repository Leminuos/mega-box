#pragma once

#include <QPlainTextEdit>

class FocusOutline;

/**
 * Khung nền tối hiện log, chỉ đọc, chọn và chép được chữ. Đầy thì bỏ dòng cũ nhất.
 */
class LogView : public QPlainTextEdit
{
    Q_OBJECT

public:
    explicit LogView(QWidget *parent = nullptr);

protected:
    bool event(QEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    void setUpColors();
    void drawBackground();

    FocusOutline *m_focusOutline;
};
