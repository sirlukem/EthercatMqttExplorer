#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <mqtt/async_client.h> // sudo apt-get install libpaho-mqttpp-dev
#include <QDebug>
#include <cstdio>
#include <cstdlib>
#include <cstring>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    connect(ui->btnSubscribe, SIGNAL(clicked()), this, SLOT( btnSubscribePressed() ));
    connect(ui->btnUnsubscribe, SIGNAL(clicked()), this, SLOT( btnUnsubscribePressed()));
    _client = new mqtt::async_client(_serverAddress, _clientId);
    connectToBroker();
}

MainWindow::~MainWindow()
{
    _client->disconnect();
    qDebug() << "Diconnected from Broker";
    delete _client;
    delete ui;
}

void MainWindow::btnSubscribePressed(){
    subscribeToTopic();
}

void MainWindow::btnUnsubscribePressed(){
    _client->unsubscribe(_topic);
    qDebug() << "Unsubscribed from Topic: " << _topic.c_str();
}

bool MainWindow::connectToBroker() const{
    if(_client == nullptr){
        qDebug() << __PRETTY_FUNCTION__<< " Client was null";
        return false;
    }
    mqtt::connect_options connOpts;
    connOpts.set_keep_alive_interval(20);
    connOpts.set_clean_session(true);
    if(_username != ""){
        connOpts.set_user_name(_username);
        connOpts.set_password(_password);
    }

    try{
        _client->connect(connOpts)->wait();
        qDebug() << "Client connected to broker";
        return true;
    }catch(const mqtt::exception& exc){
        qDebug() << __PRETTY_FUNCTION__ << "Connection failed with: " << exc.what();
        return false;
    }
}

bool MainWindow::subscribeToTopic() const{
    if(_client == nullptr){
        qDebug() << __PRETTY_FUNCTION__<< " Client was null";
        return false;
    }

    try{
        _client->subscribe(_topic, 1)->wait();
        qDebug() << "Subscribed to topic: " << _topic.c_str();
        return true;
    }catch(const mqtt::exception& exc){
        qDebug() << __PRETTY_FUNCTION__ << "Failed to subscribe to topic: "
                 << _topic.c_str() << " because: " << exc.what();
        return false;
    }
}
