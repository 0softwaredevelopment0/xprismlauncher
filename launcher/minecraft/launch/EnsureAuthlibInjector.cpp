#include "EnsureAuthlibInjector.h"

#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QUrl>

#include "Application.h"
#include "FileSystem.h"
#include "MessageLevel.h"
#include "net/ChecksumValidator.h"
#include "net/NetJob.h"
#include "net/Request.h"

namespace {
// Pinned release: authlib-injector v1.2.8.
constexpr auto AUTHLIB_INJECTOR_VERSION = "1.2.8";
constexpr auto AUTHLIB_INJECTOR_URL =
    "https://github.com/yushijinhun/authlib-injector/releases/download/v1.2.8/authlib-injector-1.2.8.jar";
constexpr auto AUTHLIB_INJECTOR_SHA256 = "9c7f4343e6c82034958ffb48c14a2cb0c85928be7283103ce17da00c6d5a7b10";
}  // namespace

EnsureAuthlibInjector::EnsureAuthlibInjector(LaunchTask* parent) : LaunchStep(parent) {}

QString EnsureAuthlibInjector::jarPath()
{
    return FS::PathCombine(APPLICATION->dataRoot(), "authlib-injector.jar");
}

bool EnsureAuthlibInjector::verifyChecksum(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const auto hash = QCryptographicHash::hash(file.readAll(), QCryptographicHash::Sha256).toHex();
    return hash == QByteArray(AUTHLIB_INJECTOR_SHA256);
}

void EnsureAuthlibInjector::executeTask()
{
    const auto path = jarPath();

    if (QFileInfo::exists(path) && verifyChecksum(path)) {
        emit logLine(tr("Using authlib-injector %1.").arg(AUTHLIB_INJECTOR_VERSION), MessageLevel::Launcher);
        emitSucceeded();
        return;
    }

    if (QFileInfo::exists(path)) {
        emit logLine(tr("The downloaded authlib-injector is invalid; downloading it again."), MessageLevel::Warning);
        QFile::remove(path);
    }

    emit logLine(tr("Downloading authlib-injector %1 for the Ely.by session...").arg(AUTHLIB_INJECTOR_VERSION),
                 MessageLevel::Launcher);

    auto download = Net::Request::makeFile(QUrl(AUTHLIB_INJECTOR_URL), path);
    download->addValidator(new Net::ChecksumValidator(QCryptographicHash::Sha256, QString(AUTHLIB_INJECTOR_SHA256)));

    auto task = makeShared<NetJob>("EnsureAuthlibInjector", APPLICATION->network());
    task->addNetAction(download);
    m_task = task;

    connect(task.get(), &Task::succeeded, this, [this, path] {
        emit logLine(tr("authlib-injector downloaded to %1.").arg(path), MessageLevel::Launcher);
        emitSucceeded();
    });
    connect(task.get(), &Task::failed, this, [this](const QString& reason) {
        emit logLine(tr("Failed to download authlib-injector: %1").arg(reason), MessageLevel::Fatal);
        emitFailed(tr("Could not download authlib-injector, which is required for Ely.by accounts."));
    });
    connect(task.get(), &Task::aborted, this, &EnsureAuthlibInjector::emitAborted);

    task->start();
}
