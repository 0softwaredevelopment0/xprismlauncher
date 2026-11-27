#pragma once

#include "minecraft/auth/AuthStep.h"
#include "net/NetJob.h"
#include "net/Request.h"

/**
 * Fetches the Ely.by session-server profile for the authenticated UUID.
 *
 * The response is in the same format as Mojang's session server, so the
 * existing Mojang profile parser can be reused to obtain the skin/cape URLs.
 */
class ElyByProfileStep : public AuthStep {
    Q_OBJECT

   public:
    explicit ElyByProfileStep(AccountData* data);
    virtual ~ElyByProfileStep() noexcept = default;

    void perform() override;

    QString describe() override;

   private slots:
    void onRequestDone(QByteArray* response);

   private:
    Net::Request::Ptr m_request;
    NetJob::Ptr m_task;
};
