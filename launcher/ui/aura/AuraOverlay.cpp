// SPDX-License-Identifier: GPL-3.0-only
#include "AuraOverlay.h"

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QToolButton>
#include <QVBoxLayout>

#include "AuraWidgets.h"

AuraOverlay::AuraOverlay(const QString& title, Placement placement, QWidget* parent) : QWidget(parent), m_placement(placement)
{
    const auto shot = parent->grab();
    m_backdrop = shot.scaled(shot.size() / 10, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    m_backdrop.setDevicePixelRatio(1.0);

    m_panel = Aura::createFrame("auraPanel");
    m_panel->setParent(this);
    m_panel->setProperty("centered", placement == Placement::Center);
    auto* layout = new QVBoxLayout(m_panel);
    m_panelLayout = layout;
    layout->setContentsMargins(26, 18, 18, 20);
    layout->setSpacing(14);

    auto* header = new QHBoxLayout;
    m_titleLayout = new QVBoxLayout;
    m_titleLayout->setSpacing(1);
    auto* titleLabel = Aura::createLabel(title, "auraPanelTitle");
    titleLabel->setWordWrap(true);
    m_titleLayout->addWidget(titleLabel);
    header->addLayout(m_titleLayout, 1);
    auto* close = new QToolButton;
    close->setObjectName("auraCloseButton");
    close->setIcon(Aura::icon("close", Aura::Role::Accent));
    close->setIconSize({ 18, 18 });
    close->setFixedSize(34, 34);
    close->setCursor(Qt::PointingHandCursor);
    close->setToolTip(tr("Close"));
    close->setAccessibleName(tr("Close"));
    connect(close, &QToolButton::clicked, this, &AuraOverlay::dismiss);
    header->addWidget(close, 0, Qt::AlignTop);
    layout->addLayout(header);

    m_contents = new QVBoxLayout;
    layout->addLayout(m_contents, 1);

    parent->installEventFilter(this);
    place();
    show();
    raise();
    setFocusPolicy(Qt::StrongFocus);
    setFocus();
}

void AuraOverlay::setSubtitle(const QString& text)
{
    auto* label = Aura::createLabel(text, "auraHint");
    label->setWordWrap(true);
    m_titleLayout->addWidget(label);
    auto* line = Aura::createFrame("auraLineSeparator");
    line->setFixedHeight(1);
    m_panelLayout->insertWidget(1, line);
}

void AuraOverlay::dismiss()
{
    if (m_dismissed) {
        return;
    }
    m_dismissed = true;
    hide();
    emit dismissed();
    deleteLater();
}

void AuraOverlay::place()
{
    setGeometry(parentWidget()->rect());
    if (m_placement == Placement::Right) {
        const int panelWidth = std::min(430, width());
        m_panel->setGeometry(width() - panelWidth, 0, panelWidth, height());
    } else {
        const int x = std::max(30, (width() - 1240) / 2);
        const int y = std::max(30, (height() - 640) / 2);
        m_panel->setGeometry(rect().adjusted(x, y, -x, -y));
    }
}

bool AuraOverlay::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == parentWidget() && event->type() == QEvent::Resize) {
        place();
    }
    return QWidget::eventFilter(watched, event);
}

void AuraOverlay::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawPixmap(rect(), m_backdrop);
    painter.fillRect(rect(), QColor(0, 0, 0, 120));
}

void AuraOverlay::mousePressEvent(QMouseEvent* event)
{
    if (!m_panel->geometry().contains(event->position().toPoint())) {
        dismiss();
    }
}

void AuraOverlay::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape) {
        dismiss();
    } else {
        QWidget::keyPressEvent(event);
    }
}
