// SPDX-License-Identifier: GPL-3.0-only
#include "AuraUpdater.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QTemporaryDir>
#include <QVersionNumber>

#include <filesystem>

#include "Application.h"
#include "AuraVersion.h"
#include "settings/SettingsObject.h"

namespace {
constexpr int s_firstCheck = 5 * 1000;
constexpr int s_interval = 6 * 60 * 60 * 1000;
constexpr qint64 s_maxReply = 2 * 1024 * 1024;
constexpr qint64 s_maxFile = 512LL * 1024 * 1024;

QNetworkRequest createRequest(const QUrl& url)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, APPLICATION->getUserAgent());
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(30000);
    return request;
}

QString installedPath()
{
    return QDir::homePath() + "/.local/opt/eclipse-launcher";
}
}  // namespace

AuraUpdater::AuraUpdater(QObject* parent) : QObject(parent)
{
    connect(&m_timer, &QTimer::timeout, this, [this] {
        m_timer.setInterval(s_interval);
        if (APPLICATION->settings()->get("AuraCheckUpdates").toBool()) {
            check();
        }
    });
    m_timer.start(s_firstCheck);
}

AuraUpdater::~AuraUpdater() = default;

AuraUpdater::Kind AuraUpdater::kind()
{
#ifdef Q_OS_WIN
    // Only the installer leaves this behind
    return QFileInfo::exists(QCoreApplication::applicationDirPath() + "/uninstall.exe") ? Kind::WindowsInstaller : Kind::None;
#elif !defined(Q_OS_LINUX)
    return Kind::None;
#else
    const auto appImage = qEnvironmentVariable("APPIMAGE");
    const auto appDir = qEnvironmentVariable("APPDIR");
    // The variables are inherited, so they can also be those of whatever started the launcher
    if (!appImage.isEmpty() && !appDir.isEmpty() && QFileInfo::exists(appImage) &&
        QCoreApplication::applicationDirPath().startsWith(appDir + '/')) {
        return Kind::AppImage;
    }
    const auto installed = QFileInfo(installedPath() + "/bin").canonicalFilePath();
    if (!installed.isEmpty() && QFileInfo(QCoreApplication::applicationDirPath()).canonicalFilePath() == installed) {
        return Kind::Installed;
    }
    return Kind::None;
#endif
}

bool AuraUpdater::canInstall() const
{
    return kind() != Kind::None && m_fileUrl.isValid() && !m_sha256.isEmpty();
}

void AuraUpdater::check()
{
    if (m_busy) {
        return;
    }
    auto* reply = APPLICATION->network()->get(createRequest(QUrl(QString::fromLatin1(Aura::UPDATE_URL))));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        checked(reply);
    });
}

void AuraUpdater::checked(QNetworkReply* reply)
{
    if (reply->error() != QNetworkReply::NoError) {
        // Also while there is no release yet
        qDebug() << "Could not look for launcher updates:" << reply->errorString();
        return;
    }
    const auto root = QJsonDocument::fromJson(reply->read(s_maxReply)).object();
    const auto version = root["tag_name"].toString().remove('v');
    const auto number = QVersionNumber::fromString(version);
    if (number.isNull() || number <= QVersionNumber::fromString(QString::fromLatin1(Aura::VERSION))) {
        return;
    }

    // Whoever can change the answer must not be able to use anything less safe than the answer itself
    const auto scheme = QUrl(QString::fromLatin1(Aura::UPDATE_URL)).scheme();
    const QString suffix = kind() == Kind::AppImage           ? "-linux-x86_64.AppImage"
                           : kind() == Kind::WindowsInstaller ? "-windows-x86_64-Setup.exe"
                                                              : "-linux-x86_64.tar.gz";
    m_fileUrl.clear();
    m_sha256.clear();
    for (const auto& value : root["assets"].toArray()) {
        const auto asset = value.toObject();
        const auto name = asset["name"].toString();
        const auto digest = asset["digest"].toString();
        const QUrl url(asset["browser_download_url"].toString());
        if (name.startsWith("eclipse-launcher-") && name.endsWith(suffix) && digest.startsWith("sha256:") &&
            url.scheme() == scheme) {
            m_fileUrl = url;
            m_fileName = QFileInfo(name).fileName();
            m_sha256 = digest.mid(7).toLower();
            break;
        }
    }
    m_version = version;
    m_notes = root["body"].toString().trimmed();
    m_page = QUrl(root["html_url"].toString());
    if (m_page.scheme() != "https") {
        m_page.clear();
    }
    emit available();
}

void AuraUpdater::fail(const QString& reason)
{
    qWarning() << "Launcher update failed:" << reason;
    m_busy = false;
    m_file.reset();
    m_directory.reset();
    emit failed(reason);
}

void AuraUpdater::install()
{
    if (m_busy || !canInstall()) {
        return;
    }
    m_busy = true;

    // An AppImage is replaced by renaming, which needs the new one in the same place
    const auto appImage = QFileInfo(qEnvironmentVariable("APPIMAGE"));
    m_directory = kind() == Kind::AppImage ? std::make_unique<QTemporaryDir>(appImage.absolutePath() + "/.eclipse-update-XXXXXX")
                                           : std::make_unique<QTemporaryDir>();
    if (!m_directory->isValid()) {
        fail(tr("There is no place to download it to: %1").arg(m_directory->errorString()));
        return;
    }
    m_file = std::make_unique<QFile>(m_directory->filePath(m_fileName));
    if (!m_file->open(QFile::WriteOnly)) {
        fail(m_file->errorString());
        return;
    }

    m_download = APPLICATION->network()->get(createRequest(m_fileUrl));
    connect(m_download, &QNetworkReply::downloadProgress, this, &AuraUpdater::progress);
    connect(m_download, &QNetworkReply::readyRead, this, [this] {
        if (!m_file) {
            return;
        }
        const auto data = m_download->readAll();
        if (m_file->size() + data.size() > s_maxFile || m_file->write(data) != data.size()) {
            m_download->abort();
        }
    });
    connect(m_download, &QNetworkReply::finished, this, &AuraUpdater::downloaded);
}

void AuraUpdater::downloaded()
{
    m_download->deleteLater();
    if (m_download->error() != QNetworkReply::NoError) {
        fail(tr("The download failed: %1").arg(m_download->errorString()));
        return;
    }
    m_file->close();

    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!m_file->open(QFile::ReadOnly) || !hash.addData(m_file.get()) ||
        QString::fromLatin1(hash.result().toHex()) != m_sha256) {
        fail(tr("The downloaded file is not the one that was published. Nothing was changed."));
        return;
    }
    m_file->close();

    const auto problem = apply();
    if (!problem.isEmpty()) {
        fail(problem);
        return;
    }

    if (kind() == Kind::WindowsInstaller) {
        // The installer ends the launcher, replaces it, and offers to start it again
        m_directory->setAutoRemove(false);
        if (QProcess::startDetached(m_file->fileName(), {})) {
            emit restartNeeded();
        } else {
            fail(tr("The installer could not be started."));
        }
        return;
    }

    // It would only wake this launcher up while it is still running
    const auto program = kind() == Kind::AppImage ? qEnvironmentVariable("APPIMAGE") : installedPath() + "/bin/eclipse-launcher";
    QStringList arguments{ "-c",
                           "i=0; while kill -0 \"$1\" 2>/dev/null && [ $i -lt 150 ]; do sleep 0.2; i=$((i+1)); done; shift; exec \"$@\"", "sh",
                           QString::number(QCoreApplication::applicationPid()), program };
    // Starting it with another data folder would not be a restart
    arguments << "--dir" << APPLICATION->dataRoot();
    QProcess::startDetached("/bin/sh", arguments);
    emit restartNeeded();
}

QString AuraUpdater::apply()
{
    const auto path = m_file->fileName();
    if (kind() == Kind::WindowsInstaller) {
        return {};
    }
    if (kind() == Kind::AppImage) {
        if (!QFile::setPermissions(path, QFile::permissions(path) | QFile::ExeOwner | QFile::ExeUser | QFile::ExeGroup | QFile::ExeOther)) {
            return tr("It could not be made executable.");
        }
        std::error_code error;
        std::filesystem::rename(path.toStdString(), qEnvironmentVariable("APPIMAGE").toStdString(), error);
        return error ? QString::fromStdString(error.message()) : QString();
    }

    QProcess process;
    process.setWorkingDirectory(m_directory->path());
    process.start("tar", { "-xzf", path });
    if (!process.waitForFinished(120000) || process.exitCode() != 0) {
        return tr("It could not be unpacked: %1").arg(QString::fromLocal8Bit(process.readAllStandardError()).trimmed());
    }
    const auto folders = QDir(m_directory->path()).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    if (folders.size() != 1 || !QFileInfo::exists(folders.first().filePath() + "/install.sh")) {
        return tr("The downloaded package is not complete.");
    }
    process.start("/bin/sh", { folders.first().filePath() + "/install.sh" });
    if (!process.waitForFinished(120000) || process.exitCode() != 0) {
        return QString::fromLocal8Bit(process.readAllStandardOutput() + process.readAllStandardError()).trimmed();
    }
    return {};
}
