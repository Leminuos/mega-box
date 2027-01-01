#include "NotificationPage.h"

#include <QHBoxLayout>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>

#include <algorithm>

#include "../Theme.h"
#include "../widgets/Button.h"
#include "../widgets/Divider.h"
#include "../widgets/LetterBadge.h"
#include "../widgets/Switch.h"
#include "../widgets/TextLabel.h"
#include "../widgets/TimeField.h"

namespace {

constexpr int ContentWidth = 680;
constexpr int TitleGap = 4;
constexpr int RowHeight = 60;
constexpr int RowGap = 14;
constexpr int SectionGap = 28;
constexpr int TimeGap = 8;
constexpr int FocusSpace = 4;   // Khung cuộn cắt mất viền focus nằm sát mép

QHBoxLayout *createRow(const QString &title, const QString &note, QWidget *control)
{
    auto *texts = new QVBoxLayout;
    texts->setSpacing(0);
    texts->addStretch();
    texts->addWidget(new TextLabel(title, Theme::TextStyle::BodyBold));
    if (!note.isEmpty()) {
        texts->addWidget(new TextLabel(note, Theme::TextStyle::Note, Theme::TextMuted));
    }
    texts->addStretch();

    auto *row = new QHBoxLayout;
    row->setSpacing(RowGap);
    row->addStrut(RowHeight);
    row->addLayout(texts, 1);
    row->addWidget(control);
    return row;
}

bool isSameAppList(
    const QList<NotificationSettings::App> &left,
    const QList<NotificationSettings::App> &right
)
{
    const auto isSame = [](const auto &first, const auto &second) {
        return first.id == second.id && first.name == second.name;
    };
    return std::equal(left.begin(), left.end(), right.begin(), right.end(), isSame);
}

} // namespace

NotificationPage::NotificationPage(QWidget *parent)
    : Page("Thông báo", parent),
      m_accessNotice(createAccessNotice()),
      m_appCount(new TextLabel("", Theme::TextStyle::Note, Theme::TextMuted)),
      m_appLayout(new QVBoxLayout),
      m_quietSwitch(new Switch("Giờ yên lặng")),
      m_quietFromField(new TimeField("Bắt đầu yên lặng")),
      m_quietToField(new TimeField("Hết yên lặng")),
      m_hideSwitch(new Switch("Chỉ hiện tên app, ẩn nội dung")),
      m_testButton(new Button("Gửi thông báo thử"))
{
    auto *scrollArea = new QScrollArea;
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setWidgetResizable(true);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setWidget(createScrollContent());
    scrollArea->widget()->setAutoFillBackground(false);
    scrollArea->viewport()->setAutoFillBackground(false);
    scrollArea->verticalScrollBar()->setAttribute(Qt::WA_OpaquePaintEvent, false);

    contentLayout()->setContentsMargins(HorizontalMargin, ContentGap, 0, 0);
    contentLayout()->addWidget(scrollArea);

    m_accessNotice->hide();
    setConnected(false);
    setSettings({});
    showApps();
}

void NotificationPage::setSettings(const NotificationSettings &settings)
{
    const bool needsNewRows = !isSameAppList(settings.apps, m_settings.apps);
    m_settings = settings;
    if (needsNewRows) showApps();

    for (qsizetype i = 0; i < m_appSwitches.size(); ++i)
        m_appSwitches[i]->setChecked(settings.apps[i].isOn);
    updateAppCount();
    m_quietSwitch->setChecked(settings.isQuietOn);
    m_quietFromField->setTime(settings.quietFrom);
    m_quietToField->setTime(settings.quietTo);
    m_hideSwitch->setChecked(settings.isContentHidden);
}

void NotificationPage::setConnected(bool isConnected)
{
    m_testButton->setEnabled(isConnected);
}

void NotificationPage::setAccessAllowed(bool isAllowed)
{
    m_accessNotice->setVisible(!isAllowed);
}

QWidget *NotificationPage::createScrollContent()
{
    auto *column = new QWidget;
    column->setFixedWidth(ContentWidth);
    auto *columnLayout = new QVBoxLayout(column);
    columnLayout->setContentsMargins(0, 0, 0, 0);
    columnLayout->setSpacing(0);
    columnLayout->addWidget(m_accessNotice);
    addApps(columnLayout);
    columnLayout->addSpacing(SectionGap);
    addQuietHours(columnLayout);
    addContentOptions(columnLayout);

    auto *content = new QWidget;
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(0, 0, FocusSpace, VerticalMargin);
    layout->setSpacing(0);
    layout->addWidget(column);
    layout->addStretch();
    return content;
}

QWidget *NotificationPage::createAccessNotice()
{
    auto *button = new Button("Mở cài đặt Windows");
    connect(button, &Button::clicked, this, &NotificationPage::accessSettingsRequested);

    auto *notice = new QWidget;
    auto *layout = new QVBoxLayout(notice);
    layout->setContentsMargins(0, 0, 0, SectionGap);
    layout->addLayout(createRow(
        "Windows chưa cho app đọc thông báo",
        "Bật quyền truy cập thông báo, box sẽ tự hiện lại",
        button
    ));
    return notice;
}

void NotificationPage::addApps(QVBoxLayout *layout)
{
    auto *header = new QHBoxLayout;
    header->addWidget(new TextLabel("App", Theme::TextStyle::SectionTitle));
    header->addStretch();
    header->addWidget(m_appCount);

    layout->addLayout(header);
    layout->addSpacing(TitleGap);
    layout->addLayout(m_appLayout);
}

void NotificationPage::addQuietHours(QVBoxLayout *layout)
{
    connect(m_quietSwitch, &Switch::clicked, this, &NotificationPage::changeOptions);
    connect(m_quietFromField, &TimeField::timeEdited, this, &NotificationPage::changeQuietTime);
    connect(m_quietToField, &TimeField::timeEdited, this, &NotificationPage::changeQuietTime);

    auto *times = new QWidget;
    auto *timeLayout = new QHBoxLayout(times);
    timeLayout->setContentsMargins(0, 0, 0, 0);
    timeLayout->setSpacing(TimeGap);
    timeLayout->addWidget(m_quietFromField);
    timeLayout->addWidget(new TextLabel("đến", Theme::TextStyle::BodyBold));
    timeLayout->addWidget(m_quietToField);

    layout->addWidget(new TextLabel("Giờ yên lặng", Theme::TextStyle::SectionTitle));
    layout->addSpacing(TitleGap);
    layout->addLayout(createRow(
        "Không hiện thông báo và không kêu",
        "Hết giờ, box hiện các tin còn trong Windows",
        m_quietSwitch
    ));
    layout->addWidget(new Divider(Qt::Horizontal));
    layout->addLayout(createRow("Khung giờ", QString(), times));
    layout->addWidget(new Divider(Qt::Horizontal));
}

void NotificationPage::addContentOptions(QVBoxLayout *layout)
{
    connect(m_hideSwitch, &Switch::clicked, this, &NotificationPage::changeOptions);

    m_testButton->setIconName("nav_notifications");
    connect(m_testButton, &Button::clicked, this, &NotificationPage::testRequested);

    layout->addLayout(
        createRow(m_hideSwitch->accessibleName(), "Hợp khi có người ngồi cạnh", m_hideSwitch)
    );
    layout->addWidget(new Divider(Qt::Horizontal));
    layout->addLayout(createRow("Kiểm tra trên box", QString(), m_testButton));
}

void NotificationPage::showApps()
{
    delete m_appList;
    m_appSwitches.clear();

    m_appList = new QWidget;
    auto *layout = new QVBoxLayout(m_appList);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    for (qsizetype i = 0; i < m_settings.apps.size(); ++i) {
        if (i > 0) layout->addWidget(new Divider(Qt::Horizontal));
        layout->addWidget(createAppRow(i));
    }
    if (m_settings.apps.isEmpty()) {
        const QString hint = "Chưa có app nào. App sẽ hiện ở đây sau khi gửi thông báo đầu tiên.";
        layout->addWidget(new TextLabel(hint, Theme::TextStyle::Body, Theme::TextMuted));
    }
    m_appLayout->addWidget(m_appList);
}

QWidget *NotificationPage::createAppRow(qsizetype index)
{
    const NotificationSettings::App &app = m_settings.apps[index];
    auto *switchButton = new Switch(app.name);
    connect(
        switchButton,
        &Switch::clicked,
        this,
        [this, index](bool isOn) { changeApp(index, isOn); }
    );
    m_appSwitches.append(switchButton);

    auto *row = new QWidget;
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(RowGap);
    layout->addStrut(RowHeight);
    layout->addWidget(new LetterBadge(app.name, NotificationSettings::appColor(app.name)));
    layout->addWidget(new TextLabel(app.name, Theme::TextStyle::BodyBold), 1);
    layout->addWidget(switchButton);
    return row;
}

void NotificationPage::updateAppCount()
{
    const QList<NotificationSettings::App> &apps = m_settings.apps;
    const auto onCount = std::count_if(apps.begin(), apps.end(), [](const auto &app) {
        return app.isOn;
    });
    m_appCount->setText(QString("%1 trên %2 app").arg(onCount).arg(apps.size()));
    m_appCount->setVisible(!apps.isEmpty());
}

void NotificationPage::changeApp(qsizetype index, bool isOn)
{
    m_settings.apps[index].isOn = isOn;
    updateAppCount();
    emit settingsEdited(m_settings);
}

void NotificationPage::changeOptions()
{
    m_settings.isQuietOn = m_quietSwitch->isChecked();
    m_settings.isContentHidden = m_hideSwitch->isChecked();
    emit settingsEdited(m_settings);
}

void NotificationPage::changeQuietTime()
{
    // Hai giờ trùng nhau thì không biết là cả ngày hay không lúc nào, nên trả về giờ cũ
    if (m_quietFromField->time() == m_quietToField->time()) {
        m_quietFromField->setTime(m_settings.quietFrom);
        m_quietToField->setTime(m_settings.quietTo);
        return;
    }
    m_settings.quietFrom = m_quietFromField->time();
    m_settings.quietTo = m_quietToField->time();
    emit settingsEdited(m_settings);
}
