// SPDX-License-Identifier: GPL-3.0-only
#include "AuraModsPage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QStackedWidget>
#include <QStyledItemDelegate>
#include <QToolButton>
#include <QTreeView>
#include <functional>

#include "AuraModBrowser.h"
#include "AuraWidgets.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "minecraft/mod/Mod.h"
#include "minecraft/mod/ModFolderModel.h"
#include "ui/GuiUtil.h"
#include "ui/dialogs/ResourceDownloadDialog.h"
#include "ui/themes/AuraColors.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui_ExternalResourcesPage.h"

namespace {
constexpr int s_cardHeight = 100;
constexpr int s_cardGap = 10;
constexpr int s_minCardWidth = 320;

/// As many equally wide columns as fit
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

class ModCardDelegate : public QStyledItemDelegate {
   public:
    ModCardDelegate(std::function<Mod&(const QModelIndex&)> mod, QObject* parent) : QStyledItemDelegate(parent), m_mod(std::move(mod))
    {}

    std::function<void(const QModelIndex&)> onToggle;
    std::function<void(const QModelIndex&)> onDelete;

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex&) const override
    {
        const auto* view = qobject_cast<const QListView*>(option.widget);
        return view ? view->gridSize() : QSize(s_minCardWidth, s_cardHeight + s_cardGap);
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        Mod& mod = m_mod(index);
        const auto& colors = AuraColors::scheme();
        const auto card = cardRect(option.rect);
        const bool hover = option.state & QStyle::State_MouseOver;

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setRenderHint(QPainter::SmoothPixmapTransform);
        QPainterPath clip;
        clip.addRoundedRect(card, 8, 8);
        painter->setClipPath(clip);
        painter->fillRect(card, hover ? colors.hover : colors.raised);

        const QRect iconRect(card.topLeft(), QSize(s_cardHeight, s_cardHeight));
        painter->fillRect(iconRect, colors.hover);
        painter->setOpacity(mod.enabled() ? 1.0 : 0.35);
        const auto icon = mod.icon({ 128, 128 });
        if (icon.isNull()) {
            // Repaints through the model once it is loaded
            mod.loadIcon();
            const auto inner = iconRect.adjusted(32, 32, -32, -32);
            Aura::icon("mods", Aura::Role::Faint).paint(painter, inner);
        } else {
            painter->drawPixmap(iconRect, icon);
        }
        painter->setOpacity(1.0);

        const QRect textRect(iconRect.right() + 14, card.top() + 12, card.right() - iconRect.right() - 64, card.height() - 24);
        QFont font = option.font;
        font.setPixelSize(15);
        font.setWeight(QFont::ExtraBold);
        painter->setFont(font);
        painter->setPen(mod.enabled() ? colors.text : colors.faint);
        int y = textRect.top();
        painter->drawText(QRect(textRect.left(), y, textRect.width(), 20), Qt::AlignVCenter,
                          painter->fontMetrics().elidedText(mod.name(), Qt::ElideRight, textRect.width()));
        y += 21;
        font.setPixelSize(11);
        font.setWeight(QFont::Bold);
        painter->setFont(font);
        painter->setPen(colors.dim);
        const auto drawSmall = [&](const QString& text) {
            painter->drawText(QRect(textRect.left(), y, textRect.width(), 16), Qt::AlignVCenter,
                              painter->fontMetrics().elidedText(text, Qt::ElideRight, textRect.width()));
            y += 17;
        };
        if (!mod.authors().isEmpty()) {
            drawSmall(mod.authors().join(", "));
        }
        if (!mod.version().isEmpty()) {
            drawSmall(mod.version());
        }

        const auto trash = deleteRect(card);
        painter->setPen(Qt::NoPen);
        painter->setBrush(colors.accentSoft);
        painter->drawRoundedRect(trash, 5, 5);
        Aura::icon("trash", Aura::Role::Accent).paint(painter, trash.adjusted(6, 6, -6, -6));

        const auto toggle = toggleRect(card);
        painter->setBrush(mod.enabled() ? colors.accent : colors.hover);
        painter->drawRoundedRect(toggle, toggle.height() / 2.0, toggle.height() / 2.0);
        painter->setBrush(mod.enabled() ? colors.accentSoft : colors.faint);
        const int knob = toggle.height() - 4;
        painter->drawEllipse(QRect(mod.enabled() ? toggle.right() - knob - 1 : toggle.left() + 2, toggle.top() + 2, knob, knob));

        if (option.state & QStyle::State_HasFocus) {
            painter->setBrush(Qt::NoBrush);
            painter->setPen(QPen(colors.accent, 1));
            painter->drawRoundedRect(QRectF(card).adjusted(0.5, 0.5, -0.5, -0.5), 8, 8);
        }
        painter->restore();
    }

    bool editorEvent(QEvent* event, QAbstractItemModel* model, const QStyleOptionViewItem& option, const QModelIndex& index) override
    {
        if (event->type() != QEvent::MouseButtonRelease) {
            return QStyledItemDelegate::editorEvent(event, model, option, index);
        }
        const auto* mouse = static_cast<QMouseEvent*>(event);
        if (mouse->button() != Qt::LeftButton) {
            return false;
        }
        const auto card = cardRect(option.rect);
        // Deferred, because both can remove the row while the view is still handling the click
        const QPersistentModelIndex target(index);
        if (toggleRect(card).adjusted(-4, -6, 4, 6).contains(mouse->position().toPoint())) {
            QMetaObject::invokeMethod(this, [this, target] { if (target.isValid()) onToggle(target); }, Qt::QueuedConnection);
            return true;
        }
        if (deleteRect(card).contains(mouse->position().toPoint())) {
            QMetaObject::invokeMethod(this, [this, target] { if (target.isValid()) onDelete(target); }, Qt::QueuedConnection);
            return true;
        }
        return false;
    }

   private:
    static QRect cardRect(const QRect& cell) { return { cell.topLeft(), QSize(cell.width() - s_cardGap, s_cardHeight) }; }
    static QRect deleteRect(const QRect& card) { return { card.right() - 37, card.top() + 11, 27, 27 }; }
    static QRect toggleRect(const QRect& card) { return { card.right() - 45, card.bottom() - 28, 36, 18 }; }

    std::function<Mod&(const QModelIndex&)> m_mod;
};
}  // namespace

AuraModsPage::AuraModsPage(MinecraftInstance* instance, ModFolderModel* model, const QString& versionText, QWidget* parent)
    : ModFolderPage(instance, model, parent)
{
    setFilter("%1 (*.zip *.jar *.litemod *.nilmod)");

    auto* list = takeCentralWidget();

    auto* host = new QWidget;
    auto* layout = new QVBoxLayout(host);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    auto* title = new QLabel(tr("MOD MANAGER"));
    title->setObjectName("auraPageTitle");
    layout->addWidget(title);
    layout->addWidget(createHeader(versionText));

    createCards();
    m_views = new QStackedWidget;
    m_views->addWidget(m_cards);
    m_views->addWidget(Aura::createListPage(list, m_ui->actionsToolbar));
    m_views->addWidget(createEmpty(versionText));
    layout->addWidget(m_views, 1);
    m_pages = new QStackedWidget;
    m_pages->addWidget(host);
    setCentralWidget(m_pages);

    connect(m_model, &QAbstractItemModel::rowsInserted, this, &AuraModsPage::updateView);
    connect(m_model, &QAbstractItemModel::rowsRemoved, this, &AuraModsPage::updateView);
    connect(m_model, &QAbstractItemModel::modelReset, this, &AuraModsPage::updateView);
    connect(m_model, &ResourceFolderModel::updateFinished, this, &AuraModsPage::updateView);
    updateView();
}

QWidget* AuraModsPage::createHeader(const QString& versionText)
{
    auto* header = new QFrame;
    header->setObjectName("auraToolStrip");
    auto* layout = new QHBoxLayout(header);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    const auto addButton = [layout](const QString& text, const char* objectName) {
        auto* button = new QPushButton(text);
        button->setObjectName(objectName);
        button->setFixedHeight(34);
        button->setAutoDefault(false);
        button->setCursor(Qt::PointingHandCursor);
        layout->addWidget(button);
        return button;
    };

    auto* version = addButton(versionText, "auraSmallButton");
    version->setToolTip(tr("Choose another instance"));
    connect(version, &QPushButton::clicked, this, &AuraModsPage::instancesRequested);
    auto* name = addButton(QString(m_instance->name()).replace('&', "&&"), "auraSmallButton");
    name->setToolTip(tr("Choose another instance"));
    connect(name, &QPushButton::clicked, this, &AuraModsPage::instancesRequested);
    connect(addButton(tr("Add Own Mods"), "auraRedButton"), &QPushButton::clicked, m_ui->actionAddItem, &QAction::trigger);

    layout->addStretch();

    auto* filter = new QLineEdit;
    filter->setObjectName("auraLine");
    filter->setPlaceholderText(tr("Search"));
    filter->setFixedHeight(34);
    filter->setMaximumWidth(220);
    filter->hide();
    // The list has the filter, and the cards show what is left of it
    connect(filter, &QLineEdit::textChanged, m_ui->filterEdit, &QLineEdit::setText);
    layout->addWidget(filter);

    auto* search = new QToolButton;
    search->setObjectName("auraIconButton");
    search->setIcon(Aura::icon("search"));
    search->setIconSize({ 20, 20 });
    search->setFixedSize(34, 34);
    search->setCheckable(true);
    search->setCursor(Qt::PointingHandCursor);
    search->setToolTip(tr("Search"));
    search->setAccessibleName(tr("Search"));
    connect(search, &QToolButton::toggled, filter, [filter](bool checked) {
        filter->setVisible(checked);
        if (checked) {
            filter->setFocus();
        } else {
            filter->clear();
        }
    });
    layout->addWidget(search);

    auto* toggle = new QToolButton;
    toggle->setObjectName("auraIconButton");
    toggle->setIcon(Aura::icon("menu"));
    toggle->setIconSize({ 20, 20 });
    toggle->setFixedSize(34, 34);
    toggle->setCursor(Qt::PointingHandCursor);
    toggle->setToolTip(tr("Switch between cards and the detailed list"));
    toggle->setAccessibleName(toggle->toolTip());
    connect(toggle, &QToolButton::clicked, this, [this] {
        m_showList = !m_showList;
        updateView();
    });
    layout->addWidget(toggle);

    connect(addButton(tr("Browse Mods"), "auraRedButton"), &QPushButton::clicked, m_ui->actionDownloadItem, &QAction::trigger);
    return header;
}

void AuraModsPage::browse()
{
    if (m_instance->getPackProfile()->getModLoaders().has_value()) {
        m_ui->actionDownloadItem->trigger();
    }
}

void AuraModsPage::showDownloadDialog()
{
    if (m_browser || m_downloadDialog->getPages().isEmpty()) {
        m_downloadDialog->open();
        return;
    }
    m_browser = m_downloadDialog;
    Aura::arrangeModBrowser(m_browser, { .manageMods = [this] { m_browser->reject(); }, .selectVersion = [this] { emit instancesRequested(); } });
    connect(m_browser, &QDialog::finished, this, [this, dialog = m_browser.data()] {
        m_pages->removeWidget(dialog);
        m_browser = nullptr;
        emit browsingChanged(false);
    });
    m_pages->addWidget(m_browser);
    m_pages->setCurrentWidget(m_browser);
    m_browser->show();
    emit browsingChanged(true);
}

bool AuraModsPage::apply()
{
    if (m_browser && !m_browser->getTasks().isEmpty()) {
        m_browser->reject();
        return m_browser == nullptr;
    }
    return true;
}

QWidget* AuraModsPage::createEmpty(const QString& versionText)
{
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setSpacing(22);
    layout->addStretch();
    auto* text = Aura::createLabel(tr("No mods added for %1, visit the mod store to add some!").arg(versionText), "auraEmpty");
    text->setAlignment(Qt::AlignCenter);
    text->setWordWrap(true);
    layout->addWidget(text);
    auto* browse = new QPushButton(tr("Browse %1 Mods").arg(versionText));
    browse->setObjectName("auraRedButton");
    browse->setCursor(Qt::PointingHandCursor);
    connect(browse, &QPushButton::clicked, m_ui->actionDownloadItem, &QAction::trigger);
    layout->addWidget(browse, 0, Qt::AlignHCenter);
    layout->addStretch();
    return page;
}

void AuraModsPage::updateView()
{
    m_views->setCurrentIndex(m_showList ? 1 : m_model->empty() ? 2 : 0);
}

void AuraModsPage::createCards()
{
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
    m_cards->setModel(m_filterModel);
    m_cards->setModelColumn(ModFolderModel::NameColumn);

    auto* delegate = new ModCardDelegate([this](const QModelIndex& index) -> Mod& {
        return m_model->at(m_filterModel->mapToSource(index).row());
    }, this);
    delegate->onToggle = [this](const QModelIndex& index) {
        selectMod(index);
        itemActivated(index);
    };
    delegate->onDelete = [this](const QModelIndex& index) {
        const QPersistentModelIndex target(index);
        const auto& mod = m_model->at(m_filterModel->mapToSource(index).row());
        // Folders are asked about in removeItem()
        if (!mod.fileinfo().isDir()) {
            const auto response = CustomMessageBox::selectable(this, tr("Confirm Removal"),
                                                               tr("You are about to remove \"%1\".\n"
                                                                  "It will be sent to your %2 if possible - if not it will be permanently "
                                                                  "gone!\n\n"
                                                                  "Are you sure?")
                                                                   .arg(mod.name(), GuiUtil::trashName()),
                                                               QMessageBox::Warning, QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
                                      ->exec();
            if (response != QMessageBox::Yes || !target.isValid()) {
                return;
            }
        }
        selectMod(target);
        removeItem();
    };
    m_cards->setItemDelegate(delegate);

    connect(m_cards, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
        const auto index = m_cards->indexAt(pos);
        if (!index.isValid()) {
            return;
        }
        selectMod(index);
        auto* menu = m_ui->actionsToolbar->createContextMenu(this, tr("Context menu"));
        menu->exec(m_cards->viewport()->mapToGlobal(pos));
        delete menu;
    });
    const auto repaint = [this] { m_cards->viewport()->update(); };
    connect(m_model, &ResourceFolderModel::iconChanged, m_cards, repaint);
    connect(m_model, &ResourceFolderModel::parseFinished, m_cards, repaint);
    connect(m_model, &QAbstractItemModel::dataChanged, m_cards, repaint);
}

// All the actions work on what is selected in the regular list
void AuraModsPage::selectMod(const QModelIndex& index)
{
    m_ui->treeView->selectionModel()->setCurrentIndex(index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
}
