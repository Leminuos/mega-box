#pragma once

#include <QObject>

/**
 * Nhận mọi log của app để giao diện hiện được. Log vẫn ra console như cũ.
 */
class LogService : public QObject
{
    Q_OBJECT

public:
    /**
     * Bắt đầu nhận log. Tạo một lần, sau QApplication và trước các phần có ghi log.
     */
    explicit LogService(QObject *parent = nullptr);
    ~LogService() override;

signals:
    /**
     * Báo có một dòng log mới.
     *
     * Phát trong luồng giao diện, kể cả khi log được ghi từ luồng khác.
     *
     * @param line  Nội dung gồm giờ, nhóm log và tin
     */
    void lineLogged(const QString &line);
};
