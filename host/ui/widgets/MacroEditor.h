#pragma once

#include <QTimer>

#include <optional>

#include "../../services/MacroLayout.h"
#include "Card.h"

class Button;
class IconBadge;
class IconPicker;
class QStackedLayout;
class QVBoxLayout;
class SegmentedControl;
class ShortcutField;
class TextArea;
class TextField;
class TextLabel;

/**
 * Khung sửa một nút macro: tên, loại hành động và nội dung hành động.
 */
class MacroEditor : public Card
{
    Q_OBJECT

public:
    explicit MacroEditor(QWidget *parent = nullptr);

    /**
     * Chọn nút cần sửa.
     *
     * @param key  Nút đang chọn, trống thì hiện hướng dẫn thay cho phần sửa
     */
    void setKey(const std::optional<MacroKey> &key);

    /**
     * Đổi hướng dẫn hiện khi ô đang chọn không có nút.
     *
     * @param text  Nội dung hướng dẫn
     */
    void setEmptyText(const QString &text);

    /**
     * Đổi icon của nút đang sửa rồi phát keyEdited().
     *
     * @param icon  Icon mới
     */
    void changeIcon(const MacroIcon &icon);

    /**
     * Bật hoặc tắt nút Nhân bản.
     *
     * @param isEnabled  false khi hồ sơ không còn ô trống
     */
    void setDuplicateEnabled(bool isEnabled);

    /**
     * Hiện kết quả chạy thử.
     *
     * @param isDone  true nếu chạy được
     */
    void showTestResult(bool isDone);

signals:
    /**
     * Báo người dùng vừa sửa nút.
     *
     * @param key  Nút sau khi sửa
     */
    void keyEdited(const MacroKey &key);

    /**
     * Báo người dùng muốn xem mọi icon để chọn.
     *
     * @param current  Icon đang dùng
     */
    void iconListRequested(const MacroIcon &current);

    /**
     * Báo người dùng muốn chạy thử hành động.
     *
     * Với phím tắt và gõ chữ thì phát sau khi đếm ngược xong.
     *
     * @param action  Hành động cần chạy
     */
    void testRequested(const MacroAction &action);

    /**
     * Báo người dùng muốn tạo một nút giống nút này.
     */
    void duplicateRequested();

    /**
     * Báo người dùng muốn xóa nút này.
     */
    void removeRequested();

protected:
    void hideEvent(QHideEvent *event) override;

private:
    QWidget *createForm();
    QWidget *createAppFields();
    QWidget *createShortcutFields();
    QWidget *createTextFields();
    QWidget *createCommandFields();
    QVBoxLayout *createActionSection();
    void showAction(const MacroAction &action);
    void changeName(const QString &name);
    void changeType(int index);
    void changeAction();
    void applyIcon(const MacroIcon &icon);
    void updateNameCount();
    void updateShortcutHint();
    void chooseApp();
    void toggleTest();
    void countDown();
    void stopCountdown();
    void runTest();
    MacroAction currentAction() const;

    MacroKey m_key;
    QStackedLayout *m_views;
    TextLabel *m_emptyText;
    IconBadge *m_badge;
    TextLabel *m_testStatus;
    Button *m_testButton;
    TextField *m_nameField;
    TextLabel *m_nameCount;
    IconPicker *m_iconPicker;
    SegmentedControl *m_typeControl;
    QStackedLayout *m_actionViews;
    TextField *m_appField;
    TextField *m_argumentsField;
    ShortcutField *m_shortcutField;
    Button *m_recordButton;
    TextLabel *m_shortcutHint;
    TextArea *m_textArea;
    TextField *m_commandField;
    TextField *m_folderField;
    Button *m_duplicateButton;
    QTimer m_countdownTimer;
    int m_secondsLeft = 0;
};
