#ifndef CLIENTWORKER_H
#define CLIENTWORKER_H

#include <QObject>
#include <QTcpSocket>
#include <QJsonObject>

// 每个客户端连接由一个 ClientWorker 对象处理，该对象被移入独立线程运行。
// 只负责本连接的收发与 JSON 解码，不直接访问共享用户列表，
// 而是通过信号把解析好的 JSON 上报给主线程中的 Server 统一处理（线程安全）。
class ClientWorker : public QObject
{
    Q_OBJECT
public:
    explicit ClientWorker(QTcpSocket *socket, QObject *parent = nullptr);

signals:
    void jsonReceived(const QJsonObject &obj);   // 收到一条完整 JSON
    void clientDisconnected();                   // 客户端断开
    void logMessage(const QString &text);        // 请求写日志（跨线程）

public slots:
    void init();                                  // 线程启动后连接 socket 信号
    void sendJson(const QJsonObject &obj);        // 向本客户端发 JSON（跨线程调用）
    void closeSocket();

private slots:
    void onReadyRead();
    void onDisconnected();
    void onErrorOccurred(QAbstractSocket::SocketError err);

private:
    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;                          // 粘包处理：按 '\n' 分隔
};

#endif // CLIENTWORKER_H
