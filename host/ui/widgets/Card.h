#pragma once

#include <QWidget>

/**
 * Khung nền trắng bo góc, chứa nội dung của một nhóm.
 */
class Card : public QWidget
{
    Q_OBJECT

public:
    explicit Card(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
};
