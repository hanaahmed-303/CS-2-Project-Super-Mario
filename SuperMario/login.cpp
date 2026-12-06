#include "leaderboard.h"
#include "login.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QPixmap>
#include <QSettings>
#include <QCryptographicHash>

Login::Login(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Super Mario - Log in");
    setFixedWidth(420);
    setStyleSheet("QDialog { background-color: rgb(92, 148, 252); }"
                  "QLabel { color: white; font-family: 'Courier New'; font-weight: bold; font-size: 15px; }"
                  "QLineEdit { font-size: 15px; padding: 4px; }"
                  "QPushButton { font-family: 'Courier New'; font-weight: bold; font-size: 15px; padding: 6px; }");

    // The Super Mario Bros. logo at the top
    QLabel *logo = new QLabel(this);
    logo->setPixmap(QPixmap(":/images/title_logo.png")
                        .scaledToWidth(360, Qt::FastTransformation));
    logo->setAlignment(Qt::AlignCenter);

    usernameEdit = new QLineEdit(this);
    passwordEdit = new QLineEdit(this);
    passwordEdit->setEchoMode(QLineEdit::Password);     // dots instead of letters

    QFormLayout *form = new QFormLayout;
    form->addRow("USERNAME", usernameEdit);
    form->addRow("PASSWORD", passwordEdit);

    messageLabel = new QLabel(this);
    messageLabel->setAlignment(Qt::AlignCenter);
    messageLabel->setStyleSheet("color: rgb(255, 230, 0);");

    loginButton = new QPushButton("LOG IN", this);
    createButton = new QPushButton("CREATE ACCOUNT", this);
    loginButton->setDefault(true);                      // Enter = log in

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addWidget(loginButton);
    buttons->addWidget(createButton);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(logo);
    layout->addLayout(form);
    layout->addWidget(messageLabel);
    layout->addLayout(buttons);

    connect(loginButton, &QPushButton::clicked, this, &Login::onLogin);
    connect(createButton, &QPushButton::clicked, this, &Login::onCreateAccount);

    QPushButton *leaderboardButton =
        new QPushButton("HIGH SCORES", this);

    layout->addWidget(leaderboardButton);

    connect(leaderboardButton, &QPushButton::clicked,
            this, [this]() {
                Leaderboard::show(this);
            });
}

bool Login::readFields(QString &name, QString &pass)
{
    name = usernameEdit->text().trimmed();
    pass = passwordEdit->text();
    if (name.isEmpty() || pass.isEmpty()) {
        showError("Please fill in both fields");
        return false;
    }
    return true;
}

void Login::onLogin()
{
    QString name, pass;
    if (!readFields(name, pass))
        return;

    if (!checkLogin(name, pass)) {
        showError("Wrong username or password");
        passwordEdit->clear();
        return;
    }

    username = name;
    accept();                   // closes the dialog: exec() returns Accepted
}

void Login::onCreateAccount()
{
    QString name, pass;
    if (!readFields(name, pass))
        return;

    if (accountExists(name)) {
        showError("Username already taken");
        return;
    }

    saveAccount(name, pass);
    username = name;
    accept();                   // a new account goes straight into the game
}

bool Login::checkLogin(const QString &name, const QString &pass) const
{
    QSettings settings("CS2Team", "SuperMario");
    QString saved = settings.value("accounts/" + name).toString();
    return !saved.isEmpty() && saved == hashPassword(pass);
}

bool Login::accountExists(const QString &name) const
{
    QSettings settings("CS2Team", "SuperMario");
    return settings.contains("accounts/" + name);
}

void Login::saveAccount(const QString &name, const QString &pass)
{
    QSettings settings("CS2Team", "SuperMario");
    settings.setValue("accounts/" + name, hashPassword(pass));
}

QString Login::hashPassword(const QString &pass)
{
    // SHA-256: the saved text can't be turned back into the password
    return QCryptographicHash::hash(pass.toUtf8(), QCryptographicHash::Sha256).toHex();
}

void Login::showError(const QString &message)
{
    messageLabel->setText(message);
}
