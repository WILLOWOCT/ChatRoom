#include "server.h"
#include <QApplication>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QCoreApplication::setApplicationName("ChatServer");
    Server w;
    w.show();

    // 自动化测试用：--autostart 启动后自动监听 2323 端口
    if (a.arguments().contains("--autostart"))
        QTimer::singleShot(200, &w, [&w]() { w.startListening(2323); });

    return a.exec();
}
