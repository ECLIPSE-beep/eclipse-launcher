// SPDX-License-Identifier: GPL-3.0-only
#include "AuraModBrowser.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListView>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QStyledItemDelegate>
#include <QVBoxLayout>

#include "AuraWidgets.h"
#include "modplatform/ModIndex.h"
#include "ui/dialogs/ResourceDownloadDialog.h"
#include "ui/pages/modplatform/ResourcePage.h"
#include "ui/themes/AuraColors.h"
#include "ui/widgets/ModFilterWidget.h"
#include "ui/widgets/PageContainer.h"
#include "ui/widgets/ProgressWidget.h"
#include "ui/widgets/ProjectItem.h"
#include "ui_ResourcePage.h"

using ResourceDownload::ResourceDownloadDialog;
using ResourceDownload::ResourcePage;

namespace {
constexpr int s_rowHeight = 98;
constexpr int s_rowGap = 8;

class ModRowDelegate : public QStyledItemDelegate {
   public:
    /// The original one is connected to the page already
    ModRowDelegate(ProjectItemDelegate* original, QObject* parent) : QStyledItemDelegate(parent), m_original(original) {}

    QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const override { return { 0, s_rowHeight + s_rowGap }; }

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        const auto pack = index.data(Qt::UserRole).value<ModPlatform::IndexedPack::Ptr>();
        if (!pack) {
            return;
        }
        const auto& colors = AuraColors::scheme();
        const auto row = rowRect(option.rect);
        const bool hover = option.state & QStyle::State_MouseOver;
        const bool chosen = index.data(Qt::CheckStateRole).toInt() == Qt::Checked;
        const bool installed = index.data(UserDataTypes::INSTALLED).toBool();

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setRenderHint(QPainter::SmoothPixmapTransform);
        QPainterPath clip;
        clip.addRoundedRect(row, 8, 8);
        painter->setClipPath(clip);
        painter->fillRect(row, hover ? colors.hover : colors.raised);

        const QRect iconRect(row.topLeft(), QSize(s_rowHeight, s_rowHeight));
        painter->fillRect(iconRect, colors.hover);
        index.data(Qt::DecorationRole).value<QIcon>().paint(painter, iconRect);

        const int left = iconRect.right() + 15;
        const auto button = buttonRect(row);
        QFont font = option.font;
        const auto setFont = [&](int size, QFont::Weight weight) {
            font.setPixelSize(size);
            font.setWeight(weight);
            painter->setFont(font);
        };

        // Title and author
        setFont(15, QFont::Black);
        const int titleRoom = button.left() - left - 12;
        const auto title = painter->fontMetrics().elidedText(pack->name.toUpper(), Qt::ElideRight, titleRoom);
        const int titleWidth = painter->fontMetrics().horizontalAdvance(title);
        painter->setPen(colors.text);
        painter->drawText(QRect(left, row.top() + 10, titleRoom, 22), Qt::AlignVCenter, title);
        if (!pack->authors.isEmpty() && titleRoom - titleWidth > 60) {
            setFont(11, QFont::ExtraBold);
            painter->setPen(colors.dim);
            painter->drawText(QRect(left + titleWidth + 8, row.top() + 12, titleRoom - titleWidth - 8, 20), Qt::AlignVCenter,
                              painter->fontMetrics().elidedText(QObject::tr("BY %1").arg(pack->authors.first().name.toUpper()),
                                                                Qt::ElideRight, titleRoom - titleWidth - 8));
        }

        setFont(12, QFont::Bold);
        painter->setPen(colors.dim);
        const int width = row.right() - left - 14;
        painter->drawText(QRect(left, row.top() + 38, width, 20), Qt::AlignVCenter,
                          painter->fontMetrics().elidedText(pack->description.simplified(), Qt::ElideRight, width));

        // Versions on the left, categories on the right
        const auto categories = pack->categories.mid(0, 4).join(QStringLiteral("   "));
        const auto elidedCategories = painter->fontMetrics().elidedText(categories, Qt::ElideRight, width / 2);
        painter->drawText(QRect(left, row.bottom() - 30, width, 20), Qt::AlignVCenter | Qt::AlignRight, elidedCategories);
        // Snapshots would fill the whole line
        static const QRegularExpression s_release(QStringLiteral("^\\d+(\\.\\d+)+$"));
        const auto versions = pack->gameVersions.filter(s_release);
        if (!versions.isEmpty()) {
            const int room = width - painter->fontMetrics().horizontalAdvance(elidedCategories) - 20;
            painter->drawText(QRect(left, row.bottom() - 30, room, 20), Qt::AlignVCenter,
                              painter->fontMetrics().elidedText(QObject::tr("Versions: %1").arg(versions.join(' ')),
                                                                Qt::ElideRight, room));
        }

        painter->setPen(Qt::NoPen);
        painter->setBrush(chosen ? colors.accent : installed ? colors.card : colors.accentSoft);
        painter->drawRoundedRect(button, 6, 6);
        setFont(12, QFont::ExtraBold);
        painter->setPen(chosen ? colors.onAccent : installed ? colors.dim : colors.accent);
        painter->drawText(button, Qt::AlignCenter, buttonText(chosen, installed));

        if (chosen || option.state & QStyle::State_Selected) {
            painter->setBrush(Qt::NoBrush);
            painter->setPen(QPen(colors.accent, 1));
            painter->drawRoundedRect(QRectF(row).adjusted(0.5, 0.5, -0.5, -0.5), 8, 8);
        }
        painter->restore();
    }

    bool editorEvent(QEvent* event, QAbstractItemModel*, const QStyleOptionViewItem& option, const QModelIndex& index) override
    {
        if (event->type() != QEvent::MouseButtonRelease && event->type() != QEvent::MouseButtonPress &&
            event->type() != QEvent::MouseButtonDblClick) {
            return false;
        }
        const auto* mouse = static_cast<QMouseEvent*>(event);
        if (mouse->button() != Qt::LeftButton || !buttonRect(rowRect(option.rect)).contains(mouse->position().toPoint())) {
            return false;
        }
        // The other events are swallowed, because a double click toggles the row as well
        if (event->type() == QEvent::MouseButtonRelease) {
            emit m_original->checkboxClicked(index);
        }
        return true;
    }

   private:
    static QString buttonText(bool chosen, bool installed)
    {
        return chosen ? QObject::tr("Selected") : installed ? QObject::tr("Installed") : QObject::tr("Add");
    }
    static QRect rowRect(const QRect& cell) { return { cell.left(), cell.top(), cell.width() - 8, s_rowHeight }; }
    static QRect buttonRect(const QRect& row) { return { row.right() - 96, row.top() + 9, 84, 26 }; }

    ProjectItemDelegate* m_original;
};

void clearFilters(ModFilterWidget* filter)
{
    // What the instance needs, like its version and loader, stays
    QList<QCheckBox*> checked;
    for (const auto* name : { "categoryGroup", "environmentGroup", "releaseGroup", "disclosureGroup" }) {
        if (auto* group = filter->findChild<QWidget*>(name)) {
            for (auto* box : group->findChildren<QCheckBox*>()) {
                if (box->isChecked()) {
                    checked.append(box);
                }
            }
        }
    }
    for (const auto* name : { "hideInstalled", "openSource" }) {
        if (auto* box = filter->findChild<QCheckBox*>(name); box && box->isChecked()) {
            checked.append(box);
        }
    }
    // Only the last one starts a search
    for (qsizetype i = 0; i < checked.size(); i++) {
        if (i + 1 < checked.size()) {
            const QSignalBlocker blocker(filter);
            checked.at(i)->setChecked(false);
        } else {
            checked.at(i)->setChecked(false);
        }
    }
}

void arrangePage(ResourceDownloadDialog* dialog, ResourcePage* page, const Aura::ModBrowserActions& actions)
{
    auto* ui = page->ui();
    delete page->layout();

    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(12);
    root->addWidget(Aura::createLabel(QObject::tr("BROWSE MODS"), "auraPageTitle"));

    // Strip
    auto* strip = Aura::createFrame("auraToolStrip");
    auto* stripLayout = new QHBoxLayout(strip);
    stripLayout->setContentsMargins(0, 0, 0, 0);
    stripLayout->setSpacing(9);
    const auto addButton = [](QLayout* layout, const QString& text, const char* objectName) {
        auto* button = new QPushButton(text);
        button->setObjectName(objectName);
        button->setFixedHeight(36);
        // Enter in the search field must not press it
        button->setAutoDefault(false);
        button->setCursor(Qt::PointingHandCursor);
        layout->addWidget(button);
        return button;
    };
    QObject::connect(addButton(stripLayout, QObject::tr("Manage Mods"), "auraRedButton"), &QPushButton::clicked, page, actions.manageMods);
    for (auto* other : dialog->getPages()) {
        auto* button = addButton(stripLayout, other->displayName(), "auraChoice");
        button->setCheckable(true);
        button->setChecked(other == page);
        QObject::connect(button, &QPushButton::clicked, page, [dialog, button, page, other] {
            button->setChecked(other == page);
            dialog->selectPage(other->id());
        });
    }
    stripLayout->addStretch();
    stripLayout->addWidget(Aura::createLabel(QObject::tr("Sort By"), "auraHint"));
    ui->sortByBox->setObjectName("auraCombo");
    ui->sortByBox->setMinimumWidth(150);
    stripLayout->addWidget(ui->sortByBox);
    ui->searchEdit->setObjectName("auraLine");
    ui->searchEdit->setClearButtonEnabled(true);
    ui->searchEdit->setFixedHeight(36);
    ui->searchEdit->setMinimumWidth(190);
    ui->searchEdit->setMaximumWidth(260);
    stripLayout->addWidget(ui->searchEdit);
    // Clearing with the button is no edit
    QObject::connect(ui->searchEdit, &QLineEdit::textChanged, page, [ui](const QString& text) {
        if (text.isEmpty() && ui->searchEdit->hasFocus()) {
            emit ui->searchEdit->textEdited(text);
        }
    });
    root->addWidget(strip);
    if (auto* progress = page->findChild<ProgressWidget*>()) {
        root->addWidget(progress);
    }

    // Filters
    if (auto* filter = page->findChild<ModFilterWidget*>()) {
        auto* sidebar = Aura::createFrame("auraSidebar");
        auto* sideLayout = new QVBoxLayout(sidebar);
        sideLayout->setContentsMargins(10, 10, 6, 10);
        sideLayout->setSpacing(8);
        QObject::connect(addButton(sideLayout, QObject::tr("Select Version"), "auraSmallButton"), &QPushButton::clicked, page,
                         actions.selectVersion);
        QObject::connect(addButton(sideLayout, QObject::tr("Clear Filters"), "auraRedButton"), &QPushButton::clicked, page,
                         [filter] { clearFilters(filter); });
        ui->splitter->replaceWidget(0, sidebar);
        filter->setParent(sidebar);
        sideLayout->addWidget(filter, 1);
        filter->show();
        filter->setMinimumWidth(0);
        // The longest categories of CurseForge need this much
        sidebar->setFixedWidth(270);
        sidebar->show();
    }
    ui->resourceFilterButton->hide();

    // Results
    auto* original = qobject_cast<ProjectItemDelegate*>(ui->packView->itemDelegate());
    ui->packView->setItemDelegate(new ModRowDelegate(original, page));
    ui->packView->setObjectName("auraCards");
    ui->packView->setFrameShape(QFrame::NoFrame);
    ui->packView->setAlternatingRowColors(false);
    ui->packView->setMouseTracking(true);
    ui->packView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    ui->packDescription->setFrameShape(QFrame::NoFrame);
    ui->packDescription->hide();
    ui->splitter->setHandleWidth(12);
    ui->splitter->setStretchFactor(0, 0);
    ui->splitter->setStretchFactor(1, 3);
    ui->splitter->setStretchFactor(2, 2);
    root->addWidget(ui->splitter, 1);

    // Selected mod
    auto* bar = new QHBoxLayout;
    bar->setSpacing(9);
    auto* details = addButton(bar, QObject::tr("Details"), "auraChoice");
    details->setCheckable(true);
    QObject::connect(details, &QPushButton::toggled, ui->packDescription, &QWidget::setVisible);
    bar->addWidget(ui->label);
    ui->label->setObjectName("auraHint");
    ui->versionSelectionBox->setObjectName("auraCombo");
    ui->versionSelectionBox->setMinimumWidth(220);
    bar->addWidget(ui->versionSelectionBox, 1);
    ui->resourceSelectionButton->setObjectName("auraSmallButton");
    ui->resourceSelectionButton->setFixedHeight(36);
    ui->resourceSelectionButton->setAutoDefault(false);
    bar->addWidget(ui->resourceSelectionButton);
    root->addLayout(bar);
}
}  // namespace

void Aura::arrangeModBrowser(ResourceDownloadDialog* dialog, const ModBrowserActions& actions)
{
    dialog->setWindowModality(Qt::NonModal);
    dialog->setWindowFlags(Qt::Widget);

    for (auto* page : dialog->getPages()) {
        if (auto* resourcePage = dynamic_cast<ResourcePage*>(page)) {
            arrangePage(dialog, resourcePage, actions);
        }
    }
    if (auto* container = dialog->findChild<PageContainer*>()) {
        container->hidePageList();
        container->hideHeader();
    }
    if (auto* buttons = dialog->findChild<QDialogButtonBox*>()) {
        buttons->button(QDialogButtonBox::Help)->hide();
        buttons->button(QDialogButtonBox::Cancel)->hide();
        auto* confirm = buttons->button(QDialogButtonBox::Ok);
        confirm->setObjectName("auraRedButton");
        confirm->setAutoDefault(false);
        confirm->setDefault(false);
        confirm->setIcon({});
        confirm->setFixedHeight(36);
    }
}
