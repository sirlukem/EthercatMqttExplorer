#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "settings.h"
#include <mqtt/async_client.h> // sudo apt-get install libpaho-mqttpp-dev
#include <QDebug>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

void MainWindow::importSettingsFromConfigFile(){
    QFile file("../../config.json");
    if(!file.open(QIODevice::ReadOnly | QIODevice::Text)){
        qDebug() << "Could not open config.json";
        return;
    }
    QJsonDocument json = QJsonDocument::fromJson(file.readAll());
    QJsonObject config = json.object();
    _serverAddress = config.value("server").toString().toStdString();
    _username = config.value("username").toString().toStdString();
    _password = config.value("password").toString().toStdString();
}

class Callback : public virtual mqtt::callback
{
    void connected(const std::string& cause) override {
        std::cout << "Connected: " << cause << std::endl;
    }

    void connection_lost(const std::string& cause) override {
        std::cout << "Connection lost";
        if (!cause.empty())
            std::cout << ". Cause: " << cause;
        std::cout << std::endl;
        // You can reconnect here, for example
    }

    void message_arrived(mqtt::const_message_ptr msg) override {
        std::cout << "Message arrived: " << msg->get_topic() << " -> " << msg->to_string() << std::endl;
    }

    void delivery_complete(mqtt::delivery_token_ptr token) override {
        std::cout << "Delivery complete for token: "
                  << (token ? token->get_message_id() : -1) << std::endl;
    }
};


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    QAction *settingsAction = ui->menuExplorer->addAction("Settings");
    QAction *quitAction = ui->menuExplorer->addAction("Quit");
    connect(quitAction, &QAction::triggered, qApp, &QCoreApplication::quit);
    connect(settingsAction, &QAction::triggered, qApp, &MainWindow::openSettings);


    connect(ui->btnSubscribe, &QPushButton::clicked, this, &MainWindow::btnSubscribePressed);
    connect(ui->btnUnsubscribe, &QPushButton::clicked, this, &MainWindow::btnUnsubscribePressed);
    connect(ui->topic_input, &QLineEdit::textEdited, this, &MainWindow::topicInputFieldChanged);

    importSettingsFromConfigFile();
    _client = new mqtt::async_client(_serverAddress, _clientId);
    Callback cb;
    _client->set_callback(cb);
    connectToBroker();
}

MainWindow::~MainWindow()
{
    _client->disconnect();
    qDebug() << "Diconnected from Broker";
    _brokerConnected = false;
    delete _client;
    delete ui;
}

void MainWindow::btnSubscribePressed(){
    subscribeToTopic();
}

void MainWindow::btnUnsubscribePressed(){
    if(!_brokerConnected){
        qDebug() << __PRETTY_FUNCTION__ << ": Broker not connected. Can't possibly unsubscribe a topic.";
        return;
    }

    try {
        _client->unsubscribe(_topic);
        _topicConnected = false;
        qDebug() << "Unsubscribed from Topic: " << _topic.c_str();
    } catch (const mqtt::exception& exc) {
        qDebug() << __PRETTY_FUNCTION__ << "Failed to unsubscribe the topic: '"
                 << _topic.c_str() << "' because: " << exc.what();
    }

}

void MainWindow::topicInputFieldChanged(const QString &text)
{
    setTopic(text.toStdString());
}

void MainWindow::openSettings()
{
    Settings settings;
    settings.show();
}

bool MainWindow::connectToBroker(){
    if(_client == nullptr){
        qDebug() << __PRETTY_FUNCTION__<< " Client was null";
        return false;
    }
    qDebug() << "Connecting to broker: " << _serverAddress.c_str();

    mqtt::connect_options connOpts;
    connOpts.set_keep_alive_interval(20);
    connOpts.set_clean_session(true);
    if(_username != ""){
        qDebug() << "Using user: " << _username.c_str();
        connOpts.set_user_name(_username);
        connOpts.set_password(_password);
    }

    try{
        _client->connect(connOpts)->wait();
        _brokerConnected =  _client->is_connected();
        qDebug() << "Client connected to broker";
        return true;
    }catch(const mqtt::exception& exc){
        _brokerConnected = false;
        qDebug() << __PRETTY_FUNCTION__ << "Connection failed with: " << exc.what();
        return false;
    }
}

bool MainWindow::subscribeToTopic(){
    if(_client == nullptr){
        qDebug() << __PRETTY_FUNCTION__<< " Client was null";
        return false;
    }

    if(!_brokerConnected){
        qDebug() << __PRETTY_FUNCTION__ << ": Broker not connected. Can't possibly subscribe to a topic.";
        return false;
    }

    try{
        _client->subscribe(_topic, 1)->wait();
        _topicConnected = true;
        qDebug() << "Subscribed to topic: " << _topic.c_str();
        return true;
    }catch(const mqtt::exception& exc){
          _topicConnected = false;
        qDebug() << __PRETTY_FUNCTION__ << "Failed to subscribe to topic: '"
                 << _topic.c_str() << "' because: " << exc.what();
        return false;
    }
}

std::string MainWindow::topic() const
{
    return _topic;
}
void MainWindow::setTopic(std::string topic)
{
    _topic = topic;
    //qDebug() << "Set topic to: " << topic.c_str();
}

void MainWindow::publish(std::string payload) const
{
    mqtt::message_ptr pubmsg = mqtt::make_message(_topic, payload, 1, false);
    _client->publish(pubmsg)->wait();
    qDebug() << "Message published: " << payload.c_str();
}
