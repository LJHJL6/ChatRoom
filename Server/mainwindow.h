#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTcpServer>
#include <QTcpSocket>
#include <QList>
#include <QMap>
#include <QJsonObject>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_startButton_clicked();
    void on_stopButton_clicked();
    void onNewConnection();
    void onReadyRead();
    void onClientDisconnected();

private:
    void broadcastMessage(const QJsonObject &message, QTcpSocket *excludeSocket = nullptr);

    Ui::MainWindow *ui;
    QTcpServer *server;
    QList<QTcpSocket*> clientSockets;
    QMap<QTcpSocket*, QString> userMap; // 记录每个 Socket 对应的昵称
};
#endif // MAINWINDOW_H