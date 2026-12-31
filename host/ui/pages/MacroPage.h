#pragma once

#include "../../services/MacroProfiles.h"
#include "Page.h"

class ApplyBar;
class Button;
class ComboBox;
class MacroEditor;
class MacroGrid;
class SegmentedControl;
class TextLabel;

/**
 * Trang Macro: sắp xếp và sửa nút của các hồ sơ. Thay đổi chỉ có hiệu lực khi bấm Áp
 * dụng.
 */
class MacroPage : public Page
{
    Q_OBJECT

public:
    explicit MacroPage(QWidget *parent = nullptr);

    /**
     * Đổi các hồ sơ đang dùng, bỏ mọi thay đổi chưa áp dụng.
     *
     * @param profiles  Các hồ sơ đang dùng
     */
    void setProfiles(const MacroProfiles &profiles);

    /**
     * Chuyển sang sửa một hồ sơ, bắt đầu từ trang đầu.
     *
     * @param id  Mã hồ sơ
     */
    void openProfile(int id);

    /**
     * Thay các hồ sơ đang sửa, chưa áp dụng.
     *
     * @param profiles   Các hồ sơ sau khi sửa
     * @param currentId  Hồ sơ cần hiện
     */
    void editProfiles(const MacroProfiles &profiles, int currentId);

    /**
     * Đổi trạng thái kết nối đang hiện.
     *
     * @param isConnected  true khi box đang kết nối
     */
    void setConnected(bool isConnected);

    /**
     * Hiện kết quả chạy thử.
     *
     * @param isDone  true nếu chạy được
     */
    void showTestResult(bool isDone);

    /**
     * Đổi icon của nút đang sửa.
     *
     * @param icon  Icon mới
     */
    void setKeyIcon(const MacroIcon &icon);

signals:
    /**
     * Báo người dùng muốn xem mọi icon để chọn.
     *
     * @param current  Icon đang dùng
     */
    void iconListRequested(const MacroIcon &current);

    /**
     * Báo người dùng muốn dùng các hồ sơ vừa sửa.
     *
     * @param profiles  Các hồ sơ mới
     */
    void profilesApplied(const MacroProfiles &profiles);

    /**
     * Báo người dùng muốn mở hộp quản lý hồ sơ.
     *
     * @param profiles   Các hồ sơ đang sửa
     * @param currentId  Hồ sơ đang hiện
     */
    void manageRequested(const MacroProfiles &profiles, int currentId);

    /**
     * Báo người dùng muốn chạy thử một hành động.
     *
     * @param action  Hành động cần chạy
     */
    void testRequested(const MacroAction &action);

private:
    QWidget *createProfileBar();
    QLayout *createGridSection();
    QLayout *createPageSection();
    MacroLayout &draftLayout();
    MacroLayout::Page &draftPage();
    std::optional<int> findRoomyPage() const;
    void showProfile();
    void openPage(int page);
    void addPage();
    void removePage();
    void selectSlot(int slot);
    void openSlot(int slot);
    void swapSlots(int from, int to);
    void changeKey(const MacroKey &key);
    void duplicateKey();
    void removeKey();
    void discardChanges();
    void updateGrid();
    void updateBar();

    MacroProfiles m_applied;
    MacroProfiles m_draft;
    int m_profileId = MacroProfiles::DefaultId;
    int m_currentPage = 0;
    int m_currentSlot = 0;
    bool m_isConnected = false;
    ComboBox *m_profileBox;
    TextLabel *m_profileNote;
    MacroGrid *m_grid;
    SegmentedControl *m_pageControl;
    Button *m_addPageButton;
    Button *m_removePageButton;
    MacroEditor *m_editor;
    ApplyBar *m_applyBar;
};
