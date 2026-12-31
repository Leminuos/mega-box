#include "MacroPage.h"

#include <QHBoxLayout>
#include <QVBoxLayout>

#include <utility>

#include "../Theme.h"
#include "../widgets/ApplyBar.h"
#include "../widgets/Button.h"
#include "../widgets/ComboBox.h"
#include "../widgets/MacroEditor.h"
#include "../widgets/MacroGrid.h"
#include "../widgets/SegmentedControl.h"
#include "../widgets/TextLabel.h"

namespace {

constexpr int SectionGap = 24;
constexpr int HintGap = 14;
constexpr int BarGap = 10;
constexpr int PageButtonGap = 8;
constexpr int ProfileBoxWidth = 170;

// Nhiều trang hơn thì chỉ hiện số để vừa bề ngang của lưới
constexpr int MaxNamedPages = 4;

const QString NewKeyName = "Nút mới";
const QString HintText = "Kéo nút để đổi chỗ. Dùng bàn phím: chọn nút rồi bấm Alt + phím mũi tên.";
const QString EmptySlotText = "Bấm một nút để sửa, bấm ô trống để thêm nút.";
const QString EmptyProfileText = "Hồ sơ này chưa có nút nào.\nBấm một ô trống để tạo nút.";
const QString ConnectedText = "Mọi thay đổi đã được áp dụng";
const QString DisconnectedText = "Chưa có box, các nút sẽ được gửi khi kết nối";

QString profileNote(const MacroProfile &profile)
{
    if (profile.id == MacroProfiles::DefaultId) return "Dùng khi không có hồ sơ nào khớp";
    if (profile.app.isEmpty()) return "Không tự bật";
    return "Tự bật khi mở " + profile.app;
}

QStringList pageNames(int count)
{
    const QString format = count > MaxNamedPages ? "%1" : "Trang %1";
    QStringList names;
    for (int page = 1; page <= count; ++page)
        names.append(format.arg(page));
    return names;
}

} // namespace

MacroPage::MacroPage(QWidget *parent)
    : Page("Macro", parent),
      m_profileBox(new ComboBox("Hồ sơ", {})),
      m_profileNote(new TextLabel({}, Theme::TextStyle::Note, Theme::TextMuted)),
      m_grid(new MacroGrid),
      m_pageControl(new SegmentedControl("Trang", pageNames(1))),
      m_addPageButton(new Button("Thêm trang")),
      m_removePageButton(new Button("Xóa trang")),
      m_editor(new MacroEditor),
      m_applyBar(new ApplyBar)
{
    addHeaderWidget(createProfileBar());
    connect(m_editor, &MacroEditor::keyEdited, this, &MacroPage::changeKey);
    connect(m_editor, &MacroEditor::duplicateRequested, this, &MacroPage::duplicateKey);
    connect(m_editor, &MacroEditor::removeRequested, this, &MacroPage::removeKey);
    connect(m_editor, &MacroEditor::testRequested, this, &MacroPage::testRequested);
    connect(m_editor, &MacroEditor::iconListRequested, this, &MacroPage::iconListRequested);
    connect(m_applyBar, &ApplyBar::discardRequested, this, &MacroPage::discardChanges);
    connect(
        m_applyBar,
        &ApplyBar::applyRequested,
        this,
        [this] { emit profilesApplied(m_draft); }
    );

    auto *content = new QHBoxLayout;
    content->setContentsMargins(HorizontalMargin, ContentGap, HorizontalMargin, VerticalMargin);
    content->setSpacing(SectionGap);
    content->addLayout(createGridSection());
    content->addWidget(m_editor, 1);

    // Thanh áp dụng nằm sát mép trang
    contentLayout()->setContentsMargins(0, 0, 0, 0);
    contentLayout()->addLayout(content, 1);
    contentLayout()->addWidget(m_applyBar);
    showProfile();
}

void MacroPage::setProfiles(const MacroProfiles &profiles)
{
    m_applied = profiles;
    discardChanges();
}

void MacroPage::openProfile(int id)
{
    m_profileId = id;
    m_currentPage = 0;
    showProfile();
}

void MacroPage::editProfiles(const MacroProfiles &profiles, int currentId)
{
    m_draft = profiles;
    if (currentId == m_profileId) showProfile();
    else openProfile(currentId);
}

void MacroPage::setConnected(bool isConnected)
{
    m_isConnected = isConnected;
    updateBar();
}

void MacroPage::showTestResult(bool isDone)
{
    m_editor->showTestResult(isDone);
}

void MacroPage::setKeyIcon(const MacroIcon &icon)
{
    m_editor->changeIcon(icon);
}

QWidget *MacroPage::createProfileBar()
{
    m_profileBox->setFixedWidth(ProfileBoxWidth);
    connect(
        m_profileBox,
        &ComboBox::activated,
        this,
        [this](int index) { openProfile(m_draft.items.at(index).id); }
    );

    auto *manageButton = new Button("Quản lý hồ sơ");
    connect(
        manageButton,
        &Button::clicked,
        this,
        [this] { emit manageRequested(m_draft, m_profileId); }
    );

    auto *bar = new QWidget;
    auto *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(BarGap);
    layout->addWidget(new TextLabel("Hồ sơ", Theme::TextStyle::Body, Theme::TextMuted));
    layout->addWidget(m_profileBox);
    layout->addWidget(m_profileNote);
    layout->addWidget(manageButton);
    return bar;
}

QLayout *MacroPage::createGridSection()
{
    connect(m_grid, &MacroGrid::slotClicked, this, &MacroPage::openSlot);
    connect(m_grid, &MacroGrid::swapRequested, this, &MacroPage::swapSlots);

    auto *hint = new TextLabel(HintText, Theme::TextStyle::Note, Theme::TextMuted);
    hint->setWordWrap(true);
    hint->setFixedWidth(m_grid->width());

    auto *section = new QVBoxLayout;
    section->setSpacing(HintGap);
    section->addWidget(m_grid);
    section->addLayout(createPageSection());
    section->addWidget(hint);
    section->addStretch();
    return section;
}

QLayout *MacroPage::createPageSection()
{
    connect(m_pageControl, &SegmentedControl::currentIndexChanged, this, &MacroPage::openPage);

    m_addPageButton->setIconName("macro_add");
    connect(m_addPageButton, &Button::clicked, this, &MacroPage::addPage);
    m_removePageButton->setIconName("delete");
    connect(m_removePageButton, &Button::clicked, this, &MacroPage::removePage);
    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(PageButtonGap);
    buttons->addWidget(m_addPageButton);
    buttons->addWidget(m_removePageButton);
    buttons->addStretch();

    auto *section = new QVBoxLayout;
    section->setSpacing(PageButtonGap);
    section->addWidget(m_pageControl);
    section->addLayout(buttons);
    return section;
}

MacroLayout &MacroPage::draftLayout()
{
    return m_draft.items[m_draft.indexOf(m_profileId)].layout;
}

MacroLayout::Page &MacroPage::draftPage()
{
    return draftLayout().pages[m_currentPage];
}

std::optional<int> MacroPage::findRoomyPage() const
{
    // Ưu tiên trang đang mở, rồi tới các trang sau, cuối cùng vòng lại từ đầu
    const MacroLayout &layout = m_draft.items.at(m_draft.indexOf(m_profileId)).layout;
    const int pageCount = int(layout.pages.size());
    for (int i = 0; i < pageCount; ++i) {
        const int page = (m_currentPage + i) % pageCount;
        if (layout.firstEmptySlot(page)) return page;
    }
    return std::nullopt;
}

void MacroPage::showProfile()
{
    // Hồ sơ đang mở có thể vừa bị xóa
    const int index = m_draft.indexOf(m_profileId);
    const MacroProfile &profile = m_draft.items.at(index);
    m_profileId = profile.id;
    m_profileBox->setItems(m_draft.names());
    m_profileBox->setCurrentIndex(index);
    m_profileNote->setText(profileNote(profile));

    const int pageCount = int(profile.layout.pages.size());
    openPage(qMin(m_currentPage, pageCount - 1));
}

void MacroPage::openPage(int page)
{
    const int pageCount = int(draftLayout().pages.size());
    m_currentPage = page;
    m_pageControl->setItems(pageNames(pageCount), page);
    m_addPageButton->setEnabled(pageCount < MacroLayout::MaxPages);
    m_removePageButton->setEnabled(pageCount > 1);
    updateGrid();
    selectSlot(m_currentSlot);
}

void MacroPage::addPage()
{
    QList<MacroLayout::Page> &pages = draftLayout().pages;
    pages.append(MacroLayout::Page());
    openPage(int(pages.size()) - 1);
}

void MacroPage::removePage()
{
    QList<MacroLayout::Page> &pages = draftLayout().pages;
    pages.removeAt(m_currentPage);
    openPage(qMin(m_currentPage, int(pages.size()) - 1));
}

void MacroPage::selectSlot(int slot)
{
    m_currentSlot = slot;
    m_grid->setCurrentSlot(slot);
    m_editor->setEmptyText(draftLayout().isEmpty() ? EmptyProfileText : EmptySlotText);
    m_editor->setKey(draftPage()[slot]);
}

void MacroPage::openSlot(int slot)
{
    std::optional<MacroKey> &key = draftPage()[slot];
    if (!key) {
        MacroKey newKey;
        newKey.id = m_draft.nextKeyId();
        newKey.name = NewKeyName;
        key = newKey;
        updateGrid();
    }
    selectSlot(slot);
}

void MacroPage::swapSlots(int from, int to)
{
    std::swap(draftPage()[from], draftPage()[to]);
    updateGrid();
    selectSlot(to);
}

void MacroPage::changeKey(const MacroKey &key)
{
    draftPage()[m_currentSlot] = key;
    updateGrid();
}

void MacroPage::duplicateKey()
{
    const std::optional<int> page = findRoomyPage();
    if (!page) return;

    MacroKey copy = *draftPage()[m_currentSlot];
    copy.id = m_draft.nextKeyId();
    const int slot = *draftLayout().firstEmptySlot(*page);
    draftLayout().pages[*page][slot] = copy;
    m_currentSlot = slot;
    openPage(*page);
}

void MacroPage::removeKey()
{
    draftPage()[m_currentSlot].reset();
    updateGrid();
    selectSlot(m_currentSlot);
}

void MacroPage::discardChanges()
{
    m_draft = m_applied;
    showProfile();
}

void MacroPage::updateGrid()
{
    m_grid->setPage(draftPage());
    m_editor->setDuplicateEnabled(findRoomyPage().has_value());
    updateBar();
}

void MacroPage::updateBar()
{
    m_applyBar->setState(
        m_draft.countChanges(m_applied),
        m_isConnected ? ConnectedText : DisconnectedText
    );
}
