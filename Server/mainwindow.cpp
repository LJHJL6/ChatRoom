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

    server = new QTcpServer(this);
    connect(server, &QTcpServer::newConnection, this, &MainWindow::onNewConnection);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_startButton_clicked()
{
    if (server->listen(QHostAddress::Any, 8888)) {
        ui->logBrowser->append("服务器启动成功，正在监听 8888 端口...");
        ui->startButton->setEnabled(false);
        ui->stopButton->setEnabled(true);
    } else {
        ui->logBrowser->append("服务器启动失败！");
    }
}

void MainWindow::on_stopButton_clicked()
{
    for (QTcpSocket *socket : clientSockets) {
        socket->disconnectFromHost();
        socket->deleteLater();
    }
    clientSockets.clear();
    userMap.clear();

    server->close();
    ui->logBrowser->append("服务器已停止。");
    ui->startButton->setEnabled(true);
    ui->stopButton->setEnabled(false);
}

void MainWindow::onNewConnection()
{
    QTcpSocket *socket = server->nextPendingConnection();
    clientSockets.append(socket);

    connect(socket, &QTcpSocket::readyRead, this, &MainWindow::onReadyRead);
    connect(socket, &QTcpSocket::disconnected, this, &MainWindow::onClientDisconnected);
}

void MainWindow::onReadyRead()
{
    QTcpSocket *socket = qobject_cast<QTcpSocket*>(sender());
    if (!socket) return;

    QByteArray data = socket->readAll();

    // 在服务器日志打印收到的原始数据
    ui->logBrowser->append("收到数据: " + QString(data));

    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject obj = doc.object();
    QString type = obj["type"].toString();

    if (type == "login") {
        // 1. 记录用户名
        QString username = obj["username"].toString();
        userMap[socket] = username;
        ui->logBrowser->append(username + " 登录了聊天室！");

        // 2. 收集所有在线的用户名
        QJsonArray userArray;
        for (const QString &name : userMap.values()) {
            userArray.append(name);
        }

        // 3. 广播用户列表给所有人
        QJsonObject listObj;
        listObj["type"] = "userlist";
        listObj["users"] = userArray;
        broadcastMessage(listObj);
    }
    else if (type == "message") {
        // 广播聊天消息
        broadcastMessage(obj);
    }
}

void MainWindow::broadcastMessage(const QJsonObject &message, QTcpSocket *excludeSocket)
{
    QByteArray data = QJsonDocument(message).toJson();

    for (QTcpSocket *client : clientSockets) {
        if (client != excludeSocket && client->state() == QAbstractSocket::ConnectedState) {
            client->write(data);
        }
    }
}

void MainWindow::onClientDisconnected()
{
    QTcpSocket *socket = qobject_cast<QTcpSocket*>(sender());
    if (!socket) return;

    QString username = userMap.value(socket);
    userMap.remove(socket);
    clientSockets.removeOne(socket);
    socket->deleteLater();

    ui->logBrowser->append(username + " 断开了连接！");

    // 重新广播用户列表
    QJsonArray userArray;
    for (const QString &name : userMap.values()) {
        userArray.append(name);
    }
    QJsonObject listObj;
    listObj["type"] = "userlist";
    listObj["users"] = userArray;
    broadcastMessage(listObj);
}