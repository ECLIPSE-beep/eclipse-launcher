// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "ui/pages/instance/ModFolderPage.h"

class QListView;
class QStackedWidget;

/// The mod page of an instance, shown as cards. The regular list is still there for everything the cards don't do.
class AuraModsPage : public ModFolderPage {
    Q_OBJECT
   public:
    AuraModsPage(MinecraftInstance* instance, ModFolderModel* model, const QString& versionText, QWidget* parent = nullptr);

    /// Asks whether to drop mods that were selected, but not downloaded
    bool apply() override;

    bool isBrowsing() const { return m_browser != nullptr; }
    /// Opens the mod browser, if the instance can have mods
    void browse();

   signals:
    void instancesRequested();
    void browsingChanged(bool browsing);

   protected:
    void showDownloadDialog() override;

   private:
    QWidget* createHeader(const QString& versionText);
    QWidget* createEmpty(const QString& versionText);
    void createCards();
    void updateView();
    void selectMod(const QModelIndex& index);

    QStackedWidget* m_views = nullptr;
    QListView* m_cards = nullptr;
    QPointer<ResourceDownload::ResourceDownloadDialog> m_browser;
    QStackedWidget* m_pages = nullptr;
    bool m_showList = false;
};
