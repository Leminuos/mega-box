#include "MacroPage.h"

#include <QHBoxLayout>
#include <QVBoxLayout>

#include <utility>

#include "../Theme.h"
#include "../widgets/ApplyBar.h"
#include "../widgets/MacroEditor.h"
#include "../widgets/MacroGrid.h"
#include "../widgets/TextLabel.h"

namespace {

constexpr int SectionGap = 24;
constexpr int HintGap = 14;

const QString NewKeyName = "Nút mới";
const QString HintText = "Kéo nút để đổi chỗ. Dùng bàn phím: chọn nút rồi bấm Alt + phím mũi tên.";
const QString ConnectedText = "Box đang dùng bộ nút này";
const QString DisconnectedText = "Chưa có box, bộ nút sẽ được gửi khi kết nối";

} // namespace

MacroPage::MacroPage(QWidget *parent)
    : Page("Macro", parent),
      m_grid(new MacroGrid),
      m_editor(new MacroEditor),
      m_applyBar(new ApplyBar)
{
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
        [this] { emit layoutApplied(m_draft); }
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
    setMacroLayout({});
}

void MacroPage::setMacroLayout(const MacroLayout &layout)
{
    m_applied = layout;
    discardChanges();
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
    section->addWidget(hint);
    section->addStretch();
    return section;
}

void MacroPage::selectSlot(int slot)
{
    m_currentSlot = slot;
    m_grid->setCurrentSlot(slot);
    m_editor->setKey(m_draft.keys[slot]);
}

void MacroPage::openSlot(int slot)
{
    std::optional<MacroKey> &key = m_draft.keys[slot];
    if (!key) {
        MacroKey newKey;
        newKey.id = m_draft.nextId();
        newKey.name = NewKeyName;
        key = newKey;
        updateGrid();
    }
    selectSlot(slot);
}

void MacroPage::swapSlots(int from, int to)
{
    std::swap(m_draft.keys[from], m_draft.keys[to]);
    updateGrid();
    selectSlot(to);
}

void MacroPage::changeKey(const MacroKey &key)
{
    m_draft.keys[m_currentSlot] = key;
    updateGrid();
}

void MacroPage::duplicateKey()
{
    const std::optional<int> slot = m_draft.firstEmptySlot();
    if (!slot) return;

    MacroKey copy = *m_draft.keys[m_currentSlot];
    copy.id = m_draft.nextId();
    m_draft.keys[*slot] = copy;
    updateGrid();
    selectSlot(*slot);
}

void MacroPage::removeKey()
{
    m_draft.keys[m_currentSlot].reset();
    updateGrid();
    selectSlot(m_currentSlot);
}

void MacroPage::discardChanges()
{
    m_draft = m_applied;
    updateGrid();
    selectSlot(m_currentSlot);
}

void MacroPage::updateGrid()
{
    m_grid->setMacroLayout(m_draft);
    m_editor->setDuplicateEnabled(m_draft.firstEmptySlot().has_value());
    updateBar();
}

void MacroPage::updateBar()
{
    m_applyBar->setState(changeCount(), m_isConnected ? ConnectedText : DisconnectedText);
}

int MacroPage::changeCount() const
{
    int count = 0;
    for (int slot = 0; slot < MacroLayout::SlotCount; ++slot) {
        if (!(m_draft.keys[slot] == m_applied.keys[slot])) ++count;
    }
    return count;
}
