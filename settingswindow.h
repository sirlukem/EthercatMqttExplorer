#ifndef SETTINGSWINDOW_H
#define SETTINGSWINDOW_H

#include <QDialog>


class MainWindow; // forward declaration

namespace Ui {
class SettingsWindow;


}

class SettingsWindow : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsWindow(MainWindow *mainWindow, QWidget *parent = nullptr);
    ~SettingsWindow();

private slots:
    //void inputServerAddressChanged();
    //void inputUsernameChanged();
    //void inputPasswordChanged();
    void saveSettings();

private:
    Ui::SettingsWindow *ui;
    MainWindow *_mainWindow;
};

#endif // SETTINGSWINDOW_H
