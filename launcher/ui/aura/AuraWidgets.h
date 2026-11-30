// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QIcon>
#include <QImage>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QWidget>

class QFrame;
class QToolBar;

namespace Aura {
enum class Role { Text, Dim, Faint, Accent, OnAccent, White };

/// One of the bundled monochrome icons. It always has the current color of its role.
QIcon icon(const QString& name, Role role = Role::Text);
QIcon icon(const QString& name, Role role, Role checked);

/// Generated pictures
QImage nightLandscape(const QSize& size);
QImage meadow(const QSize& size);
inline constexpr int BIOME_COUNT = 12;
QImage biome(int kind, quint32 seed, const QSize& size);

QLabel* createLabel(const QString& text, const char* objectName);
QFrame* createFrame(const char* objectName);
/// Puts a page's list and its toolbar together, so that the toolbar does not push anything else aside
QWidget* createListPage(QWidget* list, QToolBar* toolBar);

template <typename Area>
Area* createScrollArea(QWidget* contents)
{
    auto* area = new Area;
    area->setObjectName("auraScroll");
    contents->setObjectName("auraScrollContents");
    area->setFrameShape(QFrame::NoFrame);
    area->setWidgetResizable(true);
    area->setWidget(contents);
    return area;
}
}  // namespace Aura

/// Big picture on the play page. Paints banner.png/banner.jpg from the data folder, or a generated landscape.
class AuraBanner : public QWidget {
    Q_OBJECT
   public:
    explicit AuraBanner(QWidget* parent = nullptr);

   protected:
    void paintEvent(QPaintEvent* event) override;

   private:
    QPixmap render(const QSize& size, qreal dpr) const;

    QPixmap m_custom;
    QPixmap m_cache;
};

/// Shows an icon in its current color
class AuraIconWidget : public QWidget {
    Q_OBJECT
   public:
    AuraIconWidget(QIcon icon, int size, QWidget* parent = nullptr);

   protected:
    void paintEvent(QPaintEvent* event) override;

   private:
    QIcon m_icon;
};

/// A button as big as the layout inside it, which a QPushButton is not
class AuraRowButton : public QPushButton {
    Q_OBJECT
   public:
    explicit AuraRowButton(QWidget* parent = nullptr);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    bool hasHeightForWidth() const override;
    int heightForWidth(int width) const override;
};

class AuraLogoCard : public QWidget {
    Q_OBJECT
   public:
    using QWidget::QWidget;
    QSize sizeHint() const override { return { 260, 180 }; }

   protected:
    void paintEvent(QPaintEvent* event) override;
};

class AuraNewsCard : public QPushButton {
    Q_OBJECT
   public:
    AuraNewsCard(QString title, QString excerpt, bool isNew, QWidget* parent = nullptr);
    void setImage(const QImage& image);
    QSize sizeHint() const override { return { 290, 180 }; }
    QSize minimumSizeHint() const override { return { 290, 80 }; }

   protected:
    void paintEvent(QPaintEvent* event) override;

   private:
    QString m_title;
    QString m_excerpt;
    QPixmap m_image;
    bool m_isNew;
};

/// Scrolls sideways with a regular mouse wheel
class AuraHorizontalScrollArea : public QScrollArea {
    Q_OBJECT
   public:
    using QScrollArea::QScrollArea;

   protected:
    void wheelEvent(QWheelEvent* event) override;
};
