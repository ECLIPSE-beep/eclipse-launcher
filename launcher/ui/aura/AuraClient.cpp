// SPDX-License-Identifier: GPL-3.0-only
#include "AuraClient.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QVersionNumber>

#include "Application.h"
#include "FileSystem.h"
#include "InstanceList.h"
#include "archive/ArchiveReader.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"

namespace {
/// The mod in a mods folder, also if it is turned off
QFileInfo installedMod(MinecraftInstance* instance)
{
    const auto files = QDir(instance->modsRoot()).entryInfoList({ "eclipseclient-*.jar", "eclipseclient-*.jar.disabled" }, QDir::Files);
    return files.isEmpty() ? QFileInfo() : files.first();
}

QVersionNumber versionOf(const QString& fileName)
{
    static const QRegularExpression s_version("^eclipseclient-(\\d+(?:\\.\\d+)*)\\.jar");
    return QVersionNumber::fromString(s_version.match(fileName).captured(1));
}
}  // namespace

QString Aura::clientPack()
{
    return APPLICATION->getJarPath("eclipse-client.mrpack");
}

QString Aura::clientGameVersion()
{
    static const QString s_version = [] {
        MMCZip::ArchiveReader reader(clientPack());
        const auto index = reader.readFile("modrinth.index.json");
        return index ? QJsonDocument::fromJson(*index).object()["dependencies"].toObject()["minecraft"].toString() : QString();
    }();
    return s_version;
}

MinecraftInstance* Aura::clientInstance()
{
    auto* instances = APPLICATION->instances();
    for (int i = 0; i < instances->count(); i++) {
        if (installedMod(instances->at(i)).isFile()) {
            return instances->at(i);
        }
    }
    return nullptr;
}

void Aura::updateClientMods()
{
    const auto pack = clientPack();
    if (pack.isEmpty()) {
        return;
    }
    MMCZip::ArchiveReader reader(pack);
    if (auto result = reader.collectFiles(); !result) {
        qWarning() << "Could not read" << pack << result.error();
        return;
    }
    QString path;
    for (const auto& file : reader.getFiles()) {
        if (file.startsWith("overrides/mods/eclipseclient-")) {
            path = file;
        }
    }
    const auto name = QFileInfo(path).fileName();
    const auto version = versionOf(name);
    if (version.isNull()) {
        return;
    }

    auto* instances = APPLICATION->instances();
    for (int i = 0; i < instances->count(); i++) {
        auto* instance = instances->at(i);
        const auto mod = installedMod(instance);
        if (instance->isRunning() || !mod.isFile() || versionOf(mod.fileName()) >= version ||
            instance->getPackProfile()->getComponentVersion("net.minecraft") != clientGameVersion()) {
            continue;
        }
        const auto data = reader.readFile(path);
        if (!data) {
            qWarning() << "Could not read" << path << data.error();
            return;
        }
        const auto target = FS::PathCombine(mod.absolutePath(), name + (mod.fileName().endsWith(".disabled") ? ".disabled" : ""));
        if (auto result = FS::write(target, *data); !result) {
            qWarning() << "Could not update the client mod:" << result.error();
            continue;
        }
        QFile::remove(mod.absoluteFilePath());
        qDebug() << "Updated the client mod of" << instance->name() << "to" << version.toString();
    }
}
