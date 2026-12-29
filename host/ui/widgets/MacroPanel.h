#pragma once

#include <QList>
#include <QWidget>

class MacroButton;
class QHBoxLayout;

/**
 * Hàng nút macro của một hồ sơ, ô cuối dùng để thêm nút.
 */
class MacroPanel : public QWidget
{
    Q_OBJECT

public:
    /**
     * Nội dung của một nút.
     */
    struct Key {
        QString title;   /* Tên nút */
        QString icon;    /* Tên file trong assets/icons, không có đuôi .svg */
    };

    explicit MacroPanel(QWidget *parent = nullptr);

    /**
     * Thay toàn bộ nút đang hiện.
     *
     * @param keys  Các nút từ trái sang phải
     */
    void setKeys(const QList<Key> &keys);

signals:
    /**
     * Báo người dùng muốn sửa hoặc thêm nút.
     *
     * Phát khi bấm vào một ô bất kỳ.
     */
    void editRequested();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void addButton(MacroButton *button);

    QHBoxLayout *m_layout;
    QList<MacroButton *> m_buttons;
};
