#pragma once

#include <QDialog>

#include "QObjectPtr.h"
#include "minecraft/auth/MinecraftAccount.h"

class QLabel;
class QLineEdit;
class QPushButton;
class AuthFlow;

/**
 * Login dialog for Ely.by accounts.
 *
 * Collects the Ely.by email/nickname, password and an optional two-factor code,
 * then runs the normal AuthFlow for AccountType::ElyBy. The password is only
 * kept in memory for the duration of the request.
 */
class ElyByLoginDialog : public QDialog {
    Q_OBJECT

   public:
    explicit ElyByLoginDialog(QWidget* parent = nullptr);
    ~ElyByLoginDialog() override;

    static MinecraftAccountPtr newAccount(QWidget* parent = nullptr);

   private slots:
    void onLoginClicked();
    void onTaskStatus(const QString& status);
    void onTaskFailed(const QString& reason);
    void onTaskSucceeded();

   private:
    void setBusy(bool busy);

    QLineEdit* m_username = nullptr;
    QLineEdit* m_password = nullptr;
    QLineEdit* m_twoFactor = nullptr;
    QLabel* m_status = nullptr;
    QPushButton* m_loginButton = nullptr;
    QPushButton* m_cancelButton = nullptr;

    MinecraftAccountPtr m_account;
    shared_qobject_ptr<AuthFlow> m_task;
};
