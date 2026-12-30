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

constexpr qreal FullPreviewScale = 1.5;
constexpr qreal CompactPreviewScale = 1;
constexpr int FullPreviewMinHeight = 690;
constexpr int ColumnGap = 40;
constexpr int HeaderHeight = 36;
constexpr int HeaderGap = 4;
constexpr int RowHeight = 62;
constexpr int MinRowHeight = 40;
constexpr int SliderGap = 14;
constexpr int PreviewBarGap = 12;
constexpr int LabelGap = 8;
constexpr int ProfileGap = 14;
constexpr int MacroPanelGap = 10;

const QStringList BoxScreens{"Trang chính", "Theo dõi PC", "Macro", "Media"};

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

// Khi cửa sổ thiếu chỗ, dòng co lại còn MinRowHeight
QHBoxLayout *createRow(const QString &name)
{
    auto *row = new QHBoxLayout;
    row->setSpacing(0);
    row->addStrut(MinRowHeight);
    row->addWidget(new TextLabel(name, Theme::TextStyle::Body, Theme::TextMuted));
    row->addItem(new QSpacerItem(0, RowHeight, QSizePolicy::Expanding, QSizePolicy::Maximum));
    return row;
}

QHBoxLayout *createInfoRow(const QString &name, const QString &value)
{
    QHBoxLayout *row = createRow(name);
    row->addWidget(new TextLabel(value, Theme::TextStyle::BodyBold));
    return row;
}

QHBoxLayout *createSliderRow(const QString &name, int percent)
{
    auto *slider = new Slider(name);
    slider->setValue(percent);

    QHBoxLayout *row = createRow(name);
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
      m_pauseButton(new Button("Tạm dừng gửi dữ liệu")),
      m_preview(new BoxPreview),
      m_macroPanel(new MacroPanel)
{
    m_pauseButton->setIconName("pause");
    addHeaderWidget(m_pauseButton);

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
    m_pauseButton->setVisible(isConnected);
    m_views->setCurrentWidget(isConnected ? m_dashboard : m_guide);
}

QWidget *OverviewPage::createDashboard()
{
    auto *boxLayout = new QHBoxLayout;
    boxLayout->setSpacing(ColumnGap);
    boxLayout->addLayout(createPreviewSection());
    boxLayout->addLayout(createDeviceSection(), 1);

    auto *dashboard = new QWidget;
    auto *layout = new QVBoxLayout(dashboard);
    layout->setContentsMargins(HorizontalMargin, ContentGap, HorizontalMargin, VerticalMargin);
    layout->setSpacing(0);
    layout->addLayout(boxLayout);
    layout->addSpacing(ContentGap);
    layout->addLayout(createMacroSection(), 1);
    return dashboard;
}

void OverviewPage::resizeEvent(QResizeEvent *event)
{
    Page::resizeEvent(event);
    const bool isTall = height() >= FullPreviewMinHeight;
    const qreal scale = isTall ? FullPreviewScale : CompactPreviewScale;
    m_preview->setScale(scale);
    m_guide->setPreviewScale(scale);
}

void OverviewPage::showProfile(int index)
{
    m_macroPanel->setKeys(fakeProfiles().at(index).keys);
}

QVBoxLayout *OverviewPage::createPreviewSection()
{
    auto *bar = new QHBoxLayout;
    bar->setSpacing(LabelGap);
    bar->addWidget(new StatusDot(Theme::Good));
    bar->addWidget(new TextLabel("Trực tiếp", Theme::TextStyle::BodyBold));
    bar->addStretch();
    bar->addWidget(new TextLabel("Chuyển box sang", Theme::TextStyle::Body, Theme::TextMuted));
    bar->addWidget(new ComboBox("Chuyển box sang", BoxScreens));

    auto *section = new QVBoxLayout;
    section->setSpacing(PreviewBarGap);
    section->addWidget(m_preview);
    section->addLayout(bar);
    section->addStretch();
    return section;
}

QVBoxLayout *OverviewPage::createDeviceSection()
{
    auto *updateButton = new Button("Cập nhật lên 1.1.0", Button::Variant::Primary);
    connect(updateButton, &Button::clicked, this, &OverviewPage::firmwareUpdateRequested);

    auto *header = new QHBoxLayout;
    header->addStrut(HeaderHeight);
    header->addWidget(new TextLabel("Mega Box", Theme::TextStyle::SectionTitle));
    header->addStretch();
    header->addWidget(updateButton);

    const QList<QHBoxLayout *> rows{
        createInfoRow("Kết nối", "USB, cổng COM5"),
        createInfoRow("Firmware", "1.0.2"),
        createInfoRow("Giao thức", "v1"),
        createInfoRow("Đã chạy", "3 giờ 12 phút"),
        createSliderRow("Độ sáng", 70),
        createSliderRow("Âm lượng loa", 40),
    };

    auto *section = new QVBoxLayout;
    section->setSpacing(0);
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
    section->setSpacing(MacroPanelGap);
    section->addLayout(header);
    section->addWidget(m_macroPanel, 1);
    return section;
}
