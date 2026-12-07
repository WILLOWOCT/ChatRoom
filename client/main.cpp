#include "loginwidget.h"
#include "chatwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QCoreApplication::setApplicationName("ChatClient");

    LoginWidget login;
    login.show();

    // 登录成功 → 创建聊天主窗口
    QObject::connect(&login, &LoginWidget::loginRequested, [&](const QString &host,
                     quint16 port, const QString &name) {
        ChatWindow *chat = new ChatWindow(host, port, name);
        chat->setAttribute(Qt::WA_DeleteOnClose);
        chat->show();
        login.hide();
    });

    return a.exec();
}
