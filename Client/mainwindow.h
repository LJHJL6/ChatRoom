#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTcpSocket>
#include <QInputDialog>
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
    void on_sendButton_clicked();
    void on_quitButton_clicked();
    void onConnected();
    void onReadyRead();
    void onDisconnected();

private:
    Ui::MainWindow *ui;
    QTcpSocket *socket;
    QString myNickname = "未知用户"; // 保存自己的昵称
};
#endif // MAINWINDOW_H