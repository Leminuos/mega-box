#pragma once

#include <QWidget>

class CaptionButton;

/**
 * Thanh tiêu đề của app, gồm logo, tên app và nút thu nhỏ, đóng cửa sổ.
 */
class TitleBar : public QWidget
{
    Q_OBJECT

public:
    /**
     * Tạo thanh tiêu đề.
     *
     * @param window  Cửa sổ được điều khiển, cũng là parent của thanh tiêu đề
     */
    explicit TitleBar(QWidget *window);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    CaptionButton *createMinimizeButton();
    CaptionButton *createCloseButton();

    QWidget *m_window;
};
