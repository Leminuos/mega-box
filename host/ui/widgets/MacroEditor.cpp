#include "MacroEditor.h"

#include <QFileDialog>
#include <QHBoxLayout>
#include <QSignalBlocker>
#include <QStackedLayout>
#include <QStandardPaths>
#include <QVBoxLayout>

#include <chrono>

#include "../Theme.h"
#include "Button.h"
#include "Divider.h"
#include "IconBadge.h"
#include "IconPicker.h"
#include "SegmentedControl.h"
#include "ShortcutField.h"
#include "TextArea.h"
#include "TextField.h"
#include "TextLabel.h"

using namespace std::chrono_literals;

namespace {

constexpr QMargins CardMargins{20, 16, 20, 16};
constexpr int SectionGap = 12;
constexpr int FieldGap = 6;
constexpr int ButtonGap = 8;
constexpr int HeaderGap = 12;
constexpr int TextAreaHeight = 100;

// Đủ để chuyển sang cửa sổ cần thử
constexpr int CountdownSeconds = 3;

const QStringList TypeNames{"Mở app", "Phím tắt", "Gõ chữ", "Chạy lệnh"};
const QString TestText = "Thử trên PC";
const QString ShortcutHint = "Tổ hợp có phím Win thì gõ tay, ví dụ Win + Shift + S.";
const QString ShortcutError = "Chưa đúng tổ hợp phím, ví dụ đúng: Ctrl + Shift + B.";

QVBoxLayout *createFieldLayout(QWidget *parent = nullptr)
{
    auto *layout = new QVBoxLayout(parent);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(FieldGap);
    return layout;
}

QHBoxLayout *createNameRow(const QString &name, QWidget *note = nullptr)
{
    auto *row = new QHBoxLayout;
    row->addWidget(new TextLabel(name, Theme::TextStyle::BodyBold));
    row->addStretch();
    if (note) row->addWidget(note);
    return row;
}

QHBoxLayout *createInputRow(QWidget *field, QWidget *button)
{
    auto *row = new QHBoxLayout;
    row->setSpacing(ButtonGap);
    row->addWidget(field, 1);
    row->addWidget(button);
    return row;
}

TextLabel *createNote(const QString &text)
{
    return new TextLabel(text, Theme::TextStyle::Note, Theme::TextMuted);
}

} // namespace

MacroEditor::MacroEditor(QWidget *parent)
    : Card(parent),
      m_views(new QStackedLayout(this)),
      m_emptyText(createNote({})),
      m_badge(new IconBadge("macro_app", Theme::Accent)),
      m_testStatus(createNote({})),
      m_testButton(new Button(TestText)),
      m_nameField(new TextField("Tên hiện trên nút")),
      m_nameCount(createNote({})),
      m_iconPicker(new IconPicker),
      m_typeControl(new SegmentedControl("Khi bấm nút", TypeNames)),
      m_actionViews(new QStackedLayout),
      m_appField(new TextField("App")),
      m_argumentsField(new TextField("Tham số")),
      m_shortcutField(new ShortcutField("Phím tắt")),
      m_recordButton(new Button("Ghi phím")),
      m_shortcutHint(createNote(ShortcutHint)),
      m_textArea(new TextArea("Đoạn chữ sẽ gõ")),
      m_commandField(new TextField("Lệnh")),
      m_folderField(new TextField("Thư mục chạy")),
      m_duplicateButton(new Button("Nhân bản"))
{
    m_emptyText->setAlignment(Qt::AlignCenter);
    m_views->addWidget(m_emptyText);
    m_views->addWidget(createForm());

    m_countdownTimer.setInterval(1s);
    connect(&m_countdownTimer, &QTimer::timeout, this, &MacroEditor::countDown);
}

void MacroEditor::setKey(const std::optional<MacroKey> &key)
{
    stopCountdown();
    m_testStatus->clear();
    m_views->setCurrentIndex(key ? 1 : 0);
    if (!key) return;

    m_key = *key;
    m_badge->setIcon(key->icon.source());
    m_iconPicker->setMacroIcon(key->icon);
    m_nameField->setText(key->name);
    updateNameCount();
    showAction(key->action);
}

void MacroEditor::setEmptyText(const QString &text)
{
    m_emptyText->setText(text);
}

void MacroEditor::changeIcon(const MacroIcon &icon)
{
    m_iconPicker->setMacroIcon(icon);
    applyIcon(icon);
}

void MacroEditor::setDuplicateEnabled(bool isEnabled)
{
    m_duplicateButton->setEnabled(isEnabled);
}

void MacroEditor::showTestResult(bool isDone)
{
    if (m_countdownTimer.isActive()) return;

    m_testStatus->setColor(isDone ? Theme::Good : Theme::Danger);
    m_testStatus->setText(isDone ? "Đã chạy" : "Không chạy được");
}

void MacroEditor::hideEvent(QHideEvent *event)
{
    Card::hideEvent(event);
    stopCountdown();
}

QWidget *MacroEditor::createForm()
{
    connect(m_testButton, &Button::clicked, this, &MacroEditor::toggleTest);
    m_testButton->setIconName("play");
    auto *header = new QHBoxLayout;
    header->setSpacing(HeaderGap);
    header->addWidget(m_badge);
    header->addWidget(new TextLabel("Sửa nút", Theme::TextStyle::CardTitle));
    header->addStretch();
    header->addWidget(m_testStatus);
    header->addWidget(m_testButton);

    m_nameField->setMaxLength(MacroKey::MaxNameLength);
    connect(m_nameField, &QLineEdit::textEdited, this, &MacroEditor::changeName);
    QVBoxLayout *nameSection = createFieldLayout();
    nameSection->addLayout(createNameRow(m_nameField->accessibleName(), m_nameCount));
    nameSection->addWidget(m_nameField);

    connect(m_iconPicker, &IconPicker::iconPicked, this, &MacroEditor::applyIcon);
    connect(
        m_iconPicker,
        &IconPicker::moreRequested,
        this,
        [this] { emit iconListRequested(m_key.icon); }
    );
    QVBoxLayout *iconSection = createFieldLayout();
    iconSection->addLayout(createNameRow("Icon"));
    iconSection->addWidget(m_iconPicker);

    m_duplicateButton->setIconName("copy");
    connect(m_duplicateButton, &Button::clicked, this, &MacroEditor::duplicateRequested);
    auto *removeButton = new Button("Xóa nút", Button::Variant::Danger);
    removeButton->setIconName("delete");
    connect(removeButton, &Button::clicked, this, &MacroEditor::removeRequested);
    auto *footer = new QHBoxLayout;
    footer->setSpacing(ButtonGap);
    footer->addWidget(m_duplicateButton);
    footer->addWidget(removeButton);
    footer->addStretch();

    auto *form = new QWidget;
    auto *layout = new QVBoxLayout(form);
    layout->setContentsMargins(CardMargins);
    layout->setSpacing(SectionGap);
    layout->addLayout(header);
    layout->addLayout(nameSection);
    layout->addLayout(iconSection);
    layout->addLayout(createActionSection());
    layout->addStretch();
    layout->addWidget(new Divider(Qt::Horizontal));
    layout->addLayout(footer);
    return form;
}

QVBoxLayout *MacroEditor::createActionSection()
{
    connect(m_typeControl, &SegmentedControl::currentIndexChanged, this, &MacroEditor::changeType);

    // Cùng thứ tự với MacroAction::Type
    m_actionViews->addWidget(createAppFields());
    m_actionViews->addWidget(createShortcutFields());
    m_actionViews->addWidget(createTextFields());
    m_actionViews->addWidget(createCommandFields());

    QVBoxLayout *typeSection = createFieldLayout();
    typeSection->addLayout(createNameRow(m_typeControl->accessibleName()));
    typeSection->addWidget(m_typeControl);

    auto *section = new QVBoxLayout;
    section->setSpacing(SectionGap);
    section->addLayout(typeSection);
    section->addLayout(m_actionViews);
    return section;
}

QWidget *MacroEditor::createAppFields()
{
    auto *chooseButton = new Button("Chọn app");
    connect(chooseButton, &Button::clicked, this, &MacroEditor::chooseApp);
    connect(m_appField, &QLineEdit::textEdited, this, &MacroEditor::changeAction);
    connect(m_argumentsField, &QLineEdit::textEdited, this, &MacroEditor::changeAction);
    m_appField->setPlaceholderText("Đường dẫn app, file hoặc địa chỉ web");
    m_argumentsField->setPlaceholderText("Ví dụ: D:\\projects\\megabox");

    auto *fields = new QWidget;
    QVBoxLayout *layout = createFieldLayout(fields);
    layout->addLayout(createNameRow("App"));
    layout->addLayout(createInputRow(m_appField, chooseButton));
    layout->addSpacing(SectionGap - FieldGap);
    layout->addLayout(createNameRow("Tham số (không bắt buộc)"));
    layout->addWidget(m_argumentsField);
    layout->addStretch();
    return fields;
}

QWidget *MacroEditor::createShortcutFields()
{
    // Nút không lấy focus để ô nhập nhận được phím ngay
    m_recordButton->setFocusPolicy(Qt::TabFocus);
    connect(
        m_recordButton,
        &Button::clicked,
        this,
        [this] { m_shortcutField->setRecording(!m_shortcutField->isRecording()); }
    );
    connect(
        m_shortcutField,
        &ShortcutField::recordingChanged,
        this,
        [this] { m_recordButton->setText(m_shortcutField->isRecording() ? "Hủy" : "Ghi phím"); }
    );
    connect(m_shortcutField, &ShortcutField::shortcutEdited, this, &MacroEditor::changeAction);
    m_shortcutHint->setWordWrap(true);

    auto *fields = new QWidget;
    QVBoxLayout *layout = createFieldLayout(fields);
    layout->addLayout(createNameRow("Phím tắt"));
    layout->addLayout(createInputRow(m_shortcutField, m_recordButton));
    layout->addWidget(m_shortcutHint);
    layout->addStretch();
    return fields;
}

QWidget *MacroEditor::createTextFields()
{
    connect(m_textArea, &TextArea::textChanged, this, &MacroEditor::changeAction);
    m_textArea->setFixedHeight(TextAreaHeight);

    auto *fields = new QWidget;
    QVBoxLayout *layout = createFieldLayout(fields);
    layout->addLayout(createNameRow("Đoạn chữ sẽ gõ"));
    layout->addWidget(m_textArea);
    layout->addStretch();
    return fields;
}

QWidget *MacroEditor::createCommandFields()
{
    connect(m_commandField, &QLineEdit::textEdited, this, &MacroEditor::changeAction);
    connect(m_folderField, &QLineEdit::textEdited, this, &MacroEditor::changeAction);
    m_commandField->setFont(Theme::font(Theme::TextStyle::Code));
    m_folderField->setPlaceholderText("Bỏ trống thì chạy ở thư mục của bạn");

    auto *fields = new QWidget;
    QVBoxLayout *layout = createFieldLayout(fields);
    layout->addLayout(createNameRow("Lệnh", createNote("Chạy bằng PowerShell")));
    layout->addWidget(m_commandField);
    layout->addSpacing(SectionGap - FieldGap);
    layout->addLayout(createNameRow("Thư mục chạy"));
    layout->addWidget(m_folderField);
    layout->addStretch();
    return fields;
}

void MacroEditor::showAction(const MacroAction &action)
{
    using Type = MacroAction::Type;

    const QSignalBlocker typeBlocker(m_typeControl);
    const QSignalBlocker textBlocker(m_textArea);
    const auto valueOf = [&action](Type type) {
        return action.type == type ? action.value : QString();
    };
    m_typeControl->setCurrentIndex(int(action.type));
    m_actionViews->setCurrentIndex(int(action.type));
    m_appField->setText(valueOf(Type::OpenApp));
    m_argumentsField->setText(action.arguments);
    m_shortcutField->setShortcut(valueOf(Type::Shortcut));
    m_textArea->setPlainText(valueOf(Type::Text));
    m_commandField->setText(valueOf(Type::Command));
    m_folderField->setText(action.folder);
    updateShortcutHint();
}

void MacroEditor::changeName(const QString &name)
{
    // Bàn phím có thể gõ dấu thành ký tự riêng, font của box chỉ có chữ đã ghép dấu
    m_key.name = name.normalized(QString::NormalizationForm_C);
    updateNameCount();
    emit keyEdited(m_key);
}

void MacroEditor::changeType(int index)
{
    m_actionViews->setCurrentIndex(index);
    // Icon người dùng đã tự chọn thì giữ nguyên
    if (m_key.icon == MacroIcon::forAction(m_key.action.type))
        changeIcon(MacroIcon::forAction(MacroAction::Type(index)));
    changeAction();
}

void MacroEditor::changeAction()
{
    stopCountdown();
    m_testStatus->clear();
    updateShortcutHint();
    m_key.action = currentAction();
    emit keyEdited(m_key);
}

void MacroEditor::applyIcon(const MacroIcon &icon)
{
    m_key.icon = icon;
    m_badge->setIcon(icon.source());
    emit keyEdited(m_key);
}

void MacroEditor::updateNameCount()
{
    m_nameCount->setText(QString("%1/%2").arg(m_key.name.size()).arg(MacroKey::MaxNameLength));
}

void MacroEditor::updateShortcutHint()
{
    const bool isInvalid = !m_shortcutField->text().isEmpty()
                        && m_shortcutField->shortcut().isEmpty();
    m_shortcutHint->setText(isInvalid ? ShortcutError : ShortcutHint);
    m_shortcutHint->setColor(isInvalid ? Theme::Danger : Theme::TextMuted);
}

void MacroEditor::chooseApp()
{
    const QString folder =
        QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation).value(0);
    const QString path = QFileDialog::getOpenFileName(
        this,
        "Chọn app",
        folder,
        "App (*.exe *.lnk *.bat *.cmd);;Mọi file (*)"
    );
    if (path.isEmpty()) return;

    m_appField->setText(QDir::toNativeSeparators(path));
    changeAction();
}

void MacroEditor::toggleTest()
{
    if (m_countdownTimer.isActive()) {
        stopCountdown();
        m_testStatus->clear();
        return;
    }

    const MacroAction::Type type = currentAction().type;
    const bool needsOtherWindow = type == MacroAction::Type::Shortcut
                               || type == MacroAction::Type::Text;
    if (!needsOtherWindow) {
        runTest();
        return;
    }

    m_secondsLeft = CountdownSeconds;
    m_testStatus->setColor(Theme::TextMuted);
    m_testStatus->setText("Mở cửa sổ cần thử");
    m_testButton->setText(QString("Hủy (%1)").arg(m_secondsLeft));
    m_countdownTimer.start();
}

void MacroEditor::countDown()
{
    --m_secondsLeft;
    if (m_secondsLeft > 0) {
        m_testButton->setText(QString("Hủy (%1)").arg(m_secondsLeft));
        return;
    }
    stopCountdown();
    runTest();
}

void MacroEditor::stopCountdown()
{
    m_countdownTimer.stop();
    m_testButton->setText(TestText);
}

void MacroEditor::runTest()
{
    m_testStatus->setColor(Theme::TextMuted);
    m_testStatus->setText("Đang chạy…");
    emit testRequested(currentAction());
}

MacroAction MacroEditor::currentAction() const
{
    MacroAction action;
    action.type = MacroAction::Type(m_typeControl->currentIndex());
    switch (action.type) {
    case MacroAction::Type::OpenApp:
        action.value = m_appField->text().trimmed();
        action.arguments = m_argumentsField->text().trimmed();
        break;
    case MacroAction::Type::Shortcut:
        action.value = m_shortcutField->shortcut();
        break;
    case MacroAction::Type::Text:
        action.value = m_textArea->toPlainText().normalized(QString::NormalizationForm_C);
        break;
    case MacroAction::Type::Command:
        action.value = m_commandField->text().trimmed();
        action.folder = m_folderField->text().trimmed();
        break;
    }
    return action;
}
