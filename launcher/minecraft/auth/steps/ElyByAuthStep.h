#pragma once

#include "minecraft/auth/AuthStep.h"
#include "net/NetJob.h"
#include "net/Request.h"

/**
 * Authenticates against the Ely.by Yggdrasil-compatible server.
 *
 * In login mode the username/password/two-factor token stored in the runtime
 * fields of AccountData are exchanged for an access token. In refresh mode the
 * persisted access token and client token are used instead, so the password is
 * never stored on disk.
 *
 * Documented at https://docs.ely.by/en/minecraft-auth.html
 */
class ElyByAuthStep : public AuthStep {
    Q_OBJECT

   public:
    explicit ElyByAuthStep(AccountData* data, bool refresh = false);
    virtual ~ElyByAuthStep() noexcept = default;

    void perform() override;

    QString describe() override;

    void abort() override;

   private slots:
    void onRequestDone(QByteArray* response);

   private:
    bool handleResponse(const QByteArray& response, QString& errorMessage);

    bool m_refresh;
    Net::Request::Ptr m_request;
    NetJob::Ptr m_task;
};
