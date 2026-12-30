#include "ConnectionGuide.h"

#include <QHBoxLayout>
#include <QPainter>
#include <QStackedLayout>
#include <QVBoxLayout>

#include "../Theme.h"
#include "BoxPreview.h"
#include "Button.h"
#include "StatusLabel.h"
#include "TextLabel.h"

namespace {

constexpr int ColumnGap = 32;
constexpr int BlockGap = 20;
constexpr int StepBadgeSize = 28;
constexpr int StepBadgeGap = 14;
constexpr int StepTextGap = 2;
constexpr int ButtonHeight = 40;
constexpr int ButtonGap = 10;
constexpr int ShadowSpace = 6;

class StepBadge : public QWidget
{
public:
    explicit StepBadge(int number) : m_number(number)
    {
        QFont badgeFont = Theme::font(Theme::TextStyle::Body);
        badgeFont.setWeight(QFont::ExtraBold);
        setFont(badgeFont);
        setFixedSize(StepBadgeSize, StepBadgeSize);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(Theme::AccentSoft);
        painter.drawEllipse(rect());
        painter.setPen(Theme::AccentText);
        painter.drawText(rect(), Qt::AlignCenter, QString::number(m_number));
    }

private:
    int m_number;
};

TextLabel *createWrappedLabel(
    const QString &text,
    Theme::TextStyle style,
    const QColor &color = Theme::Text
)
{
    auto *label = new TextLabel(text, style, color);
    label->setWordWrap(true);
    return label;
}

QHBoxLayout *createStep(int number, const QString &title, const QString &note)
{
    auto *texts = new QVBoxLayout;
    texts->setSpacing(StepTextGap);
    texts->addWidget(createWrappedLabel(title, Theme::TextStyle::BodyBold));
    texts->addWidget(createWrappedLabel(note, Theme::TextStyle::Body, Theme::TextMuted));

    auto *step = new QHBoxLayout;
    step->setSpacing(StepBadgeGap);
    step->addWidget(new StepBadge(number), 0, Qt::AlignTop);
    step->addLayout(texts, 1);
    return step;
}

Button *createButton(const QString &text, Button::Variant variant)
{
    auto *button = new Button(text, variant);
    button->setFixedHeight(ButtonHeight);
    return button;
}

// Chừa chỗ để viền focus và bóng của nút không bị cắt
QVBoxLayout *createSectionLayout(QWidget *section)
{
    auto *layout = new QVBoxLayout(section);
    layout->setContentsMargins(ShadowSpace, ShadowSpace, ShadowSpace, ShadowSpace);
    layout->setSpacing(BlockGap);
    layout->addStretch();
    return layout;
}

} // namespace

ConnectionGuide::ConnectionGuide(QWidget *parent)
    : QWidget(parent),
      m_preview(new BoxPreview),
      m_errorLabel(new StatusLabel(StatusLabel::State::Error)),
      m_errorTitle(createWrappedLabel({}, Theme::TextStyle::Headline)),
      m_errorHelp(createWrappedLabel({}, Theme::TextStyle::Body)),
      m_sections(new QStackedLayout)
{
    m_sections->addWidget(createStepsSection());
    m_sections->addWidget(createErrorSection());

    auto *columns = new QHBoxLayout;
    columns->setSpacing(ColumnGap - ShadowSpace);
    columns->addWidget(m_preview);
    columns->addLayout(m_sections, 1);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(columns);
    layout->addStretch(1);
    showSteps();
}

void ConnectionGuide::setConnection(Device::State state, const QString &portName)
{
    switch (state) {
    case Device::State::Disconnected:
        showSteps();
        break;
    case Device::State::PortBusy:
        showError(
            QString("Không mở được cổng %1").arg(portName),
            "Một app khác đang dùng cổng của box",
            "Thường là màn hình Serial Monitor của ESP-IDF hoặc Arduino. "
            "Đóng app đó rồi bấm Thử lại.",
            QString("%1 đang bận").arg(portName)
        );
        break;
    case Device::State::Incompatible:
        showError(
            "Khác phiên bản giao thức",
            "App và box khác phiên bản",
            "Hãy cập nhật bên cũ hơn rồi bấm Thử lại.",
            "App và box khác phiên bản"
        );
        break;
    case Device::State::Connecting:
    case Device::State::Connected:
        break;
    }
}

void ConnectionGuide::setPreviewScale(qreal scale)
{
    m_preview->setScale(scale);
}

QWidget *ConnectionGuide::createStepsSection()
{
    auto *searchButton = createButton("Tìm lại", Button::Variant::Primary);
    connect(searchButton, &Button::clicked, this, &ConnectionGuide::retryRequested);

    const QString cableNote = "Dùng cáp truyền dữ liệu, không phải cáp chỉ để sạc";

    auto *section = new QWidget;
    QVBoxLayout *layout = createSectionLayout(section);
    layout->addWidget(createWrappedLabel("Cắm Mega Box để bắt đầu", Theme::TextStyle::Headline));
    layout->addLayout(createStep(1, "Cắm cáp USB vào PC", cableNote));
    layout->addLayout(createStep(2, "Chờ box sáng màn hình", "App tự nhận trong vài giây"));
    layout->addWidget(searchButton);
    layout->addStretch();
    return section;
}

QWidget *ConnectionGuide::createErrorSection()
{
    auto *retryButton = createButton("Thử lại", Button::Variant::Primary);
    connect(retryButton, &Button::clicked, this, &ConnectionGuide::retryRequested);

    auto *diagnosticsButton = createButton("Mở chẩn đoán", Button::Variant::Secondary);
    connect(diagnosticsButton, &Button::clicked, this, &ConnectionGuide::diagnosticsRequested);

    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(ButtonGap);
    buttons->addWidget(retryButton);
    buttons->addWidget(diagnosticsButton);
    buttons->addStretch();

    auto *section = new QWidget;
    QVBoxLayout *layout = createSectionLayout(section);
    layout->addWidget(m_errorLabel);
    layout->addWidget(m_errorTitle);
    layout->addWidget(m_errorHelp);
    layout->addLayout(buttons);
    layout->addStretch();
    return section;
}

void ConnectionGuide::showSteps()
{
    m_preview->showMessage(
        "Chưa thấy box",
        "Bản xem trước hiện khi có kết nối",
        BoxPreview::MessageType::Info
    );
    m_sections->setCurrentIndex(0);
}

void ConnectionGuide::showError(
    const QString &reason,
    const QString &title,
    const QString &help,
    const QString &previewDetail
)
{
    m_preview->showMessage("Mất kết nối", previewDetail, BoxPreview::MessageType::Error);
    m_errorLabel->setText(reason);
    m_errorTitle->setText(title);
    m_errorHelp->setText(help);
    m_sections->setCurrentIndex(1);
}
