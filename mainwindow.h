#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <mqtt/async_client.h> // sudo apt-get install libpaho-mqttpp-dev
#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    bool connectToBroker() const;
    bool subscribeToTopic() const;

    void setTopic(std::string topic);

public slots:
    void btnSubscribePressed();
    void btnUnsubscribePressed();

private:
    Ui::MainWindow *ui;

    std::string _serverAddress{};
    std::string _clientId{"cpp_subscriber"}; //TODO: needs to be randomized
    std::string _topic{};
    std::string _username{};
    std::string _password{};

    mqtt::async_client *_client;

};
#endif // MAINWINDOW_H
