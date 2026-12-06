#ifndef LOGIN_H
#define LOGIN_H

#include <QDialog>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QString>

// The entry screen: log in (or create an account) before playing.
// Accounts are saved with QSettings (works on every OS, no file paths),
// and passwords are stored hashed, never as plain text.
class Login : public QDialog
{
    Q_OBJECT

public:
    explicit Login(QWidget *parent = nullptr);

    QString getUsername() const { return username; }   // who is playing (shown in the HUD)

private slots:
    void onLogin();             // "Log in" button
    void onCreateAccount();     // "Create account" button

private:
    bool checkLogin(const QString &name, const QString &pass) const;
    bool accountExists(const QString &name) const;
    void saveAccount(const QString &name, const QString &pass);
    static QString hashPassword(const QString &pass);
    void showError(const QString &message);
    bool readFields(QString &name, QString &pass);  // false if a field is empty

    QString username;           // set once the login succeeds

    QLineEdit *usernameEdit;
    QLineEdit *passwordEdit;
    QLabel *messageLabel;
    QPushButton *loginButton;
    QPushButton *createButton;
};

#endif // LOGIN_H
