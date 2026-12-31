#pragma once

#include <QLineEdit>

/**
 * Ô nhập một dòng, viền cam khi đang nhập.
 */
class TextField : public QLineEdit
{
    Q_OBJECT

public:
    /**
     * Tạo ô nhập.
     *
     * @param name  Tên cho trình đọc màn hình
     */
    explicit TextField(const QString &name, QWidget *parent = nullptr);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
};
