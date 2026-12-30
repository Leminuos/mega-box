#include "SettingsPage.h"

#include <QButtonGroup>
#include <QClipboard>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QStackedLayout>
#include <QVBoxLayout>

#include <algorithm>
#include <array>

#include "../Theme.h"
#include "../widgets/Button.h"
#include "../widgets/ComboBox.h"
#include "../widgets/Divider.h"
#include "../widgets/IconLabel.h"
#include "../widgets/LogView.h"
#include "../widgets/NavButton.h"
#include "../widgets/PercentLabel.h"
#include "../widgets/SegmentedControl.h"
#include "../widgets/Slider.h"
#include "../widgets/StatusDot.h"
#include "../widgets/Switch.h"
#include "../widgets/TextLabel.h"

namespace {

constexpr int MenuWidth = 196;
constexpr int MenuItemGap = 2;
constexpr int MenuGroupGap = 15;
constexpr int FocusSpace = 4;
constexpr int MenuGap = 48 - FocusSpace;
constexpr int SectionTop = 10;
constexpr int SectionMaxWidth = 680;
constexpr int SectionTitleGap = 8;

constexpr int RowHeight = 64;
constexpr int ControlGap = 14;
constexpr int DimBoxWidth = 150;
constexpr int NewVersionTop = 14;
constexpr int NewsBottom = 16;
constexpr int NewsItemGap = 4;
constexpr int BulletGap = 10;
constexpr int LogBarTop = 14;
constexpr int LogButtonGap = 8;

// Thời gian ứng với từng lựa chọn giảm sáng, lựa chọn cuối là không giảm
constexpr std::array DimSeconds{15, 30, 60, 300};
const QStringList DimOptions{
    "Sau 15 giây",
    "Sau 30 giây",
    "Sau 1 phút",
    "Sau 5 phút",
    "Không giảm",
};

int dimOptionOf(const BoxSettings &settings)
{
    if (!settings.isAutoDimOn) return int(DimSeconds.size());
    const auto found = std::find(DimSeconds.begin(), DimSeconds.end(), settings.dimAfterSeconds);
    return found == DimSeconds.end() ? -1 : int(found - DimSeconds.begin());
}

QHBoxLayout *createRow(
    const QString &title,
    TextLabel *note,
    const QList<QWidget *> &controls
)
{
    auto *texts = new QVBoxLayout;
    texts->setSpacing(0);
    texts->addStretch();
    texts->addWidget(new TextLabel(title, Theme::TextStyle::BodyBold));
    if (note) texts->addWidget(note);
    texts->addStretch();

    auto *row = new QHBoxLayout;
    row->setSpacing(ControlGap);
    row->addStrut(RowHeight);
    row->addLayout(texts, 1);
    for (QWidget *control : controls)
        row->addWidget(control);
    return row;
}

QHBoxLayout *createRow(
    const QString &title,
    const QString &note,
    const QList<QWidget *> &controls
)
{
    TextLabel *noteLabel = nullptr;
    if (!note.isEmpty()) {
        noteLabel = new TextLabel(note, Theme::TextStyle::Note, Theme::TextMuted);
    }
    return createRow(title, noteLabel, controls);
}

QHBoxLayout *createSliderRow(Slider *slider, TextLabel *note = nullptr)
{
    return createRow(slider->accessibleName(), note, {slider, new PercentLabel(slider)});
}

QHBoxLayout *createSwitchRow(const QString &title, const QString &note, bool isOn)
{
    auto *switchButton = new Switch(title);
    switchButton->setChecked(isOn);
    return createRow(title, note, {switchButton});
}

Button *createIconButton(
    const QString &icon,
    const QString &text,
    Button::Variant variant = Button::Variant::Secondary
)
{
    auto *button = new Button(text, variant);
    button->setIconName(icon);
    return button;
}

QVBoxLayout *stackRows(const QList<QLayout *> &rows)
{
    auto *layout = new QVBoxLayout;
    layout->setSpacing(0);
    for (QLayout *row : rows) {
        if (row != rows.first()) layout->addWidget(new Divider(Qt::Horizontal));
        layout->addLayout(row);
    }
    layout->addStretch(1);
    return layout;
}

QHBoxLayout *createNewsItem(const QString &text)
{
    auto *item = new QHBoxLayout;
    item->setSpacing(BulletGap);
    item->addWidget(new StatusDot(Theme::ControlBorder));
    item->addWidget(new TextLabel(text, Theme::TextStyle::Note, Theme::TextMuted), 1);
    return item;
}

QLayout *createNewVersionBlock()
{
    auto *title = new TextLabel("Bản mới 1.1.0", Theme::TextStyle::BodyBold);
    auto *updateButton = createIconButton("download", "Cập nhật box", Button::Variant::Primary);

    auto *header = new QHBoxLayout;
    header->addWidget(title);
    header->addStretch();
    header->addWidget(updateButton);

    auto *block = new QVBoxLayout;
    block->setContentsMargins(0, NewVersionTop, 0, NewsBottom);
    block->setSpacing(NewsItemGap);
    block->addLayout(header);
    block->addWidget(new TextLabel("Có gì mới", Theme::TextStyle::Note));
    block->addLayout(createNewsItem("Thêm bộ trộn âm thanh 5 kênh"));
    block->addLayout(createNewsItem("Kết nối lại nhanh hơn sau khi rút cáp"));
    return block;
}

QLayout *createFirmwareContent()
{
    auto *version = new TextLabel("1.0.2", Theme::TextStyle::BodyBold);
    auto *restartButton = new Button("Khởi động lại");
    auto *resetButton = new Button("Đặt lại", Button::Variant::Danger);

    return stackRows({
        createRow("Phiên bản", QString(), {version}),
        createNewVersionBlock(),
        createRow("Khởi động lại box", QString(), {restartButton}),
        createRow("Đặt lại từ đầu", "Xóa mọi cài đặt trên box", {resetButton}),
    });
}

QLayout *createAppContent()
{
    const QString version = QString("Phiên bản %1").arg(APP_VERSION);
    const QString libraries = "Qt, Manrope, JetBrains Mono, Lucide";
    auto *languages = new SegmentedControl("Ngôn ngữ", {"Tiếng Việt", "English"});
    auto *appearances = new SegmentedControl("Giao diện", {"Sáng", "Tối", "Theo Windows"});

    return stackRows({
        createRow("Ngôn ngữ", QString(), {languages}),
        createRow("Giao diện", QString(), {appearances}),
        createSwitchRow("Tự chạy khi bật máy", "Mở thẳng xuống khay hệ thống", true),
        createSwitchRow("Bấm nút đóng thì thu về khay", QString(), true),
        createRow(version, QString(), {new Button("Kiểm tra cập nhật")}),
        createRow("Giấy phép mã nguồn mở", libraries, {new Button("Xem")}),
    });
}

QLayout *createBackupContent()
{
    auto *exportButton = createIconButton("upload", "Xuất file");
    auto *importButton = createIconButton("download", "Chọn file");

    return stackRows({
        createRow("Xuất cấu hình", "Macro, bố cục, danh sách app", {exportButton}),
        createRow("Nhập cấu hình", "App hỏi lại trước khi ghi đè", {importButton}),
    });
}

} // namespace

SettingsPage::SettingsPage(QWidget *parent)
    : Page("Cài đặt", parent),
      m_group(new QButtonGroup(this)),
      m_menuLayout(new QVBoxLayout),
      m_sections(new QStackedLayout),
      m_savedLabel(new IconLabel("status_connected", "Đã lưu lên box", Theme::Good)),
      m_brightnessSlider(new Slider("Độ sáng")),
      m_dimBox(new ComboBox("Tự giảm sáng khi không dùng", DimOptions)),
      m_volumeSlider(new Slider("Âm lượng loa")),
      m_mutedNote(new TextLabel(
          "Box đang tắt tiếng",
          Theme::TextStyle::Note,
          Theme::TextMuted
      )),
      m_startupSwitch(new Switch("Âm thanh khởi động")),
      m_touchSwitch(new Switch("Âm khi chạm")),
      m_usbNote(new TextLabel({}, Theme::TextStyle::Note, Theme::TextMuted)),
      m_usbState(new TextLabel({}, Theme::TextStyle::BodyBold)),
      m_logView(new LogView),
      m_pingButton(new Button("Gửi Ping"))
{
    addHeaderWidget(m_savedLabel);

    m_menuLayout->setContentsMargins(0, FocusSpace, 0, VerticalMargin);
    m_menuLayout->setSpacing(MenuItemGap);

    auto *columns = new QHBoxLayout;
    columns->setSpacing(MenuGap);
    columns->addLayout(m_menuLayout);
    columns->addLayout(m_sections, 1);

    // Từng mục tự chừa lề phải và dưới để viền focus không bị cắt
    contentLayout()->setContentsMargins(HorizontalMargin, ContentGap, 0, 0);
    contentLayout()->addLayout(columns);

    connect(m_group, &QButtonGroup::idClicked, m_sections, &QStackedLayout::setCurrentIndex);
    connect(m_group, &QButtonGroup::idClicked, this, &SettingsPage::updateSavedLabel);
    addSections();
    setSettings(std::nullopt, false);
    setConnection(Device::State::Disconnected, {});
}

void SettingsPage::showSection(Section section)
{
    m_group->button(int(section))->click();
}

void SettingsPage::setConnection(Device::State state, const QString &portName)
{
    m_pingButton->setEnabled(state == Device::State::Connected);
    m_usbNote->setText(portName.isEmpty() ? "Chưa thấy box" : "Cổng " + portName);

    switch (state) {
    case Device::State::Disconnected:
        m_usbState->setText("Chưa kết nối");
        m_usbState->setColor(Theme::TextMuted);
        break;
    case Device::State::Connecting:
        m_usbState->setText("Đang kết nối");
        m_usbState->setColor(Theme::Warning);
        break;
    case Device::State::Connected:
        m_usbState->setText("Đang dùng");
        m_usbState->setColor(Theme::Good);
        break;
    case Device::State::PortBusy:
        m_usbState->setText("Cổng đang bận");
        m_usbState->setColor(Theme::Danger);
        break;
    case Device::State::Incompatible:
        m_usbState->setText("Khác phiên bản");
        m_usbState->setColor(Theme::Danger);
        break;
    }
}

void SettingsPage::setSettings(const std::optional<BoxSettings> &settings, bool isSaved)
{
    m_displaySection->setEnabled(settings.has_value());
    m_soundSection->setEnabled(settings.has_value());
    m_isSaved = isSaved;
    updateSavedLabel();

    // Mất kết nối thì giữ giá trị cũ, chỉ làm mờ
    if (settings) m_settings = *settings;
    m_brightnessSlider->showValue(m_settings.brightness);
    m_dimBox->setCurrentIndex(dimOptionOf(m_settings));
    m_volumeSlider->showValue(m_settings.speakerVolume);
    m_mutedNote->setVisible(m_settings.isMuted);
    m_startupSwitch->setChecked(m_settings.isStartupSoundOn);
    m_touchSwitch->setChecked(m_settings.isTouchSoundOn);
}

void SettingsPage::appendLog(const QString &line)
{
    m_logView->appendPlainText(line);
}

QLayout *SettingsPage::createDisplayContent()
{
    m_dimBox->setFixedWidth(DimBoxWidth);
    connect(m_brightnessSlider, &Slider::valueEdited, this, &SettingsPage::changeBrightness);
    connect(m_dimBox, &ComboBox::activated, this, &SettingsPage::changeDimming);

    return stackRows({
        createSliderRow(m_brightnessSlider),
        createRow(m_dimBox->accessibleName(), QString(), {m_dimBox}),
    });
}

QLayout *SettingsPage::createSoundContent()
{
    connect(m_volumeSlider, &Slider::valueEdited, this, &SettingsPage::changeVolume);
    connect(m_startupSwitch, &Switch::clicked, this, &SettingsPage::changeStartupSound);
    connect(m_touchSwitch, &Switch::clicked, this, &SettingsPage::changeTouchSound);

    return stackRows({
        createSliderRow(m_volumeSlider, m_mutedNote),
        createRow(m_startupSwitch->accessibleName(), QString(), {m_startupSwitch}),
        createRow(m_touchSwitch->accessibleName(), QString(), {m_touchSwitch}),
    });
}

QLayout *SettingsPage::createConnectionContent()
{
    return stackRows({createRow("USB", m_usbNote, {m_usbState})});
}

QLayout *SettingsPage::createDiagnosticsContent()
{
    connect(m_pingButton, &Button::clicked, this, &SettingsPage::pingRequested);

    auto *copyButton = createIconButton("copy", "Chép log");
    connect(copyButton, &Button::clicked, this, &SettingsPage::copyLog);

    auto *clearButton = createIconButton("delete", "Xóa log");
    connect(clearButton, &Button::clicked, m_logView, &LogView::clear);

    auto *bar = new QHBoxLayout;
    bar->setSpacing(LogButtonGap);
    bar->addWidget(m_pingButton);
    bar->addWidget(copyButton);
    bar->addStretch();
    bar->addWidget(clearButton);

    auto *layout = new QVBoxLayout;
    layout->setSpacing(LogBarTop);
    layout->addWidget(m_logView, 1);
    layout->addLayout(bar);
    return layout;
}

void SettingsPage::copyLog()
{
    QGuiApplication::clipboard()->setText(m_logView->toPlainText());
}

void SettingsPage::changeBrightness(int percent)
{
    m_settings.brightness = percent;
    emit settingsEdited(m_settings);
}

void SettingsPage::changeDimming(int option)
{
    m_settings.isAutoDimOn = option < int(DimSeconds.size());
    if (m_settings.isAutoDimOn) m_settings.dimAfterSeconds = DimSeconds[option];
    emit settingsEdited(m_settings);
}

void SettingsPage::changeVolume(int percent)
{
    m_settings.speakerVolume = percent;
    m_settings.isMuted = false;
    emit settingsEdited(m_settings);
}

void SettingsPage::changeStartupSound(bool isOn)
{
    m_settings.isStartupSoundOn = isOn;
    emit settingsEdited(m_settings);
}

void SettingsPage::changeTouchSound(bool isOn)
{
    m_settings.isTouchSoundOn = isOn;
    emit settingsEdited(m_settings);
}

void SettingsPage::updateSavedLabel()
{
    const Section section = Section(m_group->checkedId());
    const bool isBoxSection = section == Section::Display || section == Section::Sound;
    m_savedLabel->setVisible(m_isSaved && isBoxSection);
}

void SettingsPage::addSections()
{
    m_displaySection = addSection(
        Section::Display,
        "settings_display",
        "Màn hình box",
        createDisplayContent()
    );
    m_soundSection = addSection(
        Section::Sound,
        "settings_sound",
        "Âm thanh box",
        createSoundContent()
    );
    addSection(Section::Connection, "settings_connection", "Kết nối", createConnectionContent());
    addSection(Section::Firmware, "download", "Firmware", createFirmwareContent());
    m_menuLayout->addSpacing(MenuGroupGap);
    addSection(Section::App, "nav_macro", "App", createAppContent());
    addSection(Section::Backup, "copy", "Sao lưu", createBackupContent());

    QWidget *diagnostics = addSection(
        Section::Diagnostics,
        "macro_terminal",
        "Chẩn đoán",
        createDiagnosticsContent()
    );
    diagnostics->setMaximumWidth(QWIDGETSIZE_MAX);
    m_menuLayout->addStretch();

    auto *firmwareButton = static_cast<NavButton *>(m_group->button(int(Section::Firmware)));
    firmwareButton->setNotice("Có bản mới");
}

QWidget *SettingsPage::addSection(
    Section section,
    const QString &icon,
    const QString &title,
    QLayout *content
)
{
    auto *button = new NavButton(icon, title);
    button->setFixedWidth(MenuWidth);
    button->setChecked(m_sections->isEmpty());
    m_group->addButton(button, int(section));
    m_menuLayout->addWidget(button);

    auto *widget = new QWidget;
    widget->setMaximumWidth(FocusSpace + SectionMaxWidth + HorizontalMargin);
    m_sections->addWidget(widget);

    auto *layout = new QVBoxLayout(widget);
    layout->setContentsMargins(FocusSpace, SectionTop, HorizontalMargin, VerticalMargin);
    layout->setSpacing(SectionTitleGap);
    layout->addWidget(new TextLabel(title, Theme::TextStyle::GroupTitle));
    layout->addLayout(content, 1);
    return widget;
}
