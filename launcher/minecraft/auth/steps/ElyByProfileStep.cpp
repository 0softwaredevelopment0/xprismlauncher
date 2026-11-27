#include "ElyByProfileStep.h"

#include <QNetworkReply>
#include <QUrl>

#include "Application.h"
#include "minecraft/auth/Parsers.h"
#include "net/NetUtils.h"
#include "net/RawHeaderProxy.h"

namespace {
// Ely.by exposes the texture profile under /session/profile, not under the
// Mojang-style /session/minecraft/profile path.
constexpr auto ELYBY_PROFILE_URL = "https://authserver.ely.by/session/profile/";
}

ElyByProfileStep::ElyByProfileStep(AccountData* data) : AuthStep(data) {}

QString ElyByProfileStep::describe()
{
    return tr("Fetching the Ely.by profile.");
}

void ElyByProfileStep::perform()
{
    if (m_data->minecraftProfile.id.isEmpty()) {
        emit finished(AccountTaskState::STATE_FAILED_SOFT, tr("The Ely.by account has no profile UUID."));
        return;
    }

    QUrl url(QString("%1%2?unsigned=false").arg(ELYBY_PROFILE_URL, m_data->minecraftProfile.id));

    const QList<Net::HeaderPair> headers = {
        { "Accept", "application/json" },
    };

    auto [request, response] = Net::Request::makeByteArray(url);
    m_request = request;
    m_request->addHeaderProxy(std::make_unique<Net::RawHeaderProxy>(headers));
    m_request->enableAutoRetry(true);

    m_task.reset(new NetJob("ElyByProfileStep", APPLICATION->network()));
    m_task->setAskRetry(false);
    m_task->addNetAction(m_request);

    connect(m_task.get(), &Task::finished, this, [this, response] { onRequestDone(response); });

    m_task->start();
}

void ElyByProfileStep::onRequestDone(QByteArray* response)
{
    if (m_request->error() != QNetworkReply::NoError) {
        // Authentication already succeeded and we know the profile name/UUID, so a
        // missing texture profile is not fatal. The launcher falls back to the
        // generic account icon.
        qWarning() << "Failed to fetch the Ely.by profile:" << m_request->error() << m_request->errorString();
        m_data->minecraftProfile.validity = Validity::Certain;
        emit finished(AccountTaskState::STATE_WORKING, tr("Could not fetch the Ely.by skin profile"));
        return;
    }

    MinecraftProfile profile;
    if (const auto result = Parsers::parseMinecraftProfileMojang(*response, profile); !result) {
        qWarning() << "Failed to parse the Ely.by profile:" << result.error();
        m_data->minecraftProfile.validity = Validity::Certain;
        emit finished(AccountTaskState::STATE_WORKING, tr("Could not parse the Ely.by skin profile"));
        return;
    }

    m_data->minecraftProfile = std::move(profile);
    emit finished(AccountTaskState::STATE_WORKING, tr("Got the Ely.by profile"));
}
