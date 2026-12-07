#ifndef SERVER_H
#define SERVER_H

#include <QMainWindow>
#include <QTcpServer>
#include <QThread>
#include <QMap>
#include <QMutex>
#include <QSemaphore>

QT_BEGIN_NAMESPACE
namespace Ui { class Server; }
QT_END_NAMESPACE

class ClientWorker;

// 多线程聊天室服务器：
// - QTcpServer 负责监听，incomingConnection 为每个客户端创建独立线程
// - 每个连接由 ClientWorker 在独立线程中收发，避免阻塞其它客户端
// - 共享的用户列表用 QMutex 保护；QSemaphore 限制最大并发连接数
class Server : public QMainWindow
{
    Q_OBJECT
public:
    explicit Server(QWidget *parent = nullptr);
    ~Server();
    void startListening(quint16 port);   // 供自动化测试调用的启动接口

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onNewConnection();                        // 新连接到来
    void on_startBtn_clicked();
    void on_stopBtn_clicked();
    void onJsonReceived(const QJsonObject &obj, ClientWorker *worker);
    void onClientDisconnected(ClientWorker *worker);
    void appendLog(const QString &text);

private:
    void setupClient(QTcpSocket *socket);             // 为客户端建立工作线程
    void broadcast(const QJsonObject &obj);          // 广播给所有在线客户端
    void broadcastUserList();                        // 广播当前用户列表
    QStringList userList() const;                    // 取用户列表（加锁）

    Ui::Server *ui;
    QTcpServer *m_tcpServer = nullptr;
    quint16 m_port = 2323;
    bool m_running = false;

    // 每个 descriptor 对应一个 工作线程 + 工作对象
    QMap<qintptr, QThread*> m_threads;
    QMap<qintptr, ClientWorker*> m_workers;
    // descriptor -> 昵称（共享数据，读写都要加锁）
    QMap<qintptr, QString> m_users;
    mutable QMutex m_mutex;
    QSemaphore m_slots{30};                          // 最多 30 个并发连接
};

#endif // SERVER_H
