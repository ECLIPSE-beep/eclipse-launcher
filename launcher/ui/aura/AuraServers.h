// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QAbstractListModel>
#include <QIcon>
#include <QTimer>
#include <optional>

#include "tasks/Task.h"

/**
 * The servers of all instances as one list, without duplicate addresses.
 *
 * Every instance gets the servers it does not have yet. Their lists are only ever changed while the instance is not running, and
 * nothing else in them is touched. A copy of the original list is kept next to it.
 */
class AuraServers : public QAbstractListModel {
    Q_OBJECT
   public:
    enum Roles { AddressRole = Qt::UserRole, PlayersRole, MotdRole, MotdPlainRole, CustomNameRole };

    explicit AuraServers(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    /// Display is the name to show, Players is empty while unknown and negative while offline
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    /// Not while a game is running, because it would write its own list over the change
    bool canEdit() const;
    QString name(int row) const { return m_servers.at(row).name; }
    QString address(int row) const { return m_servers.at(row).address; }
    /// Returns false if there is such a server already
    bool add(const QString& name, const QString& address);
    bool edit(int row, const QString& name, const QString& address);
    void remove(int row);

    void ping();
    /// Reads the lists of all instances again, and adds what is missing
    void sync();

   private:
    struct Server {
        QString name;
        QString address;
        QIcon icon;
        std::optional<int> players;
        QString motd;
        QString motdPlain;
        QIcon serverIcon;
    };
    static QString key(const QString& address);
    int find(const QString& key) const;
    void watchInstances();
    void pingFinished(const QString& key, int players, const QJsonObject& status);

    QList<Server> m_servers;
    QTimer m_syncTimer;
    Task::Ptr m_pings;
};
