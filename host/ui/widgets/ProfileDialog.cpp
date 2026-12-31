#include "ProfileDialog.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QListWidget>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QVBoxLayout>

#include <algorithm>

#include "../../platform/RunningApps.h"
#include "../Theme.h"
#include "Button.h"
#include "ComboBox.h"
#include "TextField.h"
#include "TextLabel.h"

namespace {

constexpr int PanelWidth = 680;
constexpr int PanelPadding = 28;
constexpr int PanelGap = 20;
constexpr int ColumnGap = 24;
constexpr int SectionGap = 16;
constexpr int FieldGap = 6;
constexpr int ButtonGap = 10;
constexpr int ListWidth = 220;
constexpr int ListHeight = 300;
constexpr int ListItemHeight = 36;
constexpr int NoteHeight = 40;

const QString NewProfileName = "Hồ sơ mới";
const QString NoAppText = "Không tự bật";
const QString DefaultNote =
    "Dùng khi không có hồ sơ nào khớp với app đang mở. Đây cũng là bộ nút lưu trên box.";
const QString AppNote = "Box đổi sang hồ sơ này khi bạn chuyển sang app đã chọn.";

} // namespace

ProfileDialog::ProfileDialog(QWidget *parent)
    : Overlay(parent),
      m_list(new QListWidget),
      m_addButton(new Button("Thêm hồ sơ")),
      m_nameField(new TextField("Tên hồ sơ")),
      m_appBox(new ComboBox("Tự bật khi mở", {NoAppText})),
      m_fileButton(new Button("Chọn file")),
      m_note(new TextLabel({}, Theme::TextStyle::Note, Theme::TextMuted)),
      m_duplicateButton(new Button("Nhân bản")),
      m_removeButton(new Button("Xóa hồ sơ", Button::Variant::Danger))
{
    setAccessibleName("Quản lý hồ sơ");
    setPanel(createPanel());
}

void ProfileDialog::open(const MacroProfiles &profiles, int currentId)
{
    m_profiles = profiles;
    m_apps = RunningApps::withWindow();
    showProfiles(m_profiles.indexOf(currentId));
    openWithFocus(m_list);
}

QWidget *ProfileDialog::createPanel()
{
    auto *columns = new QHBoxLayout;
    columns->setSpacing(ColumnGap);
    columns->addLayout(createListSection());
    columns->addLayout(createFormSection(), 1);

    auto *cancelButton = new Button("Hủy");
    connect(cancelButton, &Button::clicked, this, &ProfileDialog::cancel);
    auto *doneButton = new Button("Xong", Button::Variant::Primary);
    connect(doneButton, &Button::clicked, this, &ProfileDialog::finish);
    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(ButtonGap);
    buttons->addStretch();
    buttons->addWidget(cancelButton);
    buttons->addWidget(doneButton);

    auto *panel = new QWidget;
    panel->setFixedWidth(PanelWidth);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(PanelPadding, PanelPadding, PanelPadding, PanelPadding);
    layout->setSpacing(PanelGap);
    layout->addWidget(new TextLabel("Quản lý hồ sơ", Theme::TextStyle::GroupTitle));
    layout->addLayout(columns);
    layout->addLayout(buttons);
    return panel;
}

QVBoxLayout *ProfileDialog::createListSection()
{
    QPalette palette = m_list->palette();
    palette.setColor(QPalette::Base, Theme::SurfaceAlt);
    palette.setColor(QPalette::Text, Theme::Text);
    palette.setColor(QPalette::Highlight, Theme::AccentSoft);
    palette.setColor(QPalette::HighlightedText, Theme::AccentText);
    m_list->setPalette(palette);
    m_list->setAccessibleName("Hồ sơ");
    m_list->setFont(Theme::font(Theme::TextStyle::BodyBold));
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->setFixedSize(ListWidth, ListHeight);
    connect(m_list, &QListWidget::currentRowChanged, this, &ProfileDialog::showCurrent);

    m_addButton->setIconName("macro_add");
    connect(m_addButton, &Button::clicked, this, &ProfileDialog::addProfile);

    auto *section = new QVBoxLayout;
    section->setSpacing(ButtonGap);
    section->addWidget(m_list);
    section->addWidget(m_addButton, 0, Qt::AlignLeft);
    return section;
}

QVBoxLayout *ProfileDialog::createFormSection()
{
    m_nameField->setMaxLength(MacroProfile::MaxNameLength);
    connect(m_nameField, &QLineEdit::textEdited, this, &ProfileDialog::rename);
    auto *nameSection = new QVBoxLayout;
    nameSection->setSpacing(FieldGap);
    nameSection->addWidget(new TextLabel("Tên hồ sơ", Theme::TextStyle::BodyBold));
    nameSection->addWidget(m_nameField);

    m_appBox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_appBox->setMinimumWidth(0);
    connect(m_appBox, &ComboBox::activated, this, &ProfileDialog::pickApp);
    connect(m_fileButton, &Button::clicked, this, &ProfileDialog::chooseAppFile);
    auto *appRow = new QHBoxLayout;
    appRow->setSpacing(ButtonGap);
    appRow->addWidget(m_appBox, 1);
    appRow->addWidget(m_fileButton);

    m_note->setWordWrap(true);
    m_note->setFixedHeight(NoteHeight);
    m_note->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    auto *appSection = new QVBoxLayout;
    appSection->setSpacing(FieldGap);
    appSection->addWidget(new TextLabel("Tự bật khi mở", Theme::TextStyle::BodyBold));
    appSection->addLayout(appRow);
    appSection->addWidget(m_note);

    m_duplicateButton->setIconName("copy");
    connect(m_duplicateButton, &Button::clicked, this, &ProfileDialog::duplicateProfile);
    m_removeButton->setIconName("delete");
    connect(m_removeButton, &Button::clicked, this, &ProfileDialog::removeProfile);
    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(ButtonGap);
    buttons->addWidget(m_duplicateButton);
    buttons->addWidget(m_removeButton);
    buttons->addStretch();

    auto *section = new QVBoxLayout;
    section->setSpacing(SectionGap);
    section->addLayout(nameSection);
    section->addLayout(appSection);
    section->addLayout(buttons);
    section->addStretch();
    return section;
}

MacroProfile &ProfileDialog::current()
{
    return m_profiles.items[m_list->currentRow()];
}

void ProfileDialog::showProfiles(int index)
{
    {
        const QSignalBlocker blocker(m_list);
        m_list->clear();
        m_list->addItems(m_profiles.names());
        for (int i = 0; i < m_list->count(); ++i)
            m_list->item(i)->setSizeHint(QSize(0, ListItemHeight));
        m_list->setCurrentRow(index);
    }
    showCurrent();
}

void ProfileDialog::showCurrent()
{
    const bool isDefault = current().id == MacroProfiles::DefaultId;
    const bool hasRoom = m_profiles.items.size() < MacroProfiles::MaxCount;

    m_nameField->setText(current().name);
    m_nameField->setEnabled(!isDefault);
    m_appBox->setEnabled(!isDefault);
    m_fileButton->setEnabled(!isDefault);
    m_removeButton->setEnabled(!isDefault);
    m_duplicateButton->setEnabled(hasRoom);
    m_addButton->setEnabled(hasRoom);
    updateAppBox();
    showNote(isDefault ? DefaultNote : AppNote, false);
}

void ProfileDialog::showNote(const QString &text, bool isError)
{
    m_note->setColor(isError ? Theme::Danger : Theme::TextMuted);
    m_note->setText(text);
}

void ProfileDialog::updateAppBox()
{
    // App đã chọn có thể đang không chạy
    const QString app = current().app;
    if (!app.isEmpty() && !m_apps.contains(app, Qt::CaseInsensitive)) {
        m_apps.append(app);
        m_apps.sort(Qt::CaseInsensitive);
    }
    m_appBox->setItems(QStringList(NoAppText) + m_apps);

    const auto isCurrent = [&app](const QString &name) {
        return name.compare(app, Qt::CaseInsensitive) == 0;
    };
    const auto found = std::find_if(m_apps.cbegin(), m_apps.cend(), isCurrent);
    if (found != m_apps.cend()) m_appBox->setCurrentIndex(int(found - m_apps.cbegin()) + 1);
}

void ProfileDialog::addProfile()
{
    m_profiles.add(NewProfileName, {});
    showProfiles(int(m_profiles.items.size()) - 1);
    m_nameField->setFocus();
    m_nameField->selectAll();
}

void ProfileDialog::duplicateProfile()
{
    const MacroProfile source = current();
    m_profiles.add(source.name, source.layout);
    showProfiles(int(m_profiles.items.size()) - 1);
    m_nameField->setFocus();
    m_nameField->selectAll();
}

void ProfileDialog::removeProfile()
{
    const int index = m_list->currentRow();
    m_profiles.items.removeAt(index);
    showProfiles(index - 1);
    m_list->setFocus();
}

void ProfileDialog::rename(const QString &name)
{
    current().name = name;
    m_list->currentItem()->setText(name);
}

void ProfileDialog::pickApp(int index)
{
    setApp(index == 0 ? QString() : m_apps.at(index - 1));
}

void ProfileDialog::chooseAppFile()
{
    const QString folder =
        QStandardPaths::writableLocation(QStandardPaths::ApplicationsLocation);
    const QString path = QFileDialog::getOpenFileName(this, "Chọn app", folder, "App (*.exe)");
    if (!path.isEmpty()) setApp(QFileInfo(path).fileName());
}

void ProfileDialog::setApp(const QString &app)
{
    const int ownerId = m_profiles.idForApp(app);
    const bool isTaken = ownerId != MacroProfiles::DefaultId && ownerId != current().id;
    if (isTaken) {
        const QString owner = m_profiles.items.at(m_profiles.indexOf(ownerId)).name;
        showNote(QString("%1 đang đi kèm hồ sơ %2.").arg(app, owner), true);
    } else {
        current().app = app;
        showNote(AppNote, false);
    }
    updateAppBox();
}

void ProfileDialog::finish()
{
    for (MacroProfile &profile : m_profiles.items) {
        profile.name = profile.name.trimmed();
        if (profile.name.isEmpty()) profile.name = NewProfileName;
    }
    const int currentId = current().id;
    cancel();
    emit profilesEdited(m_profiles, currentId);
}
