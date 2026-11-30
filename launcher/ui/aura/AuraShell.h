// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QList>
#include <QPointer>
#include <QWidget>

#include "AuraOverlay.h"
#include "news/NewsEntry.h"

class AuraNewsCard;
class AuraServers;
class AuraUpdater;
class MinecraftInstance;
class PageContainer;
class QAction;
class QBoxLayout;
class QButtonGroup;
class QHBoxLayout;
class QLabel;
class QMenu;
class QPushButton;
class QStackedWidget;
class QToolButton;
class QVBoxLayout;

/// The whole contents of the main window: title bar with tabs, play page, instance list, and the mods and servers pages.
class AuraShell : public QWidget {
    Q_OBJECT
   public:
    struct Actions {
        QAction* addInstance;
        QAction* settings;
        QAction* launch;
        QAction* kill;
        QAction* editInstance;
        QAction* instanceFolder;
        QAction* skins;
        QAction* manageAccounts;
        QAction* moreNews;
        QAction* repair;
        QAction* licenses;
        /// Listed next to the instance view
        QList<QAction*> instanceActions;
        QMenu* mainMenu;
    };

    AuraShell(Actions actions, QWidget* instanceView, QWidget* parent = nullptr);

    void setInstance(MinecraftInstance* instance);
    void setNews(const QList<NewsEntryPtr>& entries, const QString& message);
    void setAccount(const QString& name, const QPixmap& face);
    void addFooterWidget(QWidget* widget);
    void updatePlayPage();

    /// Closes the embedded instance pages, saving their state. Returns false if a page refused.
    bool closeEmbedded(bool immediately = false, bool force = false);
    /// Goes back to the play page from the mods, skins or servers page
    void leaveEmbedded();
    /// Same, but only from the pages that belong to an instance
    void leaveInstancePages();

   signals:
    void instanceChosen(const QString& id);
    void clientRequested();

   protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

   private:
    enum Tab { Play, Mods, Skins, Servers, Settings };

    QWidget* createTopBar();
    QWidget* createPlayPage();
    QWidget* createInstancesPage(QWidget* instanceView);
    QWidget* createEmbeddedPage();
    QWidget* createSide(QWidget* card);
    QWidget* createLinks();
    QPushButton* createTab(Tab tab, const QString& icon, const QString& text);
    QToolButton* createIconButton(const QString& icon, const QString& text, const char* objectName);

    void showTab(Tab tab);
    void showInstances();
    void openEmbedded(Tab tab);
    PageContainer* createModsPage();
    void showUpdate();
    void showNews(const NewsEntryPtr& entry);
    void loadNewsImage(const QUrl& url, AuraNewsCard* card);
    void joinServer(const QString& address);
    AuraOverlay* showOverlay(const QString& title, AuraOverlay::Placement placement);
    void showAccounts();
    void fillAccounts();
    void showVersions();
    void markTab(Tab tab);
    void applyColors();
    void launchClicked();
    void reloadServers();
    void toggleMaximized();
    Qt::Edges edgesAt(const QPoint& pos) const;

    Actions m_actions;
    QString m_fontFamily;
    QPointer<MinecraftInstance> m_instance;
    AuraServers* m_servers = nullptr;

    QWidget* m_topBar = nullptr;
    QButtonGroup* m_tabs = nullptr;
    QStackedWidget* m_stack = nullptr;
    QWidget* m_playPage = nullptr;
    QWidget* m_instancesPage = nullptr;
    QWidget* m_embeddedPage = nullptr;
    QWidget* m_embeddedCard = nullptr;
    QWidget* m_linksSide = nullptr;
    QVBoxLayout* m_embeddedLayout = nullptr;
    QWidget* m_embeddedEmpty = nullptr;
    QLabel* m_emptyLabel = nullptr;
    QPushButton* m_emptyButton = nullptr;
    QPointer<QWidget> m_embedded;
    Tab m_currentTab = Play;

    QToolButton* m_accountButton = nullptr;
    QPushButton* m_accountChip = nullptr;
    QLabel* m_accountFace = nullptr;
    QLabel* m_accountName = nullptr;
    QToolButton* m_settingsButton = nullptr;
    QPointer<AuraOverlay> m_overlay;
    QPointer<QVBoxLayout> m_accountsLayout;
    QLabel* m_versionLabel = nullptr;
    QLabel* m_instanceLabel = nullptr;
    QPushButton* m_changeButton = nullptr;
    QPushButton* m_launchButton = nullptr;
    QList<QToolButton*> m_bannerButtons;
    QHBoxLayout* m_newsLayout = nullptr;
    QVBoxLayout* m_serversLayout = nullptr;
    QHBoxLayout* m_footer = nullptr;
    AuraUpdater* m_updater = nullptr;
    QPushButton* m_updateButton = nullptr;
};
