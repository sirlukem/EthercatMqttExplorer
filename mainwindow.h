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

    bool connectToBroker();
    bool subscribeToTopic();

    [[nodiscard]] std::string topic() const;
    void setTopic(std::string topic);
    void publish(std::string payload) const;

public slots:
    void btnSubscribePressed();
    void btnUnsubscribePressed();
    void topicInputFieldChanged(const QString &);
    static void openSettings();

private:
    Ui::MainWindow *ui;

    void importSettingsFromConfigFile();
    std::string _serverAddress{};
    std::string _clientId{"cpp_subscriber"}; //TODO: needs to be randomized
    std::string _topic{};
    std::string _username{};
    std::string _password{};

    bool _brokerConnected{false};
    bool _topicConnected{false};

    mqtt::async_client *_client;

};
#endif // MAINWINDOW_H
