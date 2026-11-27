#include "ElyByLoginDialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "minecraft/auth/AuthFlow.h"

ElyByLoginDialog::ElyByLoginDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("Add Ely.by account"));
    setModal(true);

    auto* layout = new QVBoxLayout(this);

    auto* intro = new QLabel(
        tr("<b>Ely.by account</b><br/>"
           "Sign in with the email or nickname and password of your "
           "<a href=\"https://ely.by\">ely.by</a> account. "
           "Only an access token is stored, never the password."),
        this);
    intro->setWordWrap(true);
    intro->setOpenExternalLinks(true);
    layout->addWidget(intro);

    auto* form = new QFormLayout();
    m_username = new QLineEdit(this);
    m_username->setPlaceholderText(tr("Email or nickname"));
    form->addRow(tr("&Email or nickname:"), m_username);

    m_password = new QLineEdit(this);
    m_password->setEchoMode(QLineEdit::Password);
    m_password->setPlaceholderText(tr("Ely.by password"));
    form->addRow(tr("&Password:"), m_password);

    m_twoFactor = new QLineEdit(this);
    m_twoFactor->setPlaceholderText(tr("Leave empty if two-factor authentication is disabled"));
    form->addRow(tr("&Two-factor code:"), m_twoFactor);

    layout->addLayout(form);

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    m_status->setTextFormat(Qt::RichText);
    layout->addWidget(m_status);

    auto* buttons = new QHBoxLayout();
    buttons->addStretch();
    m_cancelButton = new QPushButton(tr("Cancel"), this);
    m_loginButton = new QPushButton(tr("Log In"), this);
    m_loginButton->setDefault(true);
    buttons->addWidget(m_cancelButton);
    buttons->addWidget(m_loginButton);
    layout->addLayout(buttons);

    connect(m_loginButton, &QPushButton::clicked, this, &ElyByLoginDialog::onLoginClicked);
    connect(m_cancelButton, &QPushButton::clicked, this, [this] {
        if (m_task && m_task->isRunning()) {
            m_task->abort();
        }
        reject();
    });
    connect(m_username, &QLineEdit::returnPressed, this, &ElyByLoginDialog::onLoginClicked);
    connect(m_password, &QLineEdit::returnPressed, this, &ElyByLoginDialog::onLoginClicked);
    connect(m_twoFactor, &QLineEdit::returnPressed, this, &ElyByLoginDialog::onLoginClicked);

    m_username->setFocus();
    resize(460, sizeHint().height());
}

ElyByLoginDialog::~ElyByLoginDialog()
{
    if (m_task && m_task->isRunning()) {
        m_task->abort();
    }
}

void ElyByLoginDialog::setBusy(bool busy)
{
    m_username->setEnabled(!busy);
    m_password->setEnabled(!busy);
    m_twoFactor->setEnabled(!busy);
    m_loginButton->setEnabled(!busy);
    m_cancelButton->setText(busy ? tr("Abort") : tr("Cancel"));
}

void ElyByLoginDialog::onLoginClicked()
{
    if (m_task && m_task->isRunning()) {
        return;
    }

    const auto username = m_username->text().trimmed();
    const auto password = m_password->text();
    const auto twoFactor = m_twoFactor->text().trimmed();

    if (username.isEmpty() || password.isEmpty()) {
        m_status->setText(tr("<font color='#c0392b'>Enter your Ely.by email/nickname and password.</font>"));
        return;
    }

    m_account = MinecraftAccount::createBlankElyBy(username, password, twoFactor);

    m_task.reset(new AuthFlow(m_account->accountData(), AuthFlow::Action::Login));
    connect(m_task.get(), &Task::status, this, &ElyByLoginDialog::onTaskStatus);
    connect(m_task.get(), &Task::failed, this, &ElyByLoginDialog::onTaskFailed);
    connect(m_task.get(), &Task::succeeded, this, &ElyByLoginDialog::onTaskSucceeded);

    setBusy(true);
    m_status->setText(tr("Logging in..."));
    m_task->start();
}

void ElyByLoginDialog::onTaskStatus(const QString& status)
{
    m_status->setText(status);
}

void ElyByLoginDialog::onTaskFailed(const QString& reason)
{
    setBusy(false);
    m_status->setText(QString("<font color='#c0392b'>%1</font>").arg(reason.toHtmlEscaped()));
    if (reason.contains("two-factor", Qt::CaseInsensitive)) {
        m_twoFactor->setFocus();
    } else {
        m_username->setFocus();
        m_username->selectAll();
    }
}

void ElyByLoginDialog::onTaskSucceeded()
{
    m_password->clear();
    m_twoFactor->clear();
    accept();
}

MinecraftAccountPtr ElyByLoginDialog::newAccount(QWidget* parent)
{
    ElyByLoginDialog dialog(parent);
    if (dialog.exec() == QDialog::Accepted) {
        return dialog.m_account;
    }
    return nullptr;
}
