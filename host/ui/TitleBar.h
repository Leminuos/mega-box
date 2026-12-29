#pragma once

#include <QWidget>

class CaptionButton;

/**
 * Thanh tiêu đề của app, gồm logo, tên app và ba nút điều khiển cửa sổ.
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
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    CaptionButton *createMinimizeButton();
    CaptionButton *createMaximizeButton();
    CaptionButton *createCloseButton();
    void toggleMaximized();
    void updateMaximizeButton();

    QWidget *m_window;
    CaptionButton *m_maximizeButton;
};
