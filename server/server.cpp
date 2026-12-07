#include "server.h"
#include "ui_server.h"
#include "clientworker.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QCloseEvent>
#include <QDateTime>
#include <QMetaType>

Server::Server(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::Server)
{
    ui->setupUi(this);
    setWindowTitle(tr("多线程聊天室 - 服务器"));
    qRegisterMetaType<QJsonObject>("QJsonObject");   // 跨线程信号参数注册

    ui->portEdit->setText("2323");
    ui->statusLabel->setText(tr("状态：未启动"));
    ui->stopBtn->setEnabled(false);
    ui->logEdit->setReadOnly(true);
    appendLog(tr("服务器就绪，点击“启动服务器”开始监听。"));
}

Server::~Server()
{
    on_stopBtn_clicked();
    delete ui;
}

QStringList Server::userList() const
{
    QMutexLocker locker(&m_mutex);
    return m_users.values();
}

void Server::on_startBtn_clicked()
{
    bool ok = false;
    quint16 port = ui->portEdit->text().toUShort(&ok);
    if (!ok || port == 0) { appendLog(tr("端口无效，请输入 1~65535 的整数。")); return; }
    startListening(port);
}

void Server::startListening(quint16 port)
{
    if (m_running) return;

    m_tcpServer = new QTcpServer(this);
    connect(m_tcpServer, &QTcpServer::newConnection, this, &Server::onNewConnection);

    if (!m_tcpServer->listen(QHostAddress::Any, port)) {
        appendLog(tr("启动失败：%1").arg(m_tcpServer->errorString()));
        m_tcpServer->deleteLater();
        m_tcpServer = nullptr;
        return;
    }

    m_port = port;
    m_running = true;
    ui->startBtn->setEnabled(false);
    ui->stopBtn->setEnabled(true);
    ui->portEdit->setText(QString::number(port));
    ui->portEdit->setReadOnly(true);
    ui->statusLabel->setText(tr("状态：监听端口 %1").arg(port));
    appendLog(tr("服务器已启动，监听端口 %1，等待客户端连接…").arg(port));
}

void Server::on_stopBtn_clicked()
{
    if (!m_running) return;
    m_running = false;

    // 通知所有工作线程关闭 socket
    for (ClientWorker *w : m_workers.values())
        QMetaObject::invokeMethod(w, "closeSocket", Qt::QueuedConnection);

    if (m_tcpServer) {
        m_tcpServer->close();
        m_tcpServer->deleteLater();
        m_tcpServer = nullptr;
    }

    ui->startBtn->setEnabled(true);
    ui->stopBtn->setEnabled(false);
    ui->portEdit->setReadOnly(false);
    ui->statusLabel->setText(tr("状态：已停止"));
    appendLog(tr("服务器已停止，所有客户端已断开。"));

    QMutexLocker locker(&m_mutex);
    m_users.clear();
    m_workers.clear();
    m_threads.clear();
}

void Server::onNewConnection()
{
    while (m_tcpServer && m_tcpServer->hasPendingConnections())
        setupClient(m_tcpServer->nextPendingConnection());
}

void Server::setupClient(QTcpSocket *socket)
{
    if (!m_slots.tryAcquire()) {   // 并发上限
        appendLog(tr("连接数已达上限，拒绝新连接。"));
        if (socket) socket->deleteLater();
        return;
    }
    if (!socket) { m_slots.release(); return; }

    qintptr descriptor = socket->socketDescriptor();
    QThread *thread = new QThread(this);
    ClientWorker *worker = new ClientWorker(socket);   // socket 设为 worker 子对象
    worker->moveToThread(thread);                      // worker 与其 socket 一并移入新线程

    connect(thread, &QThread::started, worker, &ClientWorker::init);
    connect(worker, &ClientWorker::jsonReceived, this, [this, worker](const QJsonObject &obj) {
        onJsonReceived(obj, worker);
    });
    connect(worker, &ClientWorker::clientDisconnected, this, [this, worker]() {
        onClientDisconnected(worker);
    });
    connect(worker, &ClientWorker::logMessage, this, &Server::appendLog);
    connect(thread, &QThread::finished, worker, &QObject::deleteLater);
    connect(worker, &QObject::destroyed, thread, &QThread::quit);
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);

    QMutexLocker locker(&m_mutex);
    m_threads[descriptor] = thread;
    m_workers[descriptor] = worker;
    locker.unlock();

    thread->start();
    appendLog(tr("新线程启动处理客户端 (descriptor=%1)").arg(descriptor));
}

void Server::onJsonReceived(const QJsonObject &obj, ClientWorker *worker)
{
    QString type = obj.value("type").toString();
    QString text = obj.value("text").toString();

    // 反查该 worker 的 descriptor（用于定位用户）
    QMutexLocker locker(&m_mutex);
    qintptr key = 0;
    for (auto it = m_workers.constBegin(); it != m_workers.constEnd(); ++it) {
        if (it.value() == worker) { key = it.key(); break; }
    }
    locker.unlock();

    if (type == "login") {
        QString name = obj.value("username").toString().trimmed();
        if (name.isEmpty()) return;
        {
            QMutexLocker l(&m_mutex);
            if (m_users.values().contains(name)) {   // 昵称重复则拒绝
                QJsonObject r; r["type"] = "error"; r["text"] = tr("昵称已被占用");
                QMetaObject::invokeMethod(worker, "sendJson", Qt::QueuedConnection, Q_ARG(QJsonObject, r));
                return;
            }
            m_users[key] = name;
        }
        appendLog(tr("用户登录：%1").arg(name));

        // 通知所有人有新用户加入
        QJsonObject nu; nu["type"] = "newuser"; nu["username"] = name;
        broadcast(nu);
        broadcastUserList();
    }
    else if (type == "message") {
        if (text.isEmpty()) return;
        QMutexLocker l(&m_mutex);
        QString sender = m_users.value(key, tr("未知"));
        l.unlock();
        appendLog(tr("[%1] %2").arg(sender, text));

        QJsonObject msg;
        msg["type"] = "message";
        msg["sender"] = sender;
        msg["text"] = text;
        broadcast(msg);   // 广播给所有在线成员
    }
    else if (type == "logout") {
        onClientDisconnected(worker);
    }
}

void Server::onClientDisconnected(ClientWorker *worker)
{
    QMutexLocker locker(&m_mutex);
    qintptr key = 0;
    for (auto it = m_workers.constBegin(); it != m_workers.constEnd(); ++it) {
        if (it.value() == worker) { key = it.key(); break; }
    }
    QString name = m_users.value(key);
    m_users.remove(key);
    m_workers.remove(key);
    QThread *thread = m_threads.take(key);
    locker.unlock();

    if (thread) thread->quit();
    m_slots.release();

    if (!name.isEmpty()) {
        appendLog(tr("用户退出：%1").arg(name));
        QJsonObject lo; lo["type"] = "logout"; lo["username"] = name;
        broadcast(lo);
        broadcastUserList();
    }
}

void Server::broadcast(const QJsonObject &obj)
{
    QMutexLocker locker(&m_mutex);
    for (ClientWorker *w : m_workers.values())
        QMetaObject::invokeMethod(w, "sendJson", Qt::QueuedConnection, Q_ARG(QJsonObject, obj));
}

void Server::broadcastUserList()
{
    QJsonObject obj;
    obj["type"] = "userlist";
    QJsonArray arr;
    for (const QString &name : userList()) arr.append(name);
    obj["userlist"] = arr;
    broadcast(obj);
}

void Server::appendLog(const QString &text)
{
    QString ts = QDateTime::currentDateTime().toString("HH:mm:ss");
    ui->logEdit->appendPlainText(QString("[%1] %2").arg(ts, text));
}

void Server::closeEvent(QCloseEvent *event)
{
    on_stopBtn_clicked();
    event->accept();
}
