#include "ElyByAuthStep.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QUuid>
#include <QUrl>

#include "Application.h"
#include "Logging.h"
#include "net/NetUtils.h"
#include "net/RawHeaderProxy.h"

namespace {

constexpr auto ELYBY_AUTH_URL = "https://authserver.ely.by/auth/authenticate";
constexpr auto ELYBY_REFRESH_URL = "https://authserver.ely.by/auth/refresh";

// The Ely.by access token is a JWT; the payload carries the standard exp claim.
QDateTime expiryFromJwt(const QString& token)
{
    const auto parts = token.split('.');
    if (parts.size() < 2) {
        return {};
    }

    QByteArray payload = parts.at(1).toLatin1();
    payload.replace('-', '+');
    payload.replace('_', '/');
    while (payload.size() % 4 != 0) {
        payload.append('=');
    }

    const auto document = QJsonDocument::fromJson(QByteArray::fromBase64(payload));
    const auto exp = document.object().value("exp");
    if (!exp.isDouble()) {
        return {};
    }
    return QDateTime::fromSecsSinceEpoch(static_cast<qint64>(exp.toDouble()), Qt::UTC);
}

QString apiErrorMessage(const QByteArray& body)
{
    const auto obj = QJsonDocument::fromJson(body).object();
    auto message = obj.value("errorMessage").toString();
    if (message.isEmpty()) {
        message = obj.value("error").toString();
    }
    return message;
}

}  // namespace

ElyByAuthStep::ElyByAuthStep(AccountData* data, bool refresh) : AuthStep(data), m_refresh(refresh) {}

QString ElyByAuthStep::describe()
{
    return m_refresh ? tr("Refreshing the Ely.by session.") : tr("Logging in with an Ely.by account.");
}

void ElyByAuthStep::perform()
{
    auto clientToken = m_data->yggdrasilToken.extra.value("clientToken").toString();
    if (clientToken.isEmpty()) {
        clientToken = QUuid::createUuid().toString(QUuid::Id128);
        m_data->yggdrasilToken.extra["clientToken"] = clientToken;
    }

    QJsonObject payload;
    payload["clientToken"] = clientToken;
    payload["requestUser"] = true;

    QUrl url;
    if (m_refresh) {
        if (m_data->yggdrasilToken.token.isEmpty()) {
            emit finished(AccountTaskState::STATE_FAILED_HARD, tr("The Ely.by session has expired. Please log in again."));
            return;
        }
        payload["accessToken"] = m_data->yggdrasilToken.token;
        url = QUrl(ELYBY_REFRESH_URL);
    } else {
        if (m_data->elyByUsername.isEmpty() || m_data->elyByPassword.isEmpty()) {
            emit finished(AccountTaskState::STATE_FAILED_HARD, tr("Ely.by username and password are required."));
            return;
        }

        QString password = m_data->elyByPassword;
        if (!m_data->elyByTwoFactorToken.isEmpty()) {
            // Ely.by accepts the TOTP token as a suffix of the password.
            password += ":" + m_data->elyByTwoFactorToken;
        }

        QJsonObject agent;
        agent["name"] = "Minecraft";
        agent["version"] = 1;

        payload["username"] = m_data->elyByUsername;
        payload["password"] = password;
        payload["agent"] = agent;
        url = QUrl(ELYBY_AUTH_URL);

        // The credentials are only needed for this request and must never be persisted.
        m_data->elyByPassword.clear();
        m_data->elyByTwoFactorToken.clear();
    }

    const QList<Net::HeaderPair> headers = {
        { "Content-Type", "application/json" },
        { "Accept", "application/json" },
    };

    auto [request, response] = Net::Request::makeByteArray(url, QJsonDocument(payload).toJson(QJsonDocument::Compact));
    m_request = request;
    m_request->addHeaderProxy(std::make_unique<Net::RawHeaderProxy>(headers));
    m_request->enableAutoRetry(true);

    m_task.reset(new NetJob("ElyByAuthStep", APPLICATION->network()));
    m_task->setAskRetry(false);
    m_task->addNetAction(m_request);

    connect(m_task.get(), &Task::finished, this, [this, response] { onRequestDone(response); });

    m_task->start();
}

void ElyByAuthStep::onRequestDone(QByteArray* response)
{
    qCDebug(authCredentials()) << *response;

    const auto error = m_request->error();
    const auto message = apiErrorMessage(*response);

    if (error != QNetworkReply::NoError || !message.isEmpty()) {
        if (!message.isEmpty()) {
            qWarning() << "Ely.by authentication error:" << message;
            if (m_refresh) {
                emit finished(AccountTaskState::STATE_FAILED_HARD,
                              tr("Failed to refresh the Ely.by session: %1").arg(message));
            } else if (message.contains("two factor", Qt::CaseInsensitive)) {
                // Do not mark the account as broken; the user can retry with a TOTP code.
                emit finished(AccountTaskState::STATE_FAILED_SOFT,
                              tr("This Ely.by account is protected by two-factor authentication. Please log in again and enter "
                                 "the current code."));
            } else {
                emit finished(AccountTaskState::STATE_FAILED_HARD, tr("Ely.by login failed: %1").arg(message));
            }
            return;
        }

        qWarning() << "Ely.by auth request failed:" << error << m_request->errorString();
        if (error == QNetworkReply::NoError || !Net::isApplicationError(error)) {
            m_data->networkError = error;
            emit finished(AccountTaskState::STATE_OFFLINE, tr("Failed to contact the Ely.by server: %1").arg(m_request->errorString()));
        } else if (m_refresh) {
            emit finished(AccountTaskState::STATE_FAILED_HARD,
                          tr("Failed to refresh the Ely.by session: %1").arg(m_request->errorString()));
        } else {
            emit finished(AccountTaskState::STATE_FAILED_SOFT,
                          tr("Ely.by authentication request failed: %1").arg(m_request->errorString()));
        }
        return;
    }

    QString errorMessage;
    if (!handleResponse(*response, errorMessage)) {
        emit finished(AccountTaskState::STATE_FAILED_SOFT, errorMessage);
        return;
    }

    emit finished(AccountTaskState::STATE_WORKING, tr("Got the Ely.by access token"));
}

bool ElyByAuthStep::handleResponse(const QByteArray& response, QString& errorMessage)
{
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(response, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        errorMessage = tr("The Ely.by server returned an invalid response.");
        return false;
    }

    const auto obj = document.object();
    const auto accessToken = obj.value("accessToken").toString();
    const auto clientToken = obj.value("clientToken").toString();
    const auto profile = obj.value("selectedProfile").toObject();

    if (accessToken.isEmpty()) {
        errorMessage = tr("The Ely.by server did not return an access token.");
        return false;
    }
    if (profile.value("id").toString().isEmpty() || profile.value("name").toString().isEmpty()) {
        errorMessage = tr("The Ely.by account has no Minecraft profile.");
        return false;
    }

    auto now = QDateTime::currentDateTimeUtc();
    m_data->yggdrasilToken.token = accessToken;
    m_data->yggdrasilToken.issueInstant = now;
    m_data->yggdrasilToken.notAfter = expiryFromJwt(accessToken);
    if (!m_data->yggdrasilToken.notAfter.isValid()) {
        // Ely.by does not document the exact lifetime; tokens are normally valid
        // for about a day, after which /auth/refresh is used.
        m_data->yggdrasilToken.notAfter = now.addSecs(24 * 3600);
    }
    m_data->yggdrasilToken.validity = Validity::Certain;
    if (!clientToken.isEmpty()) {
        m_data->yggdrasilToken.extra["clientToken"] = clientToken;
    }

    m_data->minecraftProfile.id = profile.value("id").toString();
    m_data->minecraftProfile.name = profile.value("name").toString();
    m_data->minecraftProfile.validity = Validity::Assumed;

    // An Ely.by account always represents a playable Minecraft profile; there is
    // no separate ownership/entitlement check in their API.
    m_data->minecraftEntitlement.ownsMinecraft = true;
    m_data->minecraftEntitlement.canPlayMinecraft = true;
    m_data->minecraftEntitlement.validity = Validity::Certain;

    return true;
}

void ElyByAuthStep::abort()
{
    if (m_task) {
        m_task->abort();
    }
}
