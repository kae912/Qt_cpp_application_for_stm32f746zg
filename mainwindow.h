#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QTextEdit>
#include <QComboBox>
#include <QPushButton>

class CommandDialog;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

signals:
    void packetReceived(const QByteArray &data);

private slots:
    void onBtnConnectClick();
    void onBtnDisconnectClick();
    void onBtnSendClick();
    void onBtnOpenForm2Click();
    void onSerialDataReceived();
    void sendDataToPort(const QByteArray &data);
    void appendLog(const QString &msg);

private:

    QComboBox *cbPorts;
    QComboBox *cbBaudRate;
    QComboBox *cbParity;
    QComboBox *cbDataBits;
    QComboBox *cbStopBits;
    QComboBox *cbMode;
    QComboBox *cbReceiveMode;

    QTextEdit *txtReceived;
    QTextEdit *txtSent;
    QTextEdit *txtMessage;

    QPushButton *btnConnect;
    QPushButton *btnDisconnect;
    QPushButton *btnSend;
    QPushButton *btnOpenForm2;

    QSerialPort *serial;
    QByteArray m_readBuffer;

    CommandDialog *m_cmdDialog;

    void setupUi();
    void updatePortList();
};

#endif
