// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QHash>
#include <QPixmap>
#include <QWidget>

class AuraServers;
class QListView;
class QPushButton;
class QStackedWidget;
class ServerProxy;

/// The servers of all instances, shown as cards with a random biome each
class AuraServersPage : public QWidget {
    Q_OBJECT
   public:
    explicit AuraServersPage(AuraServers* servers, QWidget* parent = nullptr);

    /// Whether the play buttons can be used
    void setCanJoin(bool canJoin);

   signals:
    void joinRequested(const QString& address);

   private:
    QWidget* createHeader();
    QWidget* createEmpty();
    void createCards();
    /// Adds a server, if the row is negative
    void showEditor(int row);
    void removeServer(int row);
    void updateView();
    QPixmap background(const QString& key, const QSize& size, qreal dpr);

    AuraServers* m_servers;
    QStackedWidget* m_views = nullptr;
    QListView* m_cards = nullptr;
    ServerProxy* m_proxy = nullptr;
    bool m_canJoin = false;

    QList<int> m_unusedBiomes;
    QHash<QString, std::pair<int, quint32>> m_biomes;
    QHash<QString, QPixmap> m_backgrounds;
};
