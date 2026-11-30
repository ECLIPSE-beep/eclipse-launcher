// SPDX-License-Identifier: GPL-3.0-only
#include "AuraServers.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QPixmap>
#include <QRegularExpression>
#include <QSet>
#include <functional>
#include <sstream>

#include <io/stream_reader.h>
#include <io/stream_writer.h>
#include <tag_compound.h>
#include <tag_list.h>
#include <tag_primitive.h>
#include <tag_string.h>

#include "Application.h"
#include "FileSystem.h"
#include "InstanceList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/launch/MinecraftTarget.h"
#include "tasks/ConcurrentTask.h"
#include "ui/pages/instance/ServerPingTask.h"

namespace {
QString listPath(MinecraftInstance* instance)
{
    return FS::PathCombine(instance->gameRoot(), "servers.dat");
}

std::string stringOf(nbt::tag_compound& tag, const std::string& key)
{
    return tag.has_key(key, nbt::tag_type::String) ? static_cast<std::string>(tag.at(key)) : std::string();
}

bool isHidden(nbt::tag_compound& tag)
{
    return tag.has_key("hidden", nbt::tag_type::Byte) && static_cast<int8_t>(tag.at("hidden")) != 0;
}

/// Null if it could not be read. A list that does not exist is an empty one.
std::unique_ptr<nbt::tag_compound> readList(const QString& path)
{
    if (!QFile::exists(path)) {
        auto root = std::make_unique<nbt::tag_compound>();
        root->put("servers", nbt::tag_list(nbt::tag_type::Compound));
        return root;
    }
    try {
        auto data = FS::read(path);
        if (!data) {
            return nullptr;
        }
        std::istringstream stream(std::string(data.value().constData(), data.value().size()));
        auto root = nbt::io::read_compound(stream).second;
        if (!root) {
            return nullptr;
        }
        if (!root->has_key("servers")) {
            root->put("servers", nbt::tag_list(nbt::tag_type::Compound));
        }
        // An empty list has no usable type
        auto& list = root->at("servers").as<nbt::tag_list>();
        if (list.size() == 0) {
            root->put("servers", nbt::tag_list(nbt::tag_type::Compound));
        } else if (list.el_type() != nbt::tag_type::Compound) {
            return nullptr;
        }
        return root;
    } catch (...) {
        qWarning() << "Failed to read server list" << path;
        return nullptr;
    }
}

bool writeList(const QString& path, nbt::tag_compound& root)
{
    const QString backup = path + ".12hr-backup";
    if (QFile::exists(path) && !QFile::exists(backup) && !QFile::copy(path, backup)) {
        qWarning() << "Not changing" << path << "without a backup";
        return false;
    }
    try {
        std::ostringstream stream;
        nbt::io::write_tag("", root, stream);
        const auto data = stream.str();
        if (auto result = FS::write(path, QByteArray(data.data(), static_cast<qsizetype>(data.size()))); !result) {
            qWarning() << "Failed to write server list" << path << result.error();
            return false;
        }
        return true;
    } catch (...) {
        qWarning() << "Failed to write server list" << path;
        return false;
    }
}

/// Calls change for the list of every instance that is not running, and saves those where it returns true
void changeLists(const std::function<bool(nbt::tag_compound&)>& change)
{
    auto* instances = APPLICATION->instances();
    for (int i = 0; i < instances->count(); i++) {
        auto* instance = instances->at(i);
        if (instance->isRunning()) {
            continue;
        }
        const auto path = listPath(instance);
        auto root = readList(path);
        try {
            if (root && change(*root)) {
                writeList(path, *root);
            }
        } catch (...) {
            qWarning() << "Unexpected contents in server list" << path;
        }
    }
}

struct MotdStyle {
    QString color;
    bool bold = false;
    bool italic = false;
    bool underlined = false;
    bool strikethrough = false;
};

struct MotdRun {
    QString text;
    MotdStyle style;
};

QString motdColor(const QString& name)
{
    static const QHash<QString, QString> s_colors{
        { "black", "#000000" },      { "dark_blue", "#0000aa" },   { "dark_green", "#00aa00" }, { "dark_aqua", "#00aaaa" },
        { "dark_red", "#aa0000" },   { "dark_purple", "#aa00aa" }, { "gold", "#ffaa00" },       { "gray", "#aaaaaa" },
        { "dark_gray", "#555555" },  { "blue", "#5555ff" },        { "green", "#55ff55" },      { "aqua", "#55ffff" },
        { "red", "#ff5555" },        { "light_purple", "#ff55ff" }, { "yellow", "#ffff55" },     { "white", "#ffffff" },
    };
    QColor color(name.startsWith('#') ? name : s_colors.value(name, "#ffffff"));
    // It is shown on a dark picture
    if (color.lightness() < 110) {
        color.setHsl(std::max(0, color.hslHue()), color.hslSaturation(), 150);
    }
    return color.name();
}

/// Text with the old formatting codes
void appendLegacy(const QString& text, MotdStyle style, QList<MotdRun>& runs)
{
    static const QString s_codes = QStringLiteral("0123456789abcdef");
    static const QStringList s_names{ "black", "dark_blue", "dark_green", "dark_aqua", "dark_red",     "dark_purple", "gold",  "gray",
                                      "dark_gray", "blue",  "green",      "aqua",      "red",          "light_purple", "yellow", "white" };
    const auto base = style;
    QString current;
    for (qsizetype i = 0; i < text.size(); i++) {
        if (text.at(i) != QChar(0xA7) || i + 1 >= text.size()) {
            current += text.at(i);
            continue;
        }
        if (!current.isEmpty()) {
            runs.append({ current, style });
            current.clear();
        }
        const auto code = text.at(++i).toLower();
        if (code == 'x' && i + 12 < text.size()) {
            // §x§r§r§g§g§b§b
            QString hex = "#";
            for (int digit = 0; digit < 6; digit++) {
                hex += text.at(i + 2 + digit * 2);
            }
            i += 12;
            style = {};
            style.color = motdColor(hex);
        } else if (const auto index = s_codes.indexOf(code); index >= 0) {
            style = {};
            style.color = motdColor(s_names.at(index));
        } else if (code == 'l') {
            style.bold = true;
        } else if (code == 'o') {
            style.italic = true;
        } else if (code == 'n') {
            style.underlined = true;
        } else if (code == 'm') {
            style.strikethrough = true;
        } else if (code == 'r') {
            style = base;
        }
    }
    if (!current.isEmpty()) {
        runs.append({ current, style });
    }
}

void appendComponent(const QJsonValue& value, MotdStyle style, QList<MotdRun>& runs, int depth = 0)
{
    // Servers can send anything
    if (depth > 64 || runs.size() > 500) {
        return;
    }
    if (value.isString()) {
        appendLegacy(value.toString(), style, runs);
    } else if (value.isArray()) {
        for (const auto& item : value.toArray()) {
            appendComponent(item, style, runs, depth + 1);
        }
    } else if (value.isObject()) {
        const auto object = value.toObject();
        if (object.contains("color")) {
            style.color = motdColor(object["color"].toString());
        }
        style.bold = object["bold"].toBool(style.bold);
        style.italic = object["italic"].toBool(style.italic);
        style.underlined = object["underlined"].toBool(style.underlined);
        style.strikethrough = object["strikethrough"].toBool(style.strikethrough);
        appendLegacy(object["text"].toString(object["fallback"].toString(object["translate"].toString())), style, runs);
        appendComponent(object["extra"], style, runs, depth + 1);
    }
}

/// Centered messages are full of spaces, so the lines are trimmed, and runs of spaces become one
void parseMotd(const QJsonValue& description, QString& html, QString& plain)
{
    QList<MotdRun> runs;
    appendComponent(description, {}, runs);

    html.clear();
    plain.clear();
    QString pendingSpace;
    for (const auto& run : runs) {
        QString visible;
        for (const auto c : run.text) {
            if (c == '\n') {
                pendingSpace = "\n";
            } else if (c.isSpace()) {
                if (pendingSpace.isEmpty()) {
                    pendingSpace = " ";
                }
            } else {
                if (!plain.isEmpty() || !visible.isEmpty()) {
                    visible += pendingSpace;
                }
                pendingSpace.clear();
                visible += c;
            }
        }
        if (visible.isEmpty()) {
            continue;
        }
        plain += visible;
        QString css = QStringLiteral("color:%1;").arg(run.style.color.isEmpty() ? QStringLiteral("#d8d8d8") : run.style.color);
        if (run.style.bold) {
            css += "font-weight:900;";
        }
        if (run.style.italic) {
            css += "font-style:italic;";
        }
        if (run.style.underlined || run.style.strikethrough) {
            css += QStringLiteral("text-decoration:%1;").arg(run.style.underlined ? "underline" : "line-through");
        }
        html += QStringLiteral("<span style=\"%1\">%2</span>").arg(css, visible.toHtmlEscaped().replace('\n', "<br>"));
    }
}

/// The game gives new servers this name
bool isDefaultName(const QString& name)
{
    static const QStringList s_names{ "", "minecraft server", "servidor de minecraft", "servidor do minecraft", "servidor minecraft" };
    return s_names.contains(name.trimmed().toLower());
}
}  // namespace

AuraServers::AuraServers(QObject* parent) : QAbstractListModel(parent)
{
    m_syncTimer.setSingleShot(true);
    m_syncTimer.setInterval(600);
    connect(&m_syncTimer, &QTimer::timeout, this, &AuraServers::sync);
    connect(APPLICATION->instances(), &QAbstractItemModel::rowsInserted, this, &AuraServers::watchInstances);
    connect(APPLICATION->instances(), &QAbstractItemModel::modelReset, this, &AuraServers::watchInstances);
    connect(APPLICATION->instances(), &QAbstractItemModel::rowsRemoved, &m_syncTimer, qOverload<>(&QTimer::start));
    watchInstances();
}

void AuraServers::watchInstances()
{
    auto* instances = APPLICATION->instances();
    for (int i = 0; i < instances->count(); i++) {
        // The game may have changed its list
        connect(instances->at(i), &BaseInstance::runningStatusChanged, &m_syncTimer, qOverload<>(&QTimer::start), Qt::UniqueConnection);
    }
    m_syncTimer.start();
}

QString AuraServers::key(const QString& address)
{
    auto key = address.trimmed().toLower();
    if (key.endsWith(":25565")) {
        key.chop(6);
    }
    while (key.endsWith('.')) {
        key.chop(1);
    }
    return key;
}

int AuraServers::find(const QString& key) const
{
    for (int row = 0; row < m_servers.size(); row++) {
        if (AuraServers::key(m_servers.at(row).address) == key) {
            return row;
        }
    }
    return -1;
}

int AuraServers::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_servers.size());
}

QVariant AuraServers::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_servers.size()) {
        return {};
    }
    const auto& server = m_servers.at(index.row());
    const bool custom = !isDefaultName(server.name);
    switch (role) {
        case Qt::DisplayRole:
            return custom ? server.name : !server.motdPlain.isEmpty() ? server.motdPlain : server.address;
        case Qt::DecorationRole:
            return !server.serverIcon.isNull() ? server.serverIcon : !server.icon.isNull() ? server.icon : QIcon();
        case Qt::ToolTipRole:
            return server.address;
        case AddressRole:
            return server.address;
        case PlayersRole:
            return server.players ? QVariant(*server.players) : QVariant();
        case MotdRole:
            return server.motd;
        case MotdPlainRole:
            return server.motdPlain;
        case CustomNameRole:
            return custom ? server.name : QString();
        default:
            return {};
    }
}

bool AuraServers::canEdit() const
{
    auto* instances = APPLICATION->instances();
    for (int i = 0; i < instances->count(); i++) {
        if (instances->at(i)->isRunning()) {
            return false;
        }
    }
    return true;
}

void AuraServers::sync()
{
    struct List {
        QString path;
        std::unique_ptr<nbt::tag_compound> root;
        QSet<QString> keys;
    };
    std::vector<List> lists;
    QList<Server> servers;
    QHash<QString, nbt::tag_compound> tags;
    QStringList order;

    auto* instances = APPLICATION->instances();
    for (int i = 0; i < instances->count(); i++) {
        auto* instance = instances->at(i);
        // Its list is about to change
        if (instance->isRunning()) {
            continue;
        }
        List list{ listPath(instance), readList(listPath(instance)), {} };
        if (!list.root) {
            continue;
        }
        try {
            for (auto& value : list.root->at("servers").as<nbt::tag_list>()) {
                auto& tag = value.as<nbt::tag_compound>();
                const auto address = QString::fromStdString(stringOf(tag, "ip"));
                const auto id = key(address);
                if (id.isEmpty() || isHidden(tag)) {
                    continue;
                }
                list.keys.insert(id);
                if (tags.contains(id)) {
                    continue;
                }
                tags.insert(id, tag);
                order.append(id);

                Server server;
                // What was pinged is still valid
                if (const int known = find(id); known >= 0) {
                    server = m_servers.at(known);
                }
                server.name = QString::fromStdString(stringOf(tag, "name"));
                server.address = address;
                QPixmap icon;
                if (icon.loadFromData(QByteArray::fromBase64(QByteArray::fromStdString(stringOf(tag, "icon"))))) {
                    server.icon = QIcon(icon);
                }
                servers.append(server);
            }
            lists.push_back(std::move(list));
        } catch (...) {
            qWarning() << "Unexpected contents in server list" << list.path;
        }
    }

    for (auto& list : lists) {
        try {
            bool changed = false;
            for (const auto& id : std::as_const(order)) {
                if (!list.keys.contains(id)) {
                    list.root->at("servers").as<nbt::tag_list>().push_back(nbt::tag_compound(tags.value(id)));
                    changed = true;
                }
            }
            if (changed) {
                writeList(list.path, *list.root);
            }
        } catch (...) {
            qWarning() << "Could not add servers to" << list.path;
        }
    }

    // While everything is running there is nothing to read
    if (lists.empty() && instances->count() > 0) {
        return;
    }
    bool unpinged = false;
    for (const auto& server : std::as_const(servers)) {
        unpinged = unpinged || !server.players;
    }
    beginResetModel();
    m_servers = servers;
    endResetModel();
    if (unpinged) {
        ping();
    }
}

bool AuraServers::add(const QString& name, const QString& address)
{
    if (!canEdit() || key(address).isEmpty() || find(key(address)) >= 0) {
        return false;
    }
    changeLists([&](nbt::tag_compound& root) {
        nbt::tag_compound tag;
        tag.put("name", name.trimmed().toStdString());
        tag.put("ip", address.trimmed().toStdString());
        root.at("servers").as<nbt::tag_list>().push_back(std::move(tag));
        return true;
    });
    sync();
    return true;
}

bool AuraServers::edit(int row, const QString& name, const QString& address)
{
    const auto oldKey = key(this->address(row));
    const int other = find(key(address));
    if (!canEdit() || key(address).isEmpty() || (other >= 0 && other != row)) {
        return false;
    }
    const bool moved = key(address) != oldKey;
    changeLists([&](nbt::tag_compound& root) {
        bool changed = false;
        for (auto& value : root.at("servers").as<nbt::tag_list>()) {
            auto& tag = value.as<nbt::tag_compound>();
            if (!isHidden(tag) && key(QString::fromStdString(stringOf(tag, "ip"))) == oldKey) {
                tag.put("name", name.trimmed().toStdString());
                tag.put("ip", address.trimmed().toStdString());
                if (moved) {
                    tag.erase("icon");
                }
                changed = true;
            }
        }
        return changed;
    });
    if (moved) {
        m_servers[row].players.reset();
    }
    sync();
    return true;
}

void AuraServers::remove(int row)
{
    if (!canEdit()) {
        return;
    }
    const auto id = key(address(row));
    changeLists([&](nbt::tag_compound& root) {
        nbt::tag_list kept(nbt::tag_type::Compound);
        bool changed = false;
        for (auto& value : root.at("servers").as<nbt::tag_list>()) {
            auto& tag = value.as<nbt::tag_compound>();
            if (!isHidden(tag) && key(QString::fromStdString(stringOf(tag, "ip"))) == id) {
                changed = true;
            } else {
                kept.push_back(nbt::tag_compound(tag));
            }
        }
        if (changed) {
            root.put("servers", std::move(kept));
        }
        return changed;
    });
    sync();
}

void AuraServers::ping()
{
    auto* pings = new ConcurrentTask(tr("Get servers status"), 6);
    for (const auto& server : std::as_const(m_servers)) {
        const auto target = MinecraftTarget::parse(server.address, false);
        auto* task = new ServerPingTask(target.address, target.port);
        pings->addTask(Task::Ptr(task));
        connect(task, &Task::finished, this,
                [this, task, id = key(server.address)] { pingFinished(id, task->m_outputOnlinePlayers, task->m_outputStatus); });
    }
    // The old ones still finish on their own, nothing else refers to them
    auto old = std::move(m_pings);
    m_pings.reset(pings);
    if (old) {
        connect(old.get(), &Task::finished, this, [old] {}, Qt::SingleShotConnection);
    }
    pings->start();
}

void AuraServers::pingFinished(const QString& id, int players, const QJsonObject& status)
{
    const int row = find(id);
    if (row < 0) {
        return;
    }
    auto& server = m_servers[row];
    server.players = players;
    if (players >= 0) {
        parseMotd(status["description"], server.motd, server.motdPlain);
        static const QString s_prefix = QStringLiteral("data:image/png;base64,");
        const auto favicon = status["favicon"].toString();
        QPixmap icon;
        if (favicon.startsWith(s_prefix) && icon.loadFromData(QByteArray::fromBase64(favicon.mid(s_prefix.size()).toLatin1()))) {
            server.serverIcon = QIcon(icon);
        }
    }
    emit dataChanged(index(row), index(row));
}
