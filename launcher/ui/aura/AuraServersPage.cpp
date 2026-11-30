// SPDX-License-Identifier: GPL-3.0-only
#include "AuraServersPage.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSortFilterProxyModel>
#include <QStackedWidget>
#include <QStyledItemDelegate>
#include <QTextDocument>
#include <QToolButton>
#include <functional>
#include <numeric>

#include "AuraServers.h"
#include "AuraWidgets.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui/themes/AuraColors.h"

namespace {
constexpr int s_cardHeight = 176;
constexpr int s_cardGap = 14;
constexpr int s_minCardWidth = 320;

/// Empty while it is not known yet, negative if the server is offline
std::optional<int> playersOf(const QModelIndex& index)
{
    const auto value = index.data(AuraServers::PlayersRole);
    return value.isValid() ? std::optional(value.toInt()) : std::nullopt;
}

class CardListView : public QListView {
   public:
    using QListView::QListView;

   protected:
    void resizeEvent(QResizeEvent* event) override
    {
        const int columns = std::max(1, viewport()->width() / s_minCardWidth);
        // One pixel less, or the last column wraps
        setGridSize({ (viewport()->width() - 1) / columns - 1, s_cardHeight + s_cardGap });
        QListView::resizeEvent(event);
    }
};

class ServerCardDelegate : public QStyledItemDelegate {
   public:
    using QStyledItemDelegate::QStyledItemDelegate;

    std::function<QPixmap(const QModelIndex&, const QSize&, qreal)> background;
    std::function<bool()> canJoin;
    std::function<void(const QModelIndex&)> onJoin;

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex&) const override
    {
        const auto* view = qobject_cast<const QListView*>(option.widget);
        return view ? view->gridSize() : QSize(s_minCardWidth, s_cardHeight + s_cardGap);
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        const auto card = cardRect(option.rect);
        const bool hover = option.state & QStyle::State_MouseOver;

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setRenderHint(QPainter::SmoothPixmapTransform);
        QPainterPath clip;
        clip.addRoundedRect(card, 8, 8);
        painter->setClipPath(clip);
        painter->drawPixmap(card.topLeft(), background(index, card.size(), painter->device()->devicePixelRatio()));
        // The text is always white, so the picture has to be dark below it
        QLinearGradient shade(card.topLeft(), card.bottomLeft());
        shade.setColorAt(0.0, QColor(0, 0, 0, hover ? 0 : 40));
        shade.setColorAt(0.35, QColor(0, 0, 0, hover ? 70 : 100));
        shade.setColorAt(0.6, QColor(0, 0, 0, 185));
        shade.setColorAt(1.0, QColor(0, 0, 0, 225));
        painter->fillRect(card, shade);

        const auto play = playRect(card);
        painter->setPen(Qt::NoPen);
        painter->setBrush(hover && canJoin() ? AuraColors::scheme().accent : QColor(20, 22, 25, 220));
        painter->drawRoundedRect(play, 7, 7);
        painter->setOpacity(canJoin() ? 1.0 : 0.4);
        Aura::icon("join", hover && canJoin() ? Aura::Role::OnAccent : Aura::Role::White).paint(painter, play.adjusted(8, 8, -8, -8));
        painter->setOpacity(1.0);

        const int right = card.right() - 14;
        const int bottom = card.bottom() - 10;
        const int textLeft = play.right() + 14 + 46;
        const int room = right - textLeft;

        // Name and message, as small as it takes to fit
        const auto custom = index.data(AuraServers::CustomNameRole).toString();
        const auto motd = index.data(AuraServers::MotdRole).toString();
        QString html;
        if (!custom.isEmpty()) {
            html = QStringLiteral("<span style=\"color:white; font-size:%1px; font-weight:900;\">%2</span>").arg("%1", custom.toHtmlEscaped());
        }
        if (!motd.isEmpty()) {
            html += (html.isEmpty() ? QString() : QStringLiteral("<br>")) + motd;
        }
        if (html.isEmpty()) {
            html = QStringLiteral("<span style=\"color:white;\">%1</span>")
                       .arg(index.data(AuraServers::AddressRole).toString().toHtmlEscaped());
        }
        QTextDocument document;
        document.setDocumentMargin(0);
        QTextOption wrap(Qt::AlignRight);
        wrap.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        document.setDefaultTextOption(wrap);
        for (int pixels = motd.isEmpty() ? 16 : 13; pixels >= 8; pixels--) {
            QFont font = option.font;
            font.setPixelSize(pixels);
            font.setWeight(QFont::Bold);
            document.setDefaultFont(font);
            document.setHtml(QString(html).replace("%1px", QStringLiteral("%1px").arg(pixels + 3)));
            document.setTextWidth(room);
            if (document.size().height() <= s_cardHeight - 60) {
                break;
            }
        }
        const int textHeight = qRound(document.size().height());
        painter->translate(textLeft, bottom - textHeight);
        document.drawContents(painter);
        painter->translate(-textLeft, textHeight - bottom);

        QFont font = option.font;
        font.setPixelSize(12);
        font.setWeight(QFont::ExtraBold);
        painter->setFont(font);
        const auto players = playersOf(index);
        const auto text = !players ? QStringLiteral("…") : *players < 0 ? QObject::tr("Offline") : QString::number(*players);
        const int textWidth = painter->fontMetrics().horizontalAdvance(text);
        const QRect countRect(right - textWidth, bottom - textHeight - 20, textWidth + 1, 17);
        painter->setPen(Qt::white);
        painter->drawText(countRect, Qt::AlignVCenter, text);
        painter->setPen(Qt::NoPen);
        painter->setBrush(!players ? QColor(0x8a, 0x8e, 0x94) : *players < 0 ? QColor(0xc0, 0x35, 0x38) : QColor(0x2f, 0xa8, 0x3a));
        painter->drawEllipse(QRect(countRect.left() - 14, countRect.center().y() - 4, 9, 9));

        auto icon = index.data(Qt::DecorationRole).value<QIcon>();
        if (icon.isNull()) {
            icon = Aura::icon("servers", Aura::Role::White);
        }
        icon.paint(painter, QRect(play.right() + 14, play.top() + 1, 36, 36));

        if (option.state & QStyle::State_HasFocus) {
            painter->setBrush(Qt::NoBrush);
            painter->setPen(QPen(AuraColors::scheme().accent, 1));
            painter->drawRoundedRect(QRectF(card).adjusted(0.5, 0.5, -0.5, -0.5), 8, 8);
        }
        painter->restore();
    }

    bool editorEvent(QEvent* event, QAbstractItemModel* model, const QStyleOptionViewItem& option, const QModelIndex& index) override
    {
        if (event->type() == QEvent::MouseButtonRelease) {
            const auto* mouse = static_cast<QMouseEvent*>(event);
            if (mouse->button() == Qt::LeftButton && playRect(cardRect(option.rect)).contains(mouse->position().toPoint())) {
                onJoin(index);
                return true;
            }
        }
        return QStyledItemDelegate::editorEvent(event, model, option, index);
    }

   private:
    static QRect cardRect(const QRect& cell) { return { cell.topLeft(), QSize(cell.width() - s_cardGap, s_cardHeight) }; }
    static QRect playRect(const QRect& card) { return { card.left() + 13, card.bottom() - 50, 38, 38 }; }
};
}  // namespace

class ServerProxy : public QSortFilterProxyModel {
   public:
    enum Order { Saved, MostPlayers, Name };

    using QSortFilterProxyModel::QSortFilterProxyModel;

    void setOrder(Order order)
    {
        m_order = order;
        // Column -1 is the order of the list itself
        sort(order == Saved ? -1 : 0);
        invalidate();
    }

    void setOnlineOnly(bool onlineOnly)
    {
        m_onlineOnly = onlineOnly;
        invalidate();
    }

   protected:
    bool filterAcceptsRow(int row, const QModelIndex& parent) const override
    {
        return !m_onlineOnly || playersOf(sourceModel()->index(row, 0, parent)).value_or(-1) >= 0;
    }

    bool lessThan(const QModelIndex& left, const QModelIndex& right) const override
    {
        if (m_order == MostPlayers) {
            return playersOf(left).value_or(-1) > playersOf(right).value_or(-1);
        }
        return left.data().toString().localeAwareCompare(right.data().toString()) < 0;
    }

   private:
    Order m_order = Saved;
    bool m_onlineOnly = false;
};

AuraServersPage::AuraServersPage(AuraServers* servers, QWidget* parent) : QWidget(parent), m_servers(servers)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    layout->addWidget(createHeader());

    createCards();
    m_views = new QStackedWidget;
    m_views->addWidget(m_cards);
    m_views->addWidget(createEmpty());
    layout->addWidget(m_views, 1);

    connect(m_servers, &QAbstractItemModel::modelReset, this, &AuraServersPage::updateView);
    updateView();
    m_servers->sync();
    m_servers->ping();
}

QWidget* AuraServersPage::createHeader()
{
    m_proxy = new ServerProxy(this);

    auto* header = new QWidget;
    auto* layout = new QHBoxLayout(header);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);
    layout->addWidget(Aura::createLabel(tr("SERVERS"), "auraPageTitle"));
    layout->addSpacing(8);

    const auto addCombo = [layout](const QString& label, const QStringList& items) {
        layout->addWidget(Aura::createLabel(label, "auraHint"));
        auto* combo = new QComboBox;
        combo->setObjectName("auraCombo");
        combo->addItems(items);
        combo->setMinimumWidth(150);
        combo->setCursor(Qt::PointingHandCursor);
        layout->addWidget(combo);
        return combo;
    };
    auto* order = addCombo(tr("Sort by"), { tr("Default"), tr("Most players"), tr("Name") });
    connect(order, &QComboBox::currentIndexChanged, this, [this](int index) { m_proxy->setOrder(static_cast<ServerProxy::Order>(index)); });
    auto* filter = addCombo(tr("Show"), { tr("All"), tr("Online") });
    connect(filter, &QComboBox::currentIndexChanged, this, [this](int index) { m_proxy->setOnlineOnly(index == 1); });

    layout->addStretch();

    const auto addButton = [layout](const QString& icon, const QString& text) {
        auto* button = new QToolButton;
        button->setObjectName("auraIconButton");
        button->setIcon(Aura::icon(icon));
        button->setIconSize({ 20, 20 });
        button->setFixedSize(34, 34);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolTip(text);
        button->setAccessibleName(text);
        layout->addWidget(button);
        return button;
    };
    connect(addButton("refresh", tr("Refresh")), &QToolButton::clicked, this, [this] {
        m_servers->sync();
        m_servers->ping();
    });

    auto* add = new QPushButton(tr("Add Server"));
    add->setObjectName("auraRedButton");
    add->setCursor(Qt::PointingHandCursor);
    connect(add, &QPushButton::clicked, this, [this] { showEditor(-1); });
    layout->addWidget(add);
    return header;
}

QWidget* AuraServersPage::createEmpty()
{
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setSpacing(22);
    layout->addStretch();
    auto* text = Aura::createLabel(tr("None of your instances has servers yet."), "auraEmpty");
    text->setAlignment(Qt::AlignCenter);
    layout->addWidget(text);
    auto* add = new QPushButton(tr("Add Server"));
    add->setObjectName("auraRedButton");
    add->setCursor(Qt::PointingHandCursor);
    connect(add, &QPushButton::clicked, this, [this] { showEditor(-1); });
    layout->addWidget(add, 0, Qt::AlignHCenter);
    layout->addStretch();
    return page;
}

void AuraServersPage::createCards()
{
    m_proxy->setSourceModel(m_servers);
    m_proxy->setSortCaseSensitivity(Qt::CaseInsensitive);

    m_cards = new CardListView;
    m_cards->setObjectName("auraCards");
    m_cards->setFrameShape(QFrame::NoFrame);
    m_cards->setViewMode(QListView::IconMode);
    m_cards->setMovement(QListView::Static);
    m_cards->setResizeMode(QListView::Adjust);
    m_cards->setUniformItemSizes(true);
    m_cards->setMouseTracking(true);
    m_cards->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_cards->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_cards->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    m_cards->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_cards->setContextMenuPolicy(Qt::CustomContextMenu);
    m_cards->setModel(m_proxy);

    auto* delegate = new ServerCardDelegate(this);
    delegate->background = [this](const QModelIndex& index, const QSize& size, qreal dpr) {
        return background(index.data(AuraServers::AddressRole).toString(), size, dpr);
    };
    delegate->canJoin = [this] { return m_canJoin; };
    const auto join = [this](const QModelIndex& index) {
        if (m_canJoin) {
            emit joinRequested(index.data(AuraServers::AddressRole).toString());
        }
    };
    delegate->onJoin = join;
    m_cards->setItemDelegate(delegate);

    connect(m_cards, &QAbstractItemView::doubleClicked, this, join);
    connect(m_cards, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
        const auto index = m_cards->indexAt(pos);
        if (!index.isValid()) {
            return;
        }
        // The list can be reset while the menu is open
        const auto address = index.data(AuraServers::AddressRole).toString();
        const auto row = [this, address] {
            for (int i = 0; i < m_servers->rowCount(); i++) {
                if (m_servers->address(i) == address) {
                    return i;
                }
            }
            return -1;
        };
        QMenu menu(this);
        menu.addAction(tr("Join"), this, [this, address] { emit joinRequested(address); })->setEnabled(m_canJoin);
        menu.addAction(tr("Edit"), this, [this, row] {
            if (row() >= 0) {
                showEditor(row());
            }
        })->setEnabled(m_servers->canEdit());
        menu.addAction(tr("Remove"), this, [this, row] {
            if (row() >= 0) {
                removeServer(row());
            }
        })->setEnabled(m_servers->canEdit());
        menu.exec(m_cards->viewport()->mapToGlobal(pos));
    });
}

void AuraServersPage::setCanJoin(bool canJoin)
{
    m_canJoin = canJoin;
    m_cards->viewport()->update();
}

void AuraServersPage::showEditor(int row)
{
    if (!m_servers->canEdit()) {
        CustomMessageBox::selectable(this, tr("Servers"), tr("Close the game first. It would write its own server list over the changes."),
                                     QMessageBox::Information)
            ->exec();
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle(row < 0 ? tr("Add Server") : tr("Edit Server"));
    dialog.setMinimumWidth(420);
    auto* form = new QFormLayout(&dialog);
    form->setContentsMargins(20, 20, 20, 20);
    form->setSpacing(12);
    auto* name = new QLineEdit(row < 0 ? QString() : m_servers->name(row));
    name->setPlaceholderText(tr("Minecraft Server"));
    auto* address = new QLineEdit(row < 0 ? QString() : m_servers->address(row));
    address->setPlaceholderText("play.example.net");
    form->addRow(tr("Name"), name);
    form->addRow(tr("Address"), address);
    auto* note = new QLabel(tr("This applies to all of your instances."));
    note->setWordWrap(true);
    form->addRow(note);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    form->addRow(buttons);
    auto* ok = buttons->button(QDialogButtonBox::Ok);
    const auto check = [ok, address] { ok->setEnabled(!address->text().trimmed().isEmpty()); };
    connect(address, &QLineEdit::textChanged, &dialog, check);
    check();
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    (row < 0 ? address : name)->setFocus();

    const auto oldAddress = row < 0 ? QString() : m_servers->address(row);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    const auto newName = name->text().trimmed().isEmpty() ? QStringLiteral("Minecraft Server") : name->text();
    bool done = false;
    if (row < 0) {
        done = m_servers->add(newName, address->text());
    } else {
        // The list may have changed behind the dialog
        for (int i = 0; i < m_servers->rowCount(); i++) {
            if (m_servers->address(i) == oldAddress) {
                done = m_servers->edit(i, newName, address->text());
                break;
            }
        }
    }
    if (!done) {
        CustomMessageBox::selectable(this, tr("Servers"), tr("That did not work. There already is a server with this address, or a game was started."),
                                     QMessageBox::Warning)
            ->exec();
    }
}

void AuraServersPage::removeServer(int row)
{
    const auto address = m_servers->address(row);
    const auto response = CustomMessageBox::selectable(this, tr("Confirm Removal"),
                                                       tr("You are about to remove \"%1\" from all of your instances.\n\n"
                                                          "Are you sure?")
                                                           .arg(address),
                                                       QMessageBox::Warning, QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
                              ->exec();
    if (response != QMessageBox::Yes) {
        return;
    }
    for (int i = 0; i < m_servers->rowCount(); i++) {
        if (m_servers->address(i) == address) {
            m_servers->remove(i);
            break;
        }
    }
}

void AuraServersPage::updateView()
{
    m_views->setCurrentIndex(m_servers->rowCount() == 0 ? 1 : 0);
}

QPixmap AuraServersPage::background(const QString& key, const QSize& size, qreal dpr)
{
    auto biome = m_biomes.find(key);
    if (biome == m_biomes.end()) {
        auto* rng = QRandomGenerator::global();
        // Every biome is used once before any repeats
        if (m_unusedBiomes.isEmpty()) {
            m_unusedBiomes.resize(Aura::BIOME_COUNT);
            std::iota(m_unusedBiomes.begin(), m_unusedBiomes.end(), 0);
        }
        const int kind = m_unusedBiomes.takeAt(rng->bounded(static_cast<int>(m_unusedBiomes.size())));
        biome = m_biomes.insert(key, { kind, rng->generate() });
    }
    auto& pixmap = m_backgrounds[key];
    if (pixmap.size() != size * dpr) {
        pixmap = QPixmap::fromImage(Aura::biome(biome->first, biome->second, size * dpr));
    }
    pixmap.setDevicePixelRatio(dpr);
    return pixmap;
}
