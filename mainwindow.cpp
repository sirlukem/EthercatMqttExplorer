#include "mainwindow.h"
#include "settingswindow.h"
#include "./ui_mainwindow.h"
#include <mqtt/async_client.h> // sudo apt-get install libpaho-mqttpp-dev
#include <QDebug>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

#include "appSettings.h"

void MainWindow::importSettingsFromConfigFile(){
    QFile file(CONFIG_FILE_PATH);
    if(!file.open(QIODevice::ReadOnly | QIODevice::Text)){
        qDebug() << "Could not open: " << CONFIG_FILE_PATH;
        return;
    }
    QJsonDocument json = QJsonDocument::fromJson(file.readAll());
    QJsonObject config = json.object();

    QJsonValue server = config.value("server");
    QJsonValue username = config.value("username");
    QJsonValue password = config.value("password");

    if(server.isString() && server.toString() != ""){
        _serverAddress = server.toString();
    }

    if(username.isString()){
        _username = username.toString();
    }

    if(password.isString()){
        _password = password.toString();
    }

    file.close();
}

void MainWindow::saveSettingsToConfigFile() const
{
    QJsonObject config;
    config.insert("server", QJsonValue::fromVariant(_serverAddress));
    config.insert("username", QJsonValue::fromVariant(_username));
    config.insert("password", QJsonValue::fromVariant(_password));

    QJsonDocument configDoc{config};


    QFile file(CONFIG_FILE_PATH);
    if(!file.open(QIODevice::WriteOnly | QIODevice::Text)){
        qDebug() << "Could not open config.json";
        return;
    }
    file.write(configDoc.toJson());
    qDebug() << "Saved config to: " << CONFIG_FILE_PATH;
    file.close();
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
    QAction *connectToBrokerAction = ui->menuExplorer->addAction("Connect Broker");
    QAction *disconnectBrokerAction = ui->menuExplorer->addAction("Disconnect Broker");
    QAction *quitAction = ui->menuExplorer->addAction("Quit");
    connect(quitAction, &QAction::triggered, qApp, &QCoreApplication::quit);
    connect(settingsAction, &QAction::triggered, this, &MainWindow::openSettings);
    connect(connectToBrokerAction, &QAction::triggered, this, &MainWindow::connectToBroker);
    connect(disconnectBrokerAction, &QAction::triggered, this, &MainWindow::disconnectFromBroker);

    ui->statusbar->showMessage("Broker Disconnected");

    connect(ui->btnSubscribe, &QPushButton::clicked, this, &MainWindow::btnSubscribePressed);
    connect(ui->btnUnsubscribe, &QPushButton::clicked, this, &MainWindow::btnUnsubscribePressed);
    connect(ui->topic_input, &QLineEdit::textEdited, this, &MainWindow::topicInputFieldChanged);

    importSettingsFromConfigFile();
    connectToBroker();
}

MainWindow::~MainWindow()
{
    disconnectFromBroker();
    delete ui;
}

void MainWindow::btnSubscribePressed(){
    subscribeToTopic();
}

void MainWindow::btnUnsubscribePressed(){
    if(!brokerConnected()){
        qDebug() << __PRETTY_FUNCTION__ << ": Broker not connected. Can't possibly unsubscribe a topic.";
        return;
    }

    try {
        _client->unsubscribe(_topic.toStdString());
        _topicConnected = false;
        qDebug() << "Unsubscribed from Topic: " << _topic;
    } catch (const mqtt::exception& exc) {
        qDebug() << __PRETTY_FUNCTION__ << "Failed to unsubscribe the topic: '"
                 << _topic << "' because: " << exc.what();
    }

}

void MainWindow::topicInputFieldChanged(const QString &text)
{
    setTopic(text);
}

void MainWindow::openSettings()
{
    _settingsWindow = new SettingsWindow(this);
    _settingsWindow->show();
}

bool MainWindow::connectToBroker(){
    _client = new mqtt::async_client(_serverAddress.toStdString(), _clientId.toStdString());
    Callback cb;
    _client->set_callback(cb);

    qDebug() << "Connecting to broker: " << _serverAddress;

    mqtt::connect_options connOpts;
    connOpts.set_keep_alive_interval(20);
    connOpts.set_clean_session(true);
    if(_username != ""){
        qDebug() << "Using user: " << _username;
        connOpts.set_user_name(_username.toStdString());
        connOpts.set_password(_password.toStdString());
    }

    try{
        _client->connect(connOpts)->wait();
        setBrokerConnected(_client->is_connected());
        qDebug() << "Client connected to broker";
        return true;
    }catch(const mqtt::exception& exc){
        setBrokerConnected(false);
        qDebug() << __PRETTY_FUNCTION__ << "Connection failed with: " << exc.what();
        return false;
    }
}

void MainWindow::disconnectFromBroker()
{
    try{
        _client->disconnect();
        delete _client;
        qDebug() << "Diconnected from Broker";

    }catch(mqtt::exception exc){
        qDebug() << __PRETTY_FUNCTION__ << ": Failed to disconnect: " << exc.what();
    }
    setBrokerConnected(false);
}

bool MainWindow::subscribeToTopic(){
    if(_client == nullptr){
        qDebug() << __PRETTY_FUNCTION__<< " Client was null";
        return false;
    }

    if(!brokerConnected()){
        qDebug() << __PRETTY_FUNCTION__ << ": Broker not connected. Can't possibly subscribe to a topic.";
        return false;
    }

    try{
        _client->subscribe(_topic.toStdString(), 1)->wait();
        _topicConnected = true;
        qDebug() << "Subscribed to topic: " << _topic;
        return true;
    }catch(const mqtt::exception& exc){
          _topicConnected = false;
        qDebug() << __PRETTY_FUNCTION__ << "Failed to subscribe to topic: '"
                 << _topic << "' because: " << exc.what();
        return false;
    }
}

QString MainWindow::topic() const
{
    return _topic;
}
void MainWindow::setTopic(QString topic)
{
    _topic = topic;
    //qDebug() << "Set topic to: " << topic;
}

QString MainWindow::serverAddress() const
{
    return _serverAddress;
}
void MainWindow::setServerAddress(QString address)
{
    _serverAddress = address;
}

QString MainWindow::username() const
{
    return _username;
}
void MainWindow::setUsername(QString username)
{
    _username = username;
}
QString MainWindow::password() const
{
    return _password;
}

void MainWindow::setPassword(QString password)
{
    _password = password;
}

bool MainWindow::brokerConnected() const
{
    return _brokerConnected;
}

void MainWindow::setBrokerConnected(bool status)
{
    _brokerConnected = status;

    if(status){
        ui->statusbar->showMessage("Broker connected to:  " + serverAddress());
    }else{
        ui->statusbar->showMessage("Broker disconnected");
    }
}

void MainWindow::publish(QString payload) const
{
    mqtt::message_ptr pubmsg = mqtt::make_message(_topic.toStdString(), payload.toStdString(), 1, false);
    _client->publish(pubmsg)->wait();
    qDebug() << "Message published: " << payload;
}
