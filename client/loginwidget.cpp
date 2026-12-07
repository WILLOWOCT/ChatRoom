#include "loginwidget.h"
#include "ui_loginwidget.h"
#include <QMessageBox>

LoginWidget::LoginWidget(QWidget *parent)
    : QWidget(parent), ui(new Ui::LoginWidget)
{
    ui->setupUi(this);
    setWindowTitle(tr("多线程聊天室 - 登录"));
}

LoginWidget::~LoginWidget()
{
    delete ui;
}

void LoginWidget::on_loginBtn_clicked()
{
    QString host = ui->ipEdit->text().trimmed();
    QString name = ui->nameEdit->text().trimmed();
    bool ok = false;
    quint16 port = ui->portEdit->text().toUShort(&ok);

    if (host.isEmpty() || !ok || port == 0) {
        QMessageBox::warning(this, tr("输入错误"), tr("请填写有效的服务器 IP、端口。"));
        return;
    }
    if (name.isEmpty()) {
        QMessageBox::warning(this, tr("输入错误"), tr("请输入昵称。"));
        return;
    }
    if (name.contains('\n') || name.contains(':')) {
        QMessageBox::warning(this, tr("输入错误"), tr("昵称不能包含换行或冒号。"));
        return;
    }
    emit loginRequested(host, port, name);
}
