#include "OverviewPage.h"

#include <QHBoxLayout>
#include <QStackedLayout>
#include <QVBoxLayout>

#include "../Theme.h"
#include "../widgets/BoxPreview.h"
#include "../widgets/Button.h"
#include "../widgets/ComboBox.h"
#include "../widgets/ConnectionGuide.h"
#include "../widgets/Divider.h"
#include "../widgets/LinkButton.h"
#include "../widgets/MacroPanel.h"
#include "../widgets/PercentLabel.h"
#include "../widgets/Slider.h"
#include "../widgets/StatusDot.h"
#include "../widgets/TextLabel.h"

namespace {

constexpr int HeaderHeight = 36;
constexpr int HeaderGap = 7;
constexpr int RowHeight = 44;
constexpr int SliderGap = 14;
constexpr int PreviewBarGap = 12;
constexpr int LabelGap = 8;
constexpr int ProfileGap = 14;
constexpr int MacroSectionGap = 36;
constexpr int MacroPanelGap = 14;
constexpr int MacroPanelHeight = 136;

const QString UnknownValue = "–";

// Thứ tự theo BoxScreen, các trang con của Cài đặt không nằm trong danh sách
const QStringList BoxScreens{
    "Trang chính",
    "Theo dõi PC",
    "Macro",
    "Media",
    "Tập trung",
    "Tất cả chế độ",
    "Cài đặt",
    "Thông báo",
    "Âm thanh",
    "Nguồn",
};

struct MacroProfile {
    QString name;
    QList<MacroPanel::Key> keys;
};

// Dữ liệu giả tới khi app lưu được hồ sơ macro
QList<MacroProfile> fakeProfiles()
{
    const QList<MacroPanel::Key> codeKeys{
        {"Mở dự án", "macro_folder"},
        {"Terminal", "macro_terminal"},
        {"Build", "macro_build"},
        {"Git pull", "macro_git"},
        {"Chữ ký", "macro_text"},
    };
    const QList<MacroPanel::Key> meetingKeys{
        {"Tắt mic", "macro_mic_off"},
        {"Camera", "macro_camera"},
        {"Chat", "macro_chat"},
        {"Ghi hình", "macro_record"},
        {"Rời họp", "macro_leave"},
    };
    const QList<MacroPanel::Key> defaultKeys{
        {"Chụp hình", "macro_screenshot"},
        {"Khóa PC", "macro_lock"},
        {"Trình duyệt", "macro_browser"},
        {"Thư mục", "macro_folder"},
        {"Phát nhạc", "macro_play"},
    };
    return {
        {"Tự động (VS Code)", codeKeys},
        {"VS Code", codeKeys},
        {"Họp online", meetingKeys},
        {"Mặc định", defaultKeys},
    };
}

QStringList profileNames()
{
    QStringList names;
    for (const MacroProfile &profile : fakeProfiles())
        names << profile.name;
    return names;
}

QHBoxLayout *createRow(const QString &name)
{
    auto *row = new QHBoxLayout;
    row->setSpacing(0);
    row->addStrut(RowHeight);
    row->addWidget(new TextLabel(name, Theme::TextStyle::Body, Theme::TextMuted));
    row->addStretch();
    return row;
}

TextLabel *createValueLabel()
{
    return new TextLabel(UnknownValue, Theme::TextStyle::BodyBold);
}

QString uptimeText(qint64 seconds)
{
    if (seconds < 0) return UnknownValue;

    const qint64 minutes = seconds / 60;
    const qint64 hours = minutes / 60;
    const qint64 days = hours / 24;
    if (minutes == 0) return "Dưới 1 phút";
    if (hours == 0) return QString("%1 phút").arg(minutes);
    if (days == 0) return QString("%1 giờ %2 phút").arg(hours).arg(minutes % 60);
    return QString("%1 ngày %2 giờ").arg(days).arg(hours % 24);
}

QHBoxLayout *createInfoRow(const QString &name, TextLabel *value)
{
    QHBoxLayout *row = createRow(name);
    row->addWidget(value);
    return row;
}

QHBoxLayout *createSliderRow(Slider *slider)
{
    QHBoxLayout *row = createRow(slider->accessibleName());
    row->addWidget(slider);
    row->addSpacing(SliderGap);
    row->addWidget(new PercentLabel(slider));
    return row;
}

} // namespace

OverviewPage::OverviewPage(QWidget *parent)
    : Page("Tổng quan", parent),
      m_views(new QStackedLayout),
      m_guide(new ConnectionGuide),
      m_dashboard(nullptr),
      m_pauseButton(new Button({})),
      m_preview(new BoxPreview),
      m_screenBox(new ComboBox("Chuyển box sang", BoxScreens)),
      m_connectionValue(createValueLabel()),
      m_firmwareValue(createValueLabel()),
      m_uptimeValue(createValueLabel()),
      m_brightnessSlider(new Slider("Độ sáng")),
      m_volumeSlider(new Slider("Âm lượng loa")),
      m_macroPanel(new MacroPanel)
{
    addHeaderWidget(m_pauseButton);
    connect(
        m_pauseButton,
        &Button::clicked,
        this,
        [this] { emit pauseRequested(!m_isPaused); }
    );
    setPaused(false);

    m_guide->setContentsMargins(HorizontalMargin, ContentGap, HorizontalMargin, VerticalMargin);
    connect(m_guide, &ConnectionGuide::retryRequested, this, &OverviewPage::retryRequested);
    connect(
        m_guide,
        &ConnectionGuide::diagnosticsRequested,
        this,
        &OverviewPage::diagnosticsRequested
    );

    m_dashboard = createDashboard();
    m_views->addWidget(m_guide);
    m_views->addWidget(m_dashboard);

    // Từng phần tự chừa lề để viền focus không bị cắt
    contentLayout()->setContentsMargins(0, 0, 0, 0);
    contentLayout()->addLayout(m_views);
    showProfile(0);
    setConnection(Device::State::Disconnected, {});
}

void OverviewPage::setConnection(Device::State state, const QString &portName)
{
    // Giữ nội dung cũ trong lúc chờ box trả lời để trang không nhấp nháy
    if (state == Device::State::Connecting) return;

    const bool isConnected = state == Device::State::Connected;
    if (!isConnected) m_guide->setConnection(state, portName);
    m_connectionValue->setText("USB, cổng " + portName);
    m_pauseButton->setVisible(isConnected);
    m_views->setCurrentWidget(isConnected ? m_dashboard : m_guide);
}

void OverviewPage::setInfo(const Device::Info &info)
{
    m_firmwareValue->setText(info.firmware.isEmpty() ? UnknownValue : info.firmware);
}

void OverviewPage::setUptime(qint64 seconds)
{
    m_uptimeValue->setText(uptimeText(seconds));
}

void OverviewPage::setSettings(const BoxSettings &settings)
{
    m_settings = settings;
    m_brightnessSlider->showValue(settings.brightness);
    m_volumeSlider->showValue(settings.speakerVolume);
}

void OverviewPage::setScreen(BoxScreen screen)
{
    const bool isSettingsGroup = int(screen) >= BoxScreens.size();
    m_screenBox->setCurrentIndex(int(isSettingsGroup ? BoxScreen::Settings : screen));
}

void OverviewPage::setScreenImage(const QImage &image)
{
    m_preview->setImage(image);
}

void OverviewPage::setPaused(bool isPaused)
{
    m_isPaused = isPaused;
    m_pauseButton->setText(isPaused ? "Tiếp tục gửi dữ liệu" : "Tạm dừng gửi dữ liệu");
    m_pauseButton->setIconName(isPaused ? "play" : "pause");
}

QWidget *OverviewPage::createDashboard()
{
    auto *boxLayout = new QHBoxLayout;
    boxLayout->setSpacing(0);
    boxLayout->addLayout(createPreviewSection());
    boxLayout->addStretch(1);
    boxLayout->addLayout(createDeviceSection());

    auto *dashboard = new QWidget;
    auto *layout = new QVBoxLayout(dashboard);
    layout->setContentsMargins(HorizontalMargin, ContentGap, HorizontalMargin, VerticalMargin);
    layout->setSpacing(0);
    layout->addLayout(boxLayout);
    layout->addSpacing(MacroSectionGap);
    layout->addLayout(createMacroSection());
    layout->addStretch();
    return dashboard;
}

void OverviewPage::showEvent(QShowEvent *event)
{
    Page::showEvent(event);
    emit visibilityChanged(true);
}

void OverviewPage::hideEvent(QHideEvent *event)
{
    Page::hideEvent(event);
    emit visibilityChanged(false);
}

void OverviewPage::showProfile(int index)
{
    m_macroPanel->setKeys(fakeProfiles().at(index).keys);
}

QVBoxLayout *OverviewPage::createPreviewSection()
{
    connect(
        m_screenBox,
        &ComboBox::activated,
        this,
        [this](int index) { emit screenRequested(BoxScreen(index)); }
    );

    auto *bar = new QHBoxLayout;
    bar->setSpacing(LabelGap);
    bar->addWidget(new StatusDot(Theme::Good));
    bar->addWidget(new TextLabel("Trực tiếp", Theme::TextStyle::BodyBold));
    bar->addStretch();
    bar->addWidget(new TextLabel("Chuyển box sang", Theme::TextStyle::Body, Theme::TextMuted));
    bar->addWidget(m_screenBox);

    auto *section = new QVBoxLayout;
    section->setSpacing(PreviewBarGap);
    section->addWidget(m_preview);
    section->addLayout(bar);
    section->addStretch();
    return section;
}

void OverviewPage::changeBrightness(int percent)
{
    m_settings.brightness = percent;
    emit settingsEdited(m_settings);
}

void OverviewPage::changeVolume(int percent)
{
    m_settings.speakerVolume = percent;
    m_settings.isMuted = false;
    emit settingsEdited(m_settings);
}

QVBoxLayout *OverviewPage::createDeviceSection()
{
    connect(m_brightnessSlider, &Slider::valueEdited, this, &OverviewPage::changeBrightness);
    connect(m_volumeSlider, &Slider::valueEdited, this, &OverviewPage::changeVolume);

    auto *header = new QHBoxLayout;
    header->addStrut(HeaderHeight);
    header->addWidget(new TextLabel("Mega Box", Theme::TextStyle::SectionTitle));
    header->addStretch();

    auto *protocolValue = createValueLabel();
    protocolValue->setText(QString("v%1").arg(ProtocolVersion));

    const QList<QHBoxLayout *> rows{
        createInfoRow("Kết nối", m_connectionValue),
        createInfoRow("Firmware", m_firmwareValue),
        createInfoRow("Giao thức", protocolValue),
        createInfoRow("Đã chạy", m_uptimeValue),
        createSliderRow(m_brightnessSlider),
        createSliderRow(m_volumeSlider),
    };

    auto *section = new QVBoxLayout;
    section->setSpacing(0);
    section->addStrut(m_preview->width());
    section->addLayout(header);
    section->addSpacing(HeaderGap);
    for (QHBoxLayout *row : rows) {
        if (row != rows.first()) section->addWidget(new Divider(Qt::Horizontal));
        section->addLayout(row);
    }
    section->addStretch();
    return section;
}

QVBoxLayout *OverviewPage::createMacroSection()
{
    auto *profileBox = new ComboBox("Hồ sơ macro", profileNames());
    connect(profileBox, &ComboBox::currentIndexChanged, this, &OverviewPage::showProfile);

    auto *editButton = new LinkButton("Sửa nút");
    connect(editButton, &LinkButton::clicked, this, &OverviewPage::macroEditRequested);
    connect(m_macroPanel, &MacroPanel::editRequested, this, &OverviewPage::macroEditRequested);

    auto *header = new QHBoxLayout;
    header->setSpacing(ProfileGap);
    header->addWidget(new TextLabel("Hồ sơ macro", Theme::TextStyle::SectionTitle));
    header->addWidget(profileBox);
    header->addStretch();
    header->addWidget(editButton);

    auto *section = new QVBoxLayout;
    m_macroPanel->setFixedHeight(MacroPanelHeight);

    section->setSpacing(MacroPanelGap);
    section->addLayout(header);
    section->addWidget(m_macroPanel);
    return section;
}
