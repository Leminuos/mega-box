#pragma once

#include "../../services/MacroProfiles.h"
#include "Overlay.h"

class Button;
class ComboBox;
class QListWidget;
class QVBoxLayout;
class TextField;
class TextLabel;

/**
 * Hộp quản lý hồ sơ macro: thêm, đổi tên, nhân bản, xóa và chọn app đi kèm.
 */
class ProfileDialog : public Overlay
{
    Q_OBJECT

public:
    explicit ProfileDialog(QWidget *parent = nullptr);

    /**
     * Mở hộp.
     *
     * @param profiles   Các hồ sơ cần sửa
     * @param currentId  Hồ sơ được chọn sẵn
     */
    void open(const MacroProfiles &profiles, int currentId);

signals:
    /**
     * Báo người dùng đã sửa xong, lúc này hộp đã đóng.
     *
     * @param profiles   Các hồ sơ sau khi sửa
     * @param currentId  Hồ sơ đang chọn trong hộp
     */
    void profilesEdited(const MacroProfiles &profiles, int currentId);

private:
    QWidget *createPanel();
    QVBoxLayout *createListSection();
    QVBoxLayout *createFormSection();
    MacroProfile &current();
    void showProfiles(int index);
    void showCurrent();
    void showNote(const QString &text, bool isError);
    void updateAppBox();
    void addProfile();
    void duplicateProfile();
    void removeProfile();
    void rename(const QString &name);
    void pickApp(int index);
    void chooseAppFile();
    void setApp(const QString &app);
    void finish();

    MacroProfiles m_profiles;
    QStringList m_apps;   /* App trong ô chọn, đứng sau mục Không tự bật */
    QListWidget *m_list;
    Button *m_addButton;
    TextField *m_nameField;
    ComboBox *m_appBox;
    Button *m_fileButton;
    TextLabel *m_note;
    Button *m_duplicateButton;
    Button *m_removeButton;
};
