#include "clientworker.h"

ClientWorker::ClientWorker(QTcpSocket *socket, QObject *parent)
    : QObject(parent), m_socket(socket)
{
    if (m_socket) m_socket->setParent(this);   // 移入线程时 socket 随之移动
}

void ClientWorker::init()
{
    // 本函数在工作线程执行，socket 的信号也在此线程内连接
    if (!m_socket) return;
    connect(m_socket, &QTcpSocket::readyRead, this, &ClientWorker::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientWorker::onDisconnected);
    connect(m_socket, &QTcpSocket::errorOccurred, this, &ClientWorker::onErrorOccurred);
    emit logMessage(tr("新的连接接入：%1:%2")
                    .arg(m_socket->peerAddress().toString())
                    .arg(m_socket->peerPort()));
}

void ClientWorker::onReadyRead()
{
    m_buffer.append(m_socket->readAll());
    int idx;
    while ((idx = m_buffer.indexOf('\n')) != -1) {
        QByteArray line = m_buffer.left(idx);
        m_buffer.remove(0, idx + 1);
        if (line.isEmpty()) continue;

        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(line, &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject()) {
            emit logMessage(tr("JSON 解析失败：%1").arg(err.errorString()));
            continue;
        }
        emit jsonReceived(doc.object());
    }
}

void ClientWorker::sendJson(const QJsonObject &obj)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState) return;
    QByteArray data = QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n';
    m_socket->write(data);
    m_socket->flush();
}

void ClientWorker::onDisconnected()
{
    emit clientDisconnected();
}

void ClientWorker::onErrorOccurred(QAbstractSocket::SocketError err)
{
    Q_UNUSED(err)
    emit logMessage(tr("客户端网络错误：%1").arg(m_socket->errorString()));
}

void ClientWorker::closeSocket()
{
    if (m_socket) {
        m_socket->disconnectFromHost();
        m_socket->close();
    }
}
