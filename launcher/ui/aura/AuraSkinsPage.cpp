// SPDX-License-Identifier: GPL-3.0-only
#include "AuraSkinsPage.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListView>
#include <QListWidget>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QStyledItemDelegate>
#include <functional>

#include "AuraWidgets.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui/themes/AuraColors.h"
#include "ui_SkinManageDialog.h"

using Aura::createFrame;
using Aura::createLabel;

namespace {
constexpr int s_cardWidth = 156;
constexpr int s_cardHeight = 220;
constexpr int s_cardGap = 10;

QRect cardRect(const QRect& cell)
{
    return { cell.topLeft(), QSize(s_cardWidth, s_cardHeight) };
}

void paintCard(QPainter* painter, const QStyleOptionViewItem& option, const QImage& picture, const QString& name, const QString& details)
{
    const auto& colors = AuraColors::scheme();
    const auto card = cardRect(option.rect);
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(option.state & QStyle::State_Selected ? QPen(colors.accent, 1) : QPen(Qt::NoPen));
    painter->setBrush(option.state & QStyle::State_MouseOver ? colors.raised : colors.card);
    painter->drawRoundedRect(QRectF(card).adjusted(0.5, 0.5, -0.5, -0.5), 8, 8);

    if (!picture.isNull()) {
        const QRect area(card.left() + 10, card.top() + 14, card.width() - 20, card.height() - 72);
        const auto scaled = picture.scaled(area.size(), Qt::KeepAspectRatio, Qt::FastTransformation);
        painter->drawImage(area.center() - scaled.rect().center(), scaled);
    }

    const QRect caption(card.left() + 7, card.bottom() - 47, card.width() - 14, 41);
    painter->setPen(Qt::NoPen);
    painter->setBrush(colors.hover);
    painter->drawRoundedRect(caption, 6, 6);
    QFont font = option.font;
    font.setPixelSize(13);
    font.setWeight(QFont::ExtraBold);
    painter->setFont(font);
    painter->setPen(colors.text);
    const auto text = caption.adjusted(9, 4, -9, -4);
    painter->drawText(QRect(text.left(), text.top(), text.width(), 18), Qt::AlignVCenter,
                      painter->fontMetrics().elidedText(name, Qt::ElideRight, text.width()));
    font.setPixelSize(11);
    font.setWeight(QFont::Bold);
    painter->setFont(font);
    painter->setPen(colors.dim);
    painter->drawText(QRect(text.left(), text.top() + 17, text.width(), 16), Qt::AlignVCenter, details);
}

/// Rows are those of the cape combo box
class CapeCardDelegate : public QStyledItemDelegate {
   public:
    using QStyledItemDelegate::QStyledItemDelegate;

    std::function<QImage(const QModelIndex&)> picture;
    std::function<bool(const QModelIndex&)> isActive;

    QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const override
    {
        return { s_cardWidth + s_cardGap, s_cardHeight + s_cardGap };
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        painter->save();
        paintCard(painter, option, picture(index), index.data().toString(), isActive(index) ? QObject::tr("Active") : QObject::tr("Inactive"));
        painter->restore();
    }
};

class SkinCardDelegate : public QStyledItemDelegate {
   public:
    SkinCardDelegate(std::function<bool(const QString&)> isSlim, QObject* parent)
        : QStyledItemDelegate(parent), m_isSlim(std::move(isSlim))
    {}

    std::function<void(const QModelIndex&)> onDelete;

    QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const override
    {
        return { s_cardWidth + s_cardGap, s_cardHeight + s_cardGap };
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        const auto card = cardRect(option.rect);
        const auto name = index.data().toString();
        auto preview = index.data(Qt::DecorationRole).value<QImage>();
        if (preview.size() == QSize(36, 36)) {
            // The other half is the back
            preview = preview.copy(0, 2, 16, 32);
        }

        painter->save();
        paintCard(painter, option, preview, name, m_isSlim(name) ? QObject::tr("Skin Type: Slim") : QObject::tr("Skin Type: Classic"));

        const auto trash = deleteRect(card);
        painter->setPen(Qt::NoPen);
        painter->setBrush(AuraColors::scheme().accentSoft);
        painter->drawRoundedRect(trash, 5, 5);
        Aura::icon("trash", Aura::Role::Accent).paint(painter, trash.adjusted(6, 6, -6, -6));
        painter->restore();
    }

    bool editorEvent(QEvent* event, QAbstractItemModel* model, const QStyleOptionViewItem& option, const QModelIndex& index) override
    {
        if (event->type() == QEvent::MouseButtonRelease) {
            const auto* mouse = static_cast<QMouseEvent*>(event);
            if (mouse->button() == Qt::LeftButton && deleteRect(cardRect(option.rect)).contains(mouse->position().toPoint())) {
                // Deferred, because it removes the row while the view is still handling the click
                const QPersistentModelIndex target(index);
                QMetaObject::invokeMethod(this, [this, target] { if (target.isValid()) onDelete(target); }, Qt::QueuedConnection);
                return true;
            }
        }
        return QStyledItemDelegate::editorEvent(event, model, option, index);
    }

   private:
    static QRect deleteRect(const QRect& card) { return { card.right() - 33, card.top() + 7, 26, 26 }; }

    std::function<bool(const QString&)> m_isSlim;
};

}  // namespace

AuraSkinsPage::AuraSkinsPage(QWidget* parent, MinecraftAccountPtr account) : SkinManageDialog(parent, account)
{
    setWindowModality(Qt::NonModal);
    setWindowFlags(Qt::Widget);

    // Keep the dialog's widgets and arrange them differently
    m_preview = m_ui->skinLayout->itemAt(0)->widget();
    delete layout();

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(10);

    auto* columns = new QHBoxLayout;
    columns->setSpacing(16);
    root->addLayout(columns, 1);

    auto* left = new QVBoxLayout;
    left->setSpacing(10);
    columns->addLayout(left, 7);

    auto* titleRow = new QHBoxLayout;
    auto* title = createLabel(tr("SKINS"), "auraPageTitle");
    titleRow->addWidget(title);
    titleRow->addStretch();
    auto* pages = new QStackedWidget;
    auto* pageButtons = new QButtonGroup(this);
    for (const auto& text : { tr("Skins"), tr("Capes") }) {
        auto* button = new QPushButton(text);
        button->setObjectName("auraChoice");
        button->setCheckable(true);
        button->setMinimumWidth(80);
        button->setChecked(pageButtons->buttons().isEmpty());
        pageButtons->addButton(button, static_cast<int>(pageButtons->buttons().size()));
        titleRow->addWidget(button);
    }
    connect(pageButtons, &QButtonGroup::idClicked, this, [this, pages, title](int id) {
        pages->setCurrentIndex(id);
        title->setText(id == 0 ? tr("SKINS") : tr("MANAGE MINECRAFT CAPES"));
    });
    left->addLayout(titleRow);
    left->addWidget(pages, 1);

    // Skin library
    auto* skinsPage = new QWidget;
    auto* library = new QVBoxLayout(skinsPage);
    library->setContentsMargins(0, 0, 0, 0);
    library->setSpacing(10);
    auto* strip = createFrame("auraToolStrip");
    auto* stripLayout = new QHBoxLayout(strip);
    stripLayout->setContentsMargins(16, 10, 16, 10);
    stripLayout->setSpacing(10);
    m_ui->urlLine->setObjectName("auraLine");
    m_ui->urlLine->setPlaceholderText(tr("Enter username or skin URL to add"));
    m_ui->urlLine->setFixedHeight(32);
    connect(m_ui->urlLine, &QLineEdit::returnPressed, this, &AuraSkinsPage::importFromLine);
    stripLayout->addWidget(m_ui->urlLine, 1);
    m_ui->openDirBtn->setObjectName("auraSmallButton");
    stripLayout->addWidget(m_ui->openDirBtn);
    m_ui->fileBtn->setObjectName("auraRedButton");
    m_ui->fileBtn->setText(tr("Choose File"));
    m_ui->fileBtn->setMinimumWidth(110);
    stripLayout->addWidget(m_ui->fileBtn);
    library->addWidget(strip);

    auto* list = m_ui->listView;
    list->setObjectName("auraCards");
    list->setStyleSheet({});
    list->setFrameShape(QFrame::NoFrame);
    list->setViewMode(QListView::IconMode);
    list->setMovement(QListView::Static);
    list->setResizeMode(QListView::Adjust);
    list->setFlow(QListView::LeftToRight);
    list->setWrapping(true);
    list->setSpacing(0);
    list->setGridSize({ s_cardWidth + s_cardGap, s_cardHeight + s_cardGap });
    list->setMouseTracking(true);
    list->setEditTriggers(QAbstractItemView::NoEditTriggers);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    // A double click uploads the skin in the dialog, which is too easy to hit on a page
    disconnect(list, &QAbstractItemView::doubleClicked, this, nullptr);
    auto* delegate = new SkinCardDelegate(
        [this](const QString& key) {
            const auto* skin = m_list.skin(key);
            return skin && skin->getModel() == SkinModel::SLIM;
        },
        this);
    delegate->onDelete = [this](const QModelIndex& index) {
        m_ui->listView->setCurrentIndex(index);
        on_action_Delete_Skin_triggered(false);
    };
    list->setItemDelegate(delegate);
    library->addWidget(list, 1);
    pages->addWidget(skinsPage);
    pages->addWidget(createCapes());

    // Selected skin
    auto* details = createFrame("auraCard");
    auto* detailsLayout = new QVBoxLayout(details);
    detailsLayout->setContentsMargins(18, 18, 18, 14);
    detailsLayout->setSpacing(12);

    auto* nameRow = new QHBoxLayout;
    nameRow->addWidget(createLabel(tr("Name"), "auraStrong"));
    nameRow->addStretch();
    m_nameLabel = createLabel({}, "auraStrong");
    nameRow->addWidget(m_nameLabel);
    detailsLayout->addLayout(nameRow);

    auto* typeRow = new QHBoxLayout;
    typeRow->addWidget(createLabel(tr("Skin Type"), "auraStrong"));
    typeRow->addStretch();
    for (auto* button : { m_ui->steveBtn, m_ui->alexBtn }) {
        button->setObjectName("auraChoice");
        button->setCursor(Qt::PointingHandCursor);
        typeRow->addWidget(button);
    }
    detailsLayout->addLayout(typeRow);
    // The radio buttons are no longer in one group box
    auto* group = new QButtonGroup(this);
    group->addButton(m_ui->steveBtn);
    group->addButton(m_ui->alexBtn);

    m_preview->setMinimumSize(240, 160);
    detailsLayout->addWidget(m_preview, 1);

    auto* capeRow = new QHBoxLayout;
    m_ui->elytraCB->setObjectName("auraCheck");
    capeRow->addWidget(m_ui->elytraCB);
    capeRow->addStretch();
    detailsLayout->addLayout(capeRow);

    auto* buttonRow = new QHBoxLayout;
    m_ui->resetBtn->setObjectName("auraSmallButton");
    buttonRow->addWidget(m_ui->resetBtn);
    buttonRow->addStretch();
    if (m_skinPreview) {
        auto* background = new QComboBox;
        background->setObjectName("auraCombo");
        background->addItems({ tr("Panorama"), tr("Checkered") });
        const auto apply = [this](int index) { m_skinPreview->setBackground(index == 0 ? Aura::meadow({ 512, 512 }) : QImage()); };
        connect(background, &QComboBox::currentIndexChanged, this, apply);
        apply(0);
        buttonRow->addWidget(background);
    }
    auto* apply = new QPushButton(tr("Apply"));
    apply->setObjectName("auraRedButton");
    apply->setMinimumWidth(90);
    connect(apply, &QPushButton::clicked, this, &AuraSkinsPage::accept);
    buttonRow->addWidget(apply);
    detailsLayout->addLayout(buttonRow);
    details->setMinimumWidth(330);
    columns->addWidget(details, 3);

    for (auto* widget : std::initializer_list<QWidget*>{ m_ui->urlBtn, m_ui->userBtn, m_ui->buttonBox, m_ui->capeImage, m_ui->modelBox,
                                                         m_ui->capeBox }) {
        widget->hide();
    }
    for (auto* button : findChildren<QPushButton*>()) {
        // Enter must not press any of these
        button->setAutoDefault(false);
        button->setDefault(false);
        button->setCursor(Qt::PointingHandCursor);
    }

    connect(list->selectionModel(), &QItemSelectionModel::currentChanged, this, &AuraSkinsPage::updateName);
    connect(m_ui->steveBtn, &QAbstractButton::toggled, list->viewport(), qOverload<>(&QWidget::update));
    updateName();
}

QWidget* AuraSkinsPage::createCapes()
{
    auto* combo = m_ui->capeCombo;
    auto* list = new QListWidget;
    m_capeList = list;
    list->setObjectName("auraCards");
    list->setFrameShape(QFrame::NoFrame);
    list->setViewMode(QListView::IconMode);
    list->setMovement(QListView::Static);
    list->setResizeMode(QListView::Adjust);
    list->setGridSize({ s_cardWidth + s_cardGap, s_cardHeight + s_cardGap });
    list->setMouseTracking(true);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    for (int i = 0; i < combo->count(); i++) {
        list->addItem(combo->itemText(i));
    }

    auto* delegate = new CapeCardDelegate(this);
    delegate->picture = [this](const QModelIndex& index) {
        auto* skin = getSelectedSkin();
        if (!skin || skin->getPreview().size() != QSize(36, 36)) {
            return QImage();
        }
        // The back of the skin, with the outside of the cape on it
        auto picture = skin->getPreview().copy(20, 2, 16, 32);
        const auto cape = m_capes.value(m_ui->capeCombo->itemData(index.row()).toString());
        if (!cape.isNull()) {
            QPainter painter(&picture);
            painter.drawImage(3, 8, cape.copy(1, 1, 10, 16));
        }
        return picture;
    };
    delegate->isActive = [this](const QModelIndex& index) {
        return m_ui->capeCombo->itemData(index.row()).toString() == m_acct->accountData()->minecraftProfile.currentCape;
    };
    list->setItemDelegate(delegate);

    const auto followCombo = [this](int row) {
        const QSignalBlocker blocker(m_capeList);
        m_capeList->setCurrentRow(row);
        m_capeList->viewport()->update();
    };
    followCombo(combo->currentIndex());
    connect(combo, &QComboBox::currentIndexChanged, this, followCombo);
    connect(list, &QListWidget::currentRowChanged, combo, &QComboBox::setCurrentIndex);
    return list;
}

void AuraSkinsPage::setPreviewVisible(bool visible)
{
    m_preview->setVisible(visible);
}

void AuraSkinsPage::done(int)
{
    updateName();
    m_capeList->viewport()->update();
}

void AuraSkinsPage::importFromLine()
{
    const auto text = m_ui->urlLine->text().trimmed();
    if (text.isEmpty()) {
        return;
    }
    m_ui->urlLine->setText(text);
    if (text.contains("://")) {
        on_urlBtn_clicked();
        return;
    }
    static const QRegularExpression s_username("^[A-Za-z0-9_]{1,25}$");
    if (!s_username.match(text).hasMatch()) {
        CustomMessageBox::selectable(this, tr("Username not found"), tr("'%1' is neither a username nor a URL.").arg(text),
                                     QMessageBox::Warning)
            ->show();
        return;
    }
    on_userBtn_clicked();
}

void AuraSkinsPage::updateName()
{
    m_capeList->viewport()->update();
    const auto current = m_ui->listView->currentIndex();
    if (!current.isValid()) {
        m_nameLabel->setText(tr("No skin selected"));
        return;
    }
    m_nameLabel->setText(current.row() == m_list.getSelectedAccountSkin() ? tr("Current Skin") : current.data().toString());
}
