// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <QUrl>
#include <memory>

class QFile;
class QNetworkReply;
class QTemporaryDir;

/// Looks for new versions of the launcher, and installs them when asked to
class AuraUpdater : public QObject {
    Q_OBJECT
   public:
    explicit AuraUpdater(QObject* parent = nullptr);
    ~AuraUpdater() override;

    /// Empty if there is no newer version
    QString version() const { return m_version; }
    QString notes() const { return m_notes; }
    QUrl page() const { return m_page; }
    /// Not if this is neither an AppImage nor was installed by one of the installers, like when running it from the build folder
    bool canInstall() const;
    bool isBusy() const { return m_busy; }

    void check();
    /// Downloads, verifies and installs the new version, and then restarts the launcher
    void install();

   signals:
    void available();
    void progress(qint64 received, qint64 total);
    void failed(const QString& reason);
    /// The launcher has to quit now. The new version starts once it did.
    void restartNeeded();

   private:
    enum class Kind { None, AppImage, Installed, WindowsInstaller };
    static Kind kind();
    void fail(const QString& reason);
    void checked(QNetworkReply* reply);
    void downloaded();
    QString apply();

    QTimer m_timer;
    QString m_version;
    QString m_notes;
    QUrl m_page;
    QUrl m_fileUrl;
    QString m_fileName;
    QString m_sha256;

    bool m_busy = false;
    std::unique_ptr<QTemporaryDir> m_directory;
    std::unique_ptr<QFile> m_file;
    QPointer<QNetworkReply> m_download;
};
