#ifndef LOGINWIDGET_H
#define LOGINWIDGET_H

#include <QWidget>

namespace Ui { class LoginWidget; }

// 登录窗口：输入服务器 IP / 端口 / 昵称，连接成功后发出信号携带参数
class LoginWidget : public QWidget
{
    Q_OBJECT
public:
    explicit LoginWidget(QWidget *parent = nullptr);
    ~LoginWidget();

signals:
    void loginRequested(const QString &host, quint16 port, const QString &name);

private slots:
    void on_loginBtn_clicked();

private:
    Ui::LoginWidget *ui;
};

#endif // LOGINWIDGET_H
