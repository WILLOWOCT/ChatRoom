#include "chatwindow.h"
#include "ui_chatwindow.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QMessageBox>
#include <QCloseEvent>
#include <QDateTime>

ChatWindow::ChatWindow(const QString &host, quint16 port, const QString &name, QWidget *parent)
    : QMainWindow(parent), ui(new Ui::ChatWindow),
      m_host(host), m_port(port), m_name(name)
{
    ui->setupUi(this);
    setWindowTitle(tr("多线程聊天室 - %1").arg(name));
    ui->titleBar->setText(QString("  %1 的聊天室").arg(name));

    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::connected, this, &ChatWindow::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &ChatWindow::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ChatWindow::onReadyRead);
    connect(m_socket, &QTcpSocket::errorOccurred, this, &ChatWindow::onErrorOccurred);

    appendMessage(tr("正在连接服务器 %1:%2 …").arg(host).arg(port), "#888");
    m_socket->connectToHost(host, port);
}

ChatWindow::~ChatWindow()
{
    if (m_socket && m_socket->state() == QAbstractSocket::ConnectedState)
        sendJson(QJsonObject{{"type", "logout"}});
    delete ui;
}

void ChatWindow::onConnected()
{
    appendMessage(tr("已连接到服务器，正在登录…"), "#2980b9");
    sendJson(QJsonObject{{"type", "login"}, {"username", m_name}});
}

void ChatWindow::onDisconnected()
{
    m_loggedIn = false;
    appendMessage(tr("与服务器断开连接。"), "#c0392b");
    ui->sendBtn->setEnabled(false);
    ui->inputEdit->setEnabled(false);
}

void ChatWindow::onErrorOccurred(QAbstractSocket::SocketError err)
{
    Q_UNUSED(err)
    QString msg = m_socket->errorString();
    appendMessage(tr("连接失败：%1").arg(msg), "#c0392b");
    if (!m_loggedIn)
        QMessageBox::warning(this, tr("连接失败"),
                             tr("无法连接服务器 %1:%2\n%3").arg(m_host).arg(m_port).arg(msg));
}

void ChatWindow::onReadyRead()
{
    m_buffer.append(m_socket->readAll());
    int idx;
    while ((idx = m_buffer.indexOf('\n')) != -1) {
        QByteArray line = m_buffer.left(idx);
        m_buffer.remove(0, idx + 1);
        if (line.isEmpty()) continue;

        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(line, &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject()) continue;
        handleJson(doc.object());
    }
}

void ChatWindow::sendJson(const QJsonObject &obj)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState) return;
    QByteArray data = QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n';
    m_socket->write(data);
    m_socket->flush();
}

void ChatWindow::handleJson(const QJsonObject &obj)
{
    QString type = obj.value("type").toString();

    if (type == "message") {
        appendMessage(QString("%1：%2").arg(obj.value("sender").toString(),
                                            obj.value("text").toString()));
    }
    else if (type == "newuser") {
        QString who = obj.value("username").toString();
        if (who != m_name)
            appendMessage(tr("系统：%1 加入了聊天室").arg(who), "#16a085");
    }
    else if (type == "logout") {
        appendMessage(tr("系统：%1 离开了聊天室").arg(obj.value("username").toString()), "#e67e22");
    }
    else if (type == "userlist") {
        QStringList users;
        QJsonArray arr = obj.value("userlist").toArray();
        for (const QJsonValue &v : arr) users << v.toString();
        ui->userListWidget->clear();
        for (const QString &u : users)
            ui->userListWidget->addItem(u == m_name ? QString("%1 (我)").arg(u) : u);
    }
    else if (type == "error") {
        QMessageBox::warning(this, tr("服务器提示"), obj.value("text").toString());
        if (obj.value("text").toString().contains("昵称"))
            close();   // 昵称重复，关闭窗口退回登录
    }
}

void ChatWindow::appendMessage(const QString &text, const QString &color)
{
    QString html = color.isEmpty()
        ? QString("<div>%1</div>").arg(text.toHtmlEscaped())
        : QString("<div style='color:%1;'>%2</div>").arg(color, text.toHtmlEscaped());
    ui->messageEdit->appendHtml(html);
}

void ChatWindow::on_sendBtn_clicked()
{
    QString text = ui->inputEdit->text().trimmed();
    if (text.isEmpty()) return;
    sendJson(QJsonObject{{"type", "message"}, {"text", text}});
    ui->inputEdit->clear();
    ui->inputEdit->setFocus();
}

void ChatWindow::on_inputEdit_returnPressed()
{
    on_sendBtn_clicked();
}

void ChatWindow::on_quitBtn_clicked()
{
    close();
}

void ChatWindow::closeEvent(QCloseEvent *event)
{
    if (m_socket && m_socket->state() == QAbstractSocket::ConnectedState) {
        sendJson(QJsonObject{{"type", "logout"}});
        m_socket->flush();
        m_socket->disconnectFromHost();
    }
    event->accept();
}
