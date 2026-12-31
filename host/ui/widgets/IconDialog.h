#pragma once

#include "../../services/MacroIcon.h"
#include "Overlay.h"

class Button;
class QGridLayout;
class TextLabel;

/**
 * Bảng chọn icon cho nút macro, gồm icon có sẵn và ảnh của người dùng.
 */
class IconDialog : public Overlay
{
    Q_OBJECT

public:
    explicit IconDialog(QWidget *parent = nullptr);

    /**
     * Mở bảng.
     *
     * @param current  Icon đang dùng
     */
    void open(const MacroIcon &current);

signals:
    /**
     * Báo người dùng đã chọn một icon, lúc này bảng đã đóng.
     *
     * @param icon  Icon vừa chọn
     */
    void iconPicked(const MacroIcon &icon);

private:
    QWidget *createPanel();
    void showIcons(QGridLayout *grid, const QList<MacroIcon> &icons, const MacroIcon &current);
    void showNote(const QString &text, const QColor &color);
    void pick(const MacroIcon &icon);
    void chooseFile();

    QGridLayout *m_libraryGrid;
    TextLabel *m_importedTitle;
    QGridLayout *m_importedGrid;
    TextLabel *m_note;
    Button *m_closeButton;
};
