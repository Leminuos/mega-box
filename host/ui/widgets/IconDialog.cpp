#include "IconDialog.h"

#include <QFileDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QStandardPaths>
#include <QVBoxLayout>

#include "../Theme.h"
#include "Button.h"
#include "IconButton.h"
#include "TextLabel.h"

namespace {

constexpr int PanelPadding = 28;
constexpr int PanelGap = 16;
constexpr int GridGap = 10;
constexpr int ColumnCount = 8;
constexpr int ButtonGap = 10;

// Hai hàng, để bảng không cao hơn cửa sổ
constexpr int MaxImportedCount = 2 * ColumnCount;

const QString NoteText = "Dùng được SVG và PNG nền trong suốt. Box chỉ giữ hình dáng, không giữ màu.";

} // namespace

IconDialog::IconDialog(QWidget *parent)
    : Overlay(parent),
      m_libraryGrid(new QGridLayout),
      m_importedTitle(new TextLabel("Ảnh của bạn", Theme::TextStyle::BodyBold)),
      m_importedGrid(new QGridLayout),
      m_note(new TextLabel(NoteText, Theme::TextStyle::Note, Theme::TextMuted)),
      m_closeButton(new Button("Đóng"))
{
    setAccessibleName("Chọn icon");
    setPanel(createPanel());
}

void IconDialog::open(const MacroIcon &current)
{
    const QList<MacroIcon> imported = MacroIcon::imported().mid(0, MaxImportedCount);
    showIcons(m_libraryGrid, MacroIcon::library(), current);
    showIcons(m_importedGrid, imported, current);
    m_importedTitle->setVisible(!imported.isEmpty());
    showNote(NoteText, Theme::TextMuted);
    openWithFocus(m_closeButton);
}

QWidget *IconDialog::createPanel()
{
    m_libraryGrid->setSpacing(GridGap);
    m_importedGrid->setSpacing(GridGap);
    m_importedGrid->setAlignment(Qt::AlignLeft);
    m_note->setWordWrap(true);

    auto *fileButton = new Button("Chọn ảnh");
    fileButton->setIconName("upload");
    connect(fileButton, &Button::clicked, this, &IconDialog::chooseFile);
    connect(m_closeButton, &Button::clicked, this, &IconDialog::cancel);
    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(ButtonGap);
    buttons->addWidget(fileButton);
    buttons->addStretch();
    buttons->addWidget(m_closeButton);

    auto *panel = new QWidget;
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(PanelPadding, PanelPadding, PanelPadding, PanelPadding);
    layout->setSpacing(PanelGap);
    layout->addWidget(new TextLabel("Chọn icon", Theme::TextStyle::GroupTitle));
    layout->addLayout(m_libraryGrid);
    layout->addWidget(m_importedTitle);
    layout->addLayout(m_importedGrid);
    layout->addWidget(m_note);
    layout->addLayout(buttons);
    return panel;
}

void IconDialog::showIcons(
    QGridLayout *grid,
    const QList<MacroIcon> &icons,
    const MacroIcon &current
)
{
    while (QLayoutItem *item = grid->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    for (int i = 0; i < icons.size(); ++i) {
        const MacroIcon icon = icons.at(i);
        auto *button = new IconButton(icon);
        button->setChecked(icon == current);
        connect(button, &IconButton::clicked, this, [this, icon] { pick(icon); });
        grid->addWidget(button, i / ColumnCount, i % ColumnCount);
    }
}

void IconDialog::showNote(const QString &text, const QColor &color)
{
    m_note->setColor(color);
    m_note->setText(text);
}

void IconDialog::pick(const MacroIcon &icon)
{
    cancel();
    emit iconPicked(icon);
}

void IconDialog::chooseFile()
{
    const QString folder =
        QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    const QString path = QFileDialog::getOpenFileName(
        this,
        "Chọn ảnh",
        folder,
        "Ảnh (*.svg *.png)"
    );
    if (path.isEmpty()) return;

    QString error;
    const std::optional<MacroIcon> icon = MacroIcon::importFile(path, &error);
    if (icon) pick(*icon);
    else showNote(error, Theme::Danger);
}
