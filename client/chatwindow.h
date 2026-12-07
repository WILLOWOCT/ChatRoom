#ifndef CHATWINDOW_H
#define CHATWINDOW_H

#include <QMainWindow>
#include <QTcpSocket>
#include <QJsonObject>
#include <QCloseEvent>

namespace Ui { class ChatWindow; }

// 聊天客户端主窗口：一个 QTcpSocket 与服务器通讯，
// 收发 JSON 消息（login / message / newuser / userlist / logout / error）。
class ChatWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit ChatWindow(const QString &host, quint16 port, const QString &name,
                        QWidget *parent = nullptr);
    ~ChatWindow();

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onErrorOccurred(QAbstractSocket::SocketError err);
    void on_sendBtn_clicked();
    void on_quitBtn_clicked();
    void on_inputEdit_returnPressed();

private:
    void sendJson(const QJsonObject &obj);
    void handleJson(const QJsonObject &obj);
    void appendMessage(const QString &text, const QString &color = QString());

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    Ui::ChatWindow *ui;
    QTcpSocket *m_socket = nullptr;
    QString m_host;
    quint16 m_port;
    QString m_name;
    QByteArray m_buffer;
    bool m_loggedIn = false;
};

#endif // CHATWINDOW_H
