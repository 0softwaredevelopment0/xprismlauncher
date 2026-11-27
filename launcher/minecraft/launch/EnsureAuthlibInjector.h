#pragma once

#include "QObjectPtr.h"
#include "launch/LaunchStep.h"
#include "net/NetJob.h"

/**
 * Makes sure authlib-injector is available locally for Ely.by accounts.
 *
 * authlib-injector is a javaagent that rewrites the Minecraft session server
 * URLs, which is what makes an Ely.by access token usable by the game. It is
 * downloaded on first use instead of being bundled with the launcher
 * (authlib-injector is licensed under AGPL-3.0).
 */
class EnsureAuthlibInjector : public LaunchStep {
    Q_OBJECT

   public:
    explicit EnsureAuthlibInjector(LaunchTask* parent);
    ~EnsureAuthlibInjector() override = default;

    void executeTask() override;

    static QString jarPath();

   private:
    static bool verifyChecksum(const QString& path);

    NetJob::Ptr m_task;
};
