// SPDX-License-Identifier: GPL-3.0-only
#include "AuraWidgets.h"

#include <QFrame>
#include <QIconEngine>
#include <QLayout>
#include <QLinearGradient>
#include <QMainWindow>
#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <QScrollBar>
#include <QToolBar>
#include <QTextOption>
#include <QWheelEvent>

#include <algorithm>
#include <array>

#include "Application.h"
#include "FileSystem.h"
#include "ui/themes/AuraColors.h"

namespace {
constexpr int s_radius = 8;

QColor roleColor(Aura::Role role)
{
    const auto& scheme = AuraColors::scheme();
    switch (role) {
        case Aura::Role::Text:
            return scheme.text;
        case Aura::Role::Dim:
            return scheme.dim;
        case Aura::Role::Faint:
            return scheme.faint;
        case Aura::Role::Accent:
            return scheme.accent;
        case Aura::Role::OnAccent:
            return scheme.onAccent;
        case Aura::Role::White:
            break;
    }
    return Qt::white;
}

/// Looks the color up when it paints, so that icons follow the theme
class TintedIconEngine : public QIconEngine {
   public:
    TintedIconEngine(const QString& name, Aura::Role off, Aura::Role on)
        : m_name(name), m_source(QStringLiteral(":/aura/%1.svg").arg(name)), m_off(off), m_on(on)
    {}

    QIconEngine* clone() const override { return new TintedIconEngine(m_name, m_off, m_on); }

    void paint(QPainter* painter, const QRect& rect, QIcon::Mode mode, QIcon::State state) override
    {
        painter->drawPixmap(rect, scaledPixmap(rect.size(), mode, state, painter->device()->devicePixelRatio()));
    }

    QPixmap pixmap(const QSize& size, QIcon::Mode mode, QIcon::State state) override { return scaledPixmap(size, mode, state, 1.0); }

    QPixmap scaledPixmap(const QSize& size, QIcon::Mode mode, QIcon::State state, qreal scale) override
    {
        auto pixmap = m_source.pixmap(size, scale);
        auto color = roleColor(state == QIcon::On ? m_on : m_off);
        if (mode == QIcon::Disabled) {
            color.setAlphaF(0.4F);
        }
        QPainter painter(&pixmap);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(QRect(QPoint(0, 0), size), color);
        return pixmap;
    }

   private:
    QString m_name;
    QIcon m_source;
    Aura::Role m_off;
    Aura::Role m_on;
};

// For backgrounds: cheap, and smooth enough when it is stretched again
QImage blurred(const QImage& image, int factor)
{
    return image.scaled(image.size() / factor, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
        .scaled(image.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}
}  // namespace

QIcon Aura::icon(const QString& name, Role role)
{
    return icon(name, role, role);
}

QIcon Aura::icon(const QString& name, Role role, Role checked)
{
    return QIcon(new TintedIconEngine(name, role, checked));
}

QLabel* Aura::createLabel(const QString& text, const char* objectName)
{
    auto* label = new QLabel(text);
    label->setObjectName(objectName);
    label->setTextFormat(Qt::PlainText);
    return label;
}

QFrame* Aura::createFrame(const char* objectName)
{
    auto* frame = new QFrame;
    frame->setObjectName(objectName);
    return frame;
}

AuraBanner::AuraBanner(QWidget* parent) : QWidget(parent)
{
    for (const auto* name : { "banner.png", "banner.jpg" }) {
        if (m_custom.load(FS::PathCombine(APPLICATION->dataRoot(), name))) {
            break;
        }
    }
}

QWidget* Aura::createListPage(QWidget* list, QToolBar* toolBar)
{
    auto* page = new QMainWindow(nullptr, Qt::Widget);
    page->setContextMenuPolicy(Qt::NoContextMenu);
    page->setCentralWidget(list);
    page->addToolBar(Qt::RightToolBarArea, toolBar);
    toolBar->show();
    return page;
}

QImage Aura::nightLandscape(const QSize& size)
{
    QImage image(size, QImage::Format_RGB32);
    QPainter p(&image);
    const QRectF area(QPointF(0, 0), QSizeF(size));

    QLinearGradient sky(0, 0, 0, size.height());
    sky.setColorAt(0.0, QColor(0x14, 0x12, 0x24));
    sky.setColorAt(0.55, QColor(0x3a, 0x22, 0x3c));
    sky.setColorAt(1.0, QColor(0x7a, 0x35, 0x3a));
    p.fillRect(area, sky);

    // A fixed seed keeps the landscape the same on every repaint
    QRandomGenerator rng(0xA07A);
    p.setPen(Qt::NoPen);
    for (int i = 0; i < 70; i++) {
        p.setBrush(QColor(255, 255, 255, 30 + rng.bounded(90)));
        p.drawRect(QRectF(rng.bounded(size.width() + 1), rng.bounded(size.height() / 2 + 1), 2, 2));
    }

    const qreal moon = size.height() * 0.17;
    const QPointF moonPos(size.width() * 0.74, size.height() * 0.14);
    p.setBrush(QColor(255, 220, 200, 22));
    p.drawRect(QRectF(moonPos, QSizeF(moon, moon)).adjusted(-14, -14, 14, 14));
    p.setBrush(QColor(0xf0, 0xd8, 0xcc, 200));
    p.drawRect(QRectF(moonPos, QSizeF(moon, moon)));

    const std::array<QColor, 3> colors{ QColor(0x2c, 0x1c, 0x34), QColor(0x1d, 0x15, 0x27), QColor(0x10, 0x0d, 0x18) };
    for (int layer = 0; layer < 3; layer++) {
        const int block = 12 + layer * 7;
        // Hills stay in the lower part, whatever the size
        const int highest = std::max(2, size.height() * (55 - layer * 14) / 100 / block);
        int height = std::max(2, highest * 2 / 3);
        for (int x = 0; x < size.width(); x += block) {
            height = std::clamp(height + rng.bounded(3) - 1, 1, highest);
            const int top = size.height() - height * block;
            p.setBrush(colors[layer]);
            p.drawRect(x, top, block, height * block);
            p.setBrush(colors[layer].lighter(135));
            p.drawRect(x, top, block, block / 4);
            if (layer == 1 && rng.bounded(9) == 0) {
                // block tree
                p.setBrush(colors[layer].darker(125));
                p.drawRect(x + block / 3, top - block, block / 3, block);
                p.drawRect(x - block, top - 3 * block, 3 * block, 2 * block);
                p.drawRect(x - block / 3, top - 4 * block, block + 2 * (block / 3), block);
            }
        }
    }
    return image;
}

QImage Aura::biome(int kind, quint32 seed, const QSize& size)
{
    enum Feature { None, Oak, Spruce, Cactus, Cherry, Mushroom, Pillar, Fire };
    struct Biome {
        QRgb skyTop, skyBottom;
        std::array<QRgb, 3> ground;
        Feature feature;
        QRgb featureColor;
        QRgb orb;  ///< Sun or moon, 0 for none
        bool stars;
        bool flat;
    };
    static const std::array<Biome, BIOME_COUNT> s_biomes{ {
        // plains
        { 0xff7fb0f0, 0xffd5e8fa, { 0xff9cc48a, 0xff7db356, 0xff5f9a3c }, Oak, 0xff4c8a34, 0xfffff3c0, false, true },
        // forest
        { 0xff6ea3e0, 0xffc3dcf2, { 0xff6f9f68, 0xff4c8440, 0xff356b2c }, Oak, 0xff2c6126, 0xfffff3c0, false, false },
        // desert
        { 0xff78b4ee, 0xfff6e6c0, { 0xffe9d9a3, 0xffdcc684, 0xffcbb067 }, Cactus, 0xff4f8a3a, 0xfffff0b0, false, true },
        // snow
        { 0xff8fa9cc, 0xffe6eef8, { 0xffdfe8f2, 0xffcbd9e8, 0xfff4f8fc }, Spruce, 0xff2e5545, 0, false, false },
        // badlands
        { 0xffe08a4a, 0xfffad9a0, { 0xffc97a45, 0xffb05a2c, 0xff8c4220 }, None, 0, 0xffffe0a0, false, false },
        // cherry grove
        { 0xff8fb6f2, 0xfff9dcea, { 0xffa9c894, 0xff88b568, 0xff6fa04e }, Cherry, 0xfff3a6c8, 0xfffff3d8, false, false },
        // ocean
        { 0xff5c9be6, 0xffcfe8fb, { 0xff4f8fd0, 0xff3474ba, 0xff235a9c }, None, 0, 0xfffff3c0, false, true },
        // swamp
        { 0xff6f8f86, 0xffbccbaa, { 0xff708a5a, 0xff566f42, 0xff3f5733 }, Oak, 0xff3f5a2e, 0, false, true },
        // mushroom fields
        { 0xff8e86c8, 0xffe3d3ee, { 0xff9a8aa6, 0xff7f6d90, 0xff665479 }, Mushroom, 0xffc23a36, 0xfffbeedc, false, false },
        // nether
        { 0xff2c0606, 0xff8a2413, { 0xff5a1a18, 0xff431010, 0xff2b0808 }, Fire, 0xffff9a2c, 0, false, false },
        // end
        { 0xff0c0814, 0xff2a1c3c, { 0xffcfcf98, 0xffdedea5, 0xffb9b983 }, Pillar, 0xff1a1226, 0, true, false },
        // night
        { 0xff0b1026, 0xff34406e, { 0xff2c3d4c, 0xff1f2f36, 0xff152321 }, Spruce, 0xff101c1a, 0xffe8ecf6, true, false },
    } };
    const auto& b = s_biomes.at(static_cast<size_t>(kind) % s_biomes.size());

    QImage image(size, QImage::Format_RGB32);
    QPainter p(&image);
    QLinearGradient sky(0, 0, 0, size.height() * 0.8);
    sky.setColorAt(0.0, QColor(b.skyTop));
    sky.setColorAt(1.0, QColor(b.skyBottom));
    p.fillRect(image.rect(), sky);
    p.setPen(Qt::NoPen);

    QRandomGenerator rng(seed);
    if (b.stars) {
        for (int i = 0; i < 60; i++) {
            p.setBrush(QColor(255, 255, 255, 60 + rng.bounded(140)));
            p.drawRect(rng.bounded(size.width()), rng.bounded(size.height() * 6 / 10 + 1), 2, 2);
        }
    }
    if (b.orb != 0) {
        const int orb = size.height() / 6;
        const int x = size.width() / 10 + rng.bounded(size.width() * 7 / 10 + 1);
        const int y = size.height() / 12 + rng.bounded(size.height() / 8 + 1);
        QColor glow(b.orb);
        glow.setAlpha(60);
        p.setBrush(glow);
        p.drawRect(x - 6, y - 6, orb + 12, orb + 12);
        p.setBrush(QColor(b.orb));
        p.drawRect(x, y, orb, orb);
    }

    for (int layer = 0; layer < 3; layer++) {
        const int block = std::max(4, size.height() / (20 - layer * 4));
        const int base = size.height() * (44 + layer * 14) / 100;
        const int amplitude = b.flat ? 1 : 3 - layer;
        int level = rng.bounded(amplitude + 1);
        int sinceFeature = 2;
        for (int x = -block; x < size.width() + block; x += block) {
            if (rng.bounded(b.flat ? 5 : 2) == 0) {
                level = std::clamp(level + rng.bounded(3) - 1, 0, amplitude);
            }
            const int top = base - level * block;
            const QColor ground(b.ground.at(layer));
            p.setBrush(ground);
            p.drawRect(x, top, block, size.height() - top);
            p.setBrush(ground.lighter(112));
            p.drawRect(x, top, block, std::max(2, block / 3));

            sinceFeature++;
            if (b.feature == None || layer == 0 || sinceFeature < 5 || rng.bounded(4) != 0) {
                continue;
            }
            sinceFeature = 0;
            const QColor trunk(0x5a, 0x40, 0x2a);
            const QColor main(b.featureColor);
            const auto rect = [&](qreal left, qreal up, qreal width, qreal height, const QColor& color) {
                p.setBrush(color);
                p.drawRect(QRectF(x + left * block, top - up * block, width * block, height * block));
            };
            switch (b.feature) {
                case Oak:
                case Cherry:
                    rect(0.3, 2, 0.4, 2, trunk);
                    rect(-1, 4, 3, 2, main);
                    rect(-0.3, 5, 1.6, 1, main.lighter(112));
                    break;
                case Spruce:
                    rect(0.3, 1, 0.4, 1, trunk);
                    rect(-1, 2, 3, 1, main);
                    rect(-0.5, 3.2, 2, 1.2, main.lighter(112));
                    rect(0, 4.4, 1, 1.2, main.lighter(125));
                    break;
                case Cactus:
                    rect(0.2, 2.4, 0.6, 2.4, main);
                    rect(-0.4, 1.7, 0.4, 0.8, main);
                    rect(-0.4, 1.2, 0.8, 0.4, main);
                    break;
                case Mushroom:
                    rect(0.2, 1.8, 0.6, 1.8, QColor(0xe4, 0xdc, 0xc8));
                    rect(-0.9, 3, 2.8, 1.2, main);
                    rect(-0.3, 2.8, 0.5, 0.5, QColor(0xf4, 0xee, 0xe4));
                    rect(0.9, 2.7, 0.5, 0.5, QColor(0xf4, 0xee, 0xe4));
                    break;
                case Pillar:
                    rect(0, 4.5, 1.2, 4.5, main);
                    rect(0.3, 5.1, 0.6, 0.6, QColor(0xd8, 0x8c, 0xf0));
                    break;
                case Fire:
                    rect(0.1, 1.1, 0.8, 1.1, main);
                    rect(0.3, 0.7, 0.4, 0.7, QColor(0xff, 0xe0, 0x80));
                    break;
                case None:
                    break;
            }
        }
    }
    return image;
}

QImage Aura::meadow(const QSize& size)
{
    QImage image(size, QImage::Format_RGB32);
    QPainter p(&image);
    QLinearGradient sky(0, 0, 0, size.height() * 0.6);
    sky.setColorAt(0.0, QColor(0x8f, 0xb3, 0xe8));
    sky.setColorAt(1.0, QColor(0xdc, 0xe8, 0xf5));
    p.fillRect(image.rect(), sky);

    QRandomGenerator rng(0x12);
    p.setPen(Qt::NoPen);
    for (int i = 0; i < 9; i++) {
        p.setBrush(QColor(255, 255, 255, 150));
        p.drawRect(rng.bounded(size.width()), rng.bounded(size.height() / 3 + 1), size.width() / 4, size.height() / 22);
    }
    const std::array<QColor, 3> hills{ QColor(0x8f, 0xb5, 0x8c), QColor(0x77, 0xa8, 0x59), QColor(0x5f, 0x95, 0x3d) };
    for (int layer = 0; layer < 3; layer++) {
        const int block = std::max(4, size.width() / (26 - layer * 6));
        int level = 0;
        for (int x = 0; x < size.width(); x += block) {
            level = std::clamp(level + rng.bounded(3) - 1, -1, 2);
            const int top = size.height() * (52 + layer * 10) / 100 - level * block / 2;
            p.setBrush(hills[layer]);
            p.drawRect(x, top, block, size.height() - top);
        }
    }
    for (int i = 0; i < 260; i++) {
        const int y = size.height() * 70 / 100 + rng.bounded(size.height() * 30 / 100 + 1);
        p.setBrush(QColor(0x6a + rng.bounded(40), 0xa0 + rng.bounded(40), 0x48, 190));
        p.drawRect(rng.bounded(size.width()), y, 2, 4 + (y - size.height() / 2) / 14);
    }
    p.end();
    return blurred(image, 3);
}

QPixmap AuraBanner::render(const QSize& size, qreal dpr) const
{
    QPixmap out(size * dpr);
    out.setDevicePixelRatio(dpr);
    out.fill(Qt::transparent);

    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    QPainterPath clip;
    clip.addRoundedRect(QRectF(QPointF(0, 0), QSizeF(size)), s_radius, s_radius);
    p.setClipPath(clip);

    const QRect area(QPoint(0, 0), size);
    if (m_custom.isNull()) {
        p.drawImage(area, Aura::nightLandscape(size));
        p.fillRect(area, QColor(0, 0, 0, 105));
    } else {
        const auto scaled = m_custom.size().scaled(size, Qt::KeepAspectRatioByExpanding);
        p.drawPixmap(QRect(QPoint((size.width() - scaled.width()) / 2, (size.height() - scaled.height()) / 2), scaled), m_custom);
        p.fillRect(area, QColor(0, 0, 0, 150));
    }
    return out;
}

void AuraBanner::paintEvent(QPaintEvent*)
{
    const qreal dpr = devicePixelRatioF();
    if (m_cache.size() != size() * dpr) {
        m_cache = render(size(), dpr);
    }
    QPainter(this).drawPixmap(0, 0, m_cache);
}

AuraIconWidget::AuraIconWidget(QIcon icon, int size, QWidget* parent) : QWidget(parent), m_icon(std::move(icon))
{
    setFixedSize(size, size);
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

void AuraIconWidget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    m_icon.paint(&painter, rect());
}

AuraRowButton::AuraRowButton(QWidget* parent) : QPushButton(parent)
{
    QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
}

QSize AuraRowButton::sizeHint() const
{
    return layout() ? layout()->sizeHint() : QPushButton::sizeHint();
}

QSize AuraRowButton::minimumSizeHint() const
{
    return layout() ? layout()->minimumSize() : QPushButton::minimumSizeHint();
}

bool AuraRowButton::hasHeightForWidth() const
{
    return layout() && layout()->hasHeightForWidth();
}

int AuraRowButton::heightForWidth(int width) const
{
    return std::max(44, layout()->heightForWidth(width));
}

void AuraLogoCard::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QPainterPath clip;
    clip.addRoundedRect(QRectF(rect()), s_radius, s_radius);
    p.setClipPath(clip);
    p.fillRect(rect(), AuraColors::scheme().card);

    const int big = std::max(width(), height());
    p.setOpacity(0.06);
    Aura::icon("logo").paint(&p, QRect(-big / 4, -big / 8, big * 5 / 4, big * 5 / 4));
    p.setOpacity(0.10);
    for (const auto& [x, y] : { std::pair{ 0.16, 0.82 }, std::pair{ 0.38, 0.9 }, std::pair{ 0.62, 0.8 }, std::pair{ 0.85, 0.2 } }) {
        Aura::icon("plus").paint(&p, QRect(qRound(width() * x) - 9, qRound(height() * y) - 9, 18, 18));
    }
    p.setOpacity(1.0);
    const int size = std::min(height() * 6 / 10, 96);
    Aura::icon("logo").paint(&p, QRect((width() - size) / 2, (height() - size) / 2, size, size));
}

AuraNewsCard::AuraNewsCard(QString title, QString excerpt, bool isNew, QWidget* parent)
    : QPushButton(parent), m_title(std::move(title)), m_excerpt(std::move(excerpt)), m_isNew(isNew)
{
    setAccessibleName(m_title);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
}

void AuraNewsCard::setImage(const QImage& image)
{
    m_image = QPixmap::fromImage(image);
    update();
}

void AuraNewsCard::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);

    // Not qHash, which differs on every start
    int hue = 0;
    for (const auto c : m_title) {
        hue = (hue * 31 + c.unicode()) % 360;
    }
    const QRectF card = QRectF(rect()).adjusted(1, 1, -1, -1);
    QPainterPath clip;
    clip.addRoundedRect(card, s_radius, s_radius);
    p.setClipPath(clip);

    QTextOption centered(Qt::AlignCenter);
    centered.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);

    // The strip with the title is as high as the title needs, up to more than half of the card
    const auto title = m_title.toUpper();
    const qreal titleWidth = card.width() - 28;
    const qreal titleRoom = card.height() * (m_image.isNull() ? 0.6 : 0.5) - 12;
    QFont titleFont = font();
    titleFont.setWeight(QFont::Black);
    QRectF titleBounds;
    for (int pixels = 17; pixels >= 10; pixels--) {
        titleFont.setPixelSize(pixels);
        p.setFont(titleFont);
        titleBounds = p.boundingRect(QRectF(0, 0, titleWidth, 1000), title, centered);
        if (titleBounds.height() <= titleRoom) {
            break;
        }
    }
    const QRectF strip(card.left(), card.top(), card.width(), std::max(card.height() * 0.33, std::min(titleBounds.height(), titleRoom) + 12));
    const QRectF body(card.left(), strip.bottom(), card.width(), card.bottom() - strip.bottom());

    if (m_image.isNull()) {
        QLinearGradient fill(body.topLeft(), body.bottomRight());
        fill.setColorAt(0, QColor::fromHsv(hue, 140, 70));
        fill.setColorAt(1, QColor(0x10, 0x10, 0x18));
        p.fillRect(body, fill);

        QFont textFont = font();
        textFont.setPixelSize(13);
        textFont.setWeight(QFont::DemiBold);
        p.setFont(textFont);
        p.setPen(QColor(255, 255, 255, 185));
        QRectF textRect = body.adjusted(14, 8, -14, -8);
        const int lineHeight = p.fontMetrics().lineSpacing();
        // Only whole lines
        textRect.setHeight(static_cast<int>(textRect.height() / lineHeight) * lineHeight);
        if (textRect.height() > 0) {
            QTextOption wrap;
            wrap.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
            p.drawText(textRect, m_excerpt, wrap);
        }
    } else {
        // Covers the whole area, from the middle of the picture
        const auto size = QSizeF(m_image.size()).scaled(body.size(), Qt::KeepAspectRatioByExpanding);
        const QRectF target(body.center().x() - size.width() / 2, body.center().y() - size.height() / 2, size.width(), size.height());
        p.save();
        p.setClipRect(body, Qt::IntersectClip);
        p.drawPixmap(target, m_image, QRectF(m_image.rect()));
        if (underMouse()) {
            p.fillRect(body, QColor(255, 255, 255, 20));
        }
        p.restore();
    }

    p.fillRect(strip, QColor::fromHsv(hue, 150, underMouse() ? 118 : 96));
    p.fillRect(QRectF(strip.left(), strip.bottom() - 1, strip.width(), 1), QColor(0, 0, 0, 90));
    p.setFont(titleFont);
    p.setPen(Qt::white);
    p.drawText(strip.adjusted(14, 4, -14, -4), title, centered);

    if (m_isNew) {
        const QRectF badge(card.right() - 44, card.bottom() - 25, 38, 18);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0x28, 0x92, 0x30));
        p.drawRoundedRect(badge, 9, 9);
        QFont badgeFont = font();
        badgeFont.setPixelSize(10);
        badgeFont.setWeight(QFont::Black);
        p.setFont(badgeFont);
        p.setPen(Qt::white);
        p.drawText(badge, Qt::AlignCenter, tr("NEW"));
    }
    p.setBrush(Qt::NoBrush);
    p.setPen(hasFocus() ? QPen(AuraColors::scheme().accent, 2) : QPen(QColor(255, 255, 255, 30), 1));
    p.drawRoundedRect(card, s_radius, s_radius);
}

void AuraHorizontalScrollArea::wheelEvent(QWheelEvent* event)
{
    const int delta = event->angleDelta().x() != 0 ? event->angleDelta().x() : event->angleDelta().y();
    horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta);
    event->accept();
}
