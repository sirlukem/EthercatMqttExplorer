#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <mqtt/async_client.h> // sudo apt-get install libpaho-mqttpp-dev
#include <QMainWindow>

class SettingsWindow;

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
    void disconnectFromBroker();
    bool subscribeToTopic();

    [[nodiscard]] QString topic() const;
    void setTopic(QString topic);

    [[nodiscard]] QString serverAddress() const;
    void setServerAddress(QString address);

    [[nodiscard]] QString username() const;
    void setUsername(QString username);

    [[nodiscard]] QString password() const;
    void setPassword(QString password);

    [[nodiscard]] bool brokerConnected() const;
    void setBrokerConnected(bool status);

    void publish(QString payload) const;

    void saveSettingsToConfigFile() const;

private slots:
    void btnSubscribePressed();
    void btnUnsubscribePressed();
    void topicInputFieldChanged(const QString &);
    void openSettings();

private:
    Ui::MainWindow *ui;

    void importSettingsFromConfigFile();

    QString _serverAddress{};
    QString _clientId{"cpp_subscriber"}; //TODO: needs to be randomized
    QString _topic{};
    QString _username{};
    QString _password{};

    bool _brokerConnected{false};
    bool _topicConnected{false};

    mqtt::async_client *_client;
    SettingsWindow *_settingsWindow;

};
#endif // MAINWINDOW_H
