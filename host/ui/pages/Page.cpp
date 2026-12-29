#include "Page.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include "../Theme.h"

namespace {

constexpr int HorizontalMargin = 28;
constexpr int VerticalMargin = 24;
constexpr int TitleHeight = 36;

} // namespace

Page::Page(const QString &title, QWidget *parent)
    : QWidget(parent),
      m_title(title),
      m_headerLayout(new QHBoxLayout),
      m_contentLayout(new QVBoxLayout)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, VerticalMargin, 0, 0);
    layout->setSpacing(0);

    auto *titleLabel = new QLabel(title);
    titleLabel->setFont(Theme::font(Theme::TextStyle::PageTitle));
    titleLabel->setFixedHeight(TitleHeight);
    m_headerLayout->setContentsMargins(HorizontalMargin, 0, HorizontalMargin, 0);
    m_headerLayout->addWidget(titleLabel);
    m_headerLayout->addStretch();
    layout->addLayout(m_headerLayout);

    auto *content = new QWidget;
    content->setLayout(m_contentLayout);
    m_contentLayout->setContentsMargins(
        HorizontalMargin,
        ContentGap,
        HorizontalMargin,
        VerticalMargin
    );
    m_contentLayout->setSpacing(0);
    layout->addWidget(content, 1);
}

QString Page::title() const
{
    return m_title;
}

void Page::addHeaderWidget(QWidget *widget)
{
    m_headerLayout->addWidget(widget);
}

QVBoxLayout *Page::contentLayout() const
{
    return m_contentLayout;
}
