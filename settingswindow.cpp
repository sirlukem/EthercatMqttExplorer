
#include "settingswindow.h"
#include "mainwindow.h"
#include "ui_settingswindow.h"
#include <QDebug>

SettingsWindow::SettingsWindow(MainWindow *mainWindow, QWidget *parent) :
    QDialog(parent), _mainWindow(mainWindow),
    ui(new Ui::SettingsWindow)
{
    ui->setupUi(this);
    setWindowTitle("Settings");
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &SettingsWindow::saveSettings);


    ui->InputServername->setText(_mainWindow->serverAddress());
    ui->InputUsername->setText(_mainWindow->username());
    ui->InputPassword->setText(_mainWindow->password());
}

SettingsWindow::~SettingsWindow()
{
    delete ui;
}

void SettingsWindow::saveSettings()
{
    qDebug() << "save settings called";

    QString servername = ui->InputServername->text();
    QString username = ui->InputUsername->text();
    QString password = ui->InputPassword->text();

    _mainWindow->setServerAddress(servername);
    _mainWindow->setUsername(username);
    _mainWindow->setPassword(password);
    _mainWindow->saveSettingsToConfigFile();
    _mainWindow->disconnectFromBroker();
    _mainWindow->connectToBroker();

    this->close();
}
