#include <QApplication>
#include "game.h"
#include "login.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Entry screen first: the game only opens after a successful login
    Login login;
    if (login.exec() != QDialog::Accepted)
        return 0;                       // closed the login window: quit

    Game game(login.getUsername());
    game.show();

    return a.exec();
}
