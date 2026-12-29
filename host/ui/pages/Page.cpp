#include "Page.h"

#include <QLabel>
#include <QVBoxLayout>

#include "../Theme.h"

namespace {

constexpr QMargins PageMargins{28, 24, 28, 24};
constexpr int TitleHeight = 36;

} // namespace

Page::Page(const QString &title, QWidget *parent)
    : QWidget(parent),
      m_title(title)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(PageMargins);

    auto *titleLabel = new QLabel(title);
    titleLabel->setFont(Theme::font(Theme::TextStyle::PageTitle));
    titleLabel->setFixedHeight(TitleHeight);
    layout->addWidget(titleLabel);

    layout->addStretch();
}

QString Page::title() const
{
    return m_title;
}
