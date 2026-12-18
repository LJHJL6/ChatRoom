#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    socket = new QTcpSocket(this);
    connect(socket, &QTcpSocket::connected, this, &MainWindow::onConnected);
    connect(socket, &QTcpSocket::readyRead, this, &MainWindow::onReadyRead);
    connect(socket, &QTcpSocket::disconnected, this, &MainWindow::onDisconnected);

    // 连接失败提示
    connect(socket, &QTcpSocket::errorOccurred, this, [=](){
        ui->chatBrowser->append("【错误】无法连接服务器，请确保服务器已启动！");
    });

    socket->connectToHost("127.0.0.1", 8888);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onConnected()
{
    ui->chatBrowser->append("【系统提示】已成功连接到服务器！");

    // 弹出输入框获取昵称
    bool ok;
    QString name = QInputDialog::getText(this, "登录聊天室", "请输入您的昵称：", QLineEdit::Normal, "用户", &ok);

    if (ok && !name.isEmpty()) {
        myNickname = name;

        // 向服务器发送登录消息
        QJsonObject loginObj;
        loginObj["type"] = "login";
        loginObj["username"] = myNickname;
        socket->write(QJsonDocument(loginObj).toJson());
    } else {
        // 如果用户没填或者点取消，断开连接
        socket->disconnectFromHost();
    }
}

void MainWindow::onDisconnected()
{
    ui->chatBrowser->append("【系统提示】连接已断开！");
}

void MainWindow::onReadyRead()
{
    QByteArray data = socket->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject obj = doc.object();
    QString type = obj["type"].toString();

    if (type == "message") {
        QString sender = obj["sender"].toString();
        QString text = obj["text"].toString();

        // 防重复显示：只显示别人发的消息
        if (sender != myNickname) {
            ui->chatBrowser->append(sender + ": " + text);
        }
    }
    else if (type == "userlist") {
        // 更新右侧列表
        ui->userListWidget->clear();
        QJsonArray users = obj["users"].toArray();
        for (const QJsonValue &val : users) {
            ui->userListWidget->addItem(val.toString());
        }
    }
}

void MainWindow::on_sendButton_clicked()
{
    QString msg = ui->inputLineEdit->text();
    if (msg.isEmpty()) return;

    QJsonObject obj;
    obj["type"] = "message";
    obj["sender"] = myNickname;
    obj["text"] = msg;

    socket->write(QJsonDocument(obj).toJson());

    // 自己界面回显
    ui->chatBrowser->append(myNickname + " (我): " + msg);

    ui->inputLineEdit->clear();
}

void MainWindow::on_quitButton_clicked()
{
    socket->disconnectFromHost();
    close();
}