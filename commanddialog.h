#ifndef COMMANDDIALOG_H
#define COMMANDDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QGridLayout>
#include <QFormLayout>
#include <QGroupBox>

class CommandDialog : public QDialog {
    Q_OBJECT

public:
    explicit CommandDialog(QWidget *parent = nullptr);

signals:
    void sendData(const QByteArray &data);
    void logMessage(const QString &msg);

public slots:
    void onPacketReceived(const QByteArray &packet);

private slots:
    void onBtnLedOnClick();
    void onBtnLedOffClick();
    void onBtnLedOn2Click();
    void onBtnLedOff2Click();
    void onBtnAdcClick();
    void onBtnBlinkingClick();
    void onBtnResetClick();
    void onBtnFlashReadClick();
    void onBtnFlashWriteClick();

private:

    QLineEdit *leDutyCycle;
    QLineEdit *leFrequency;
    QLineEdit *leReadAddr;
    QLineEdit *leWriteAddr;
    QLineEdit *leWriteData;
    QLineEdit *leAdcHex;
    QLineEdit *leAdcDec;
    QLineEdit *leReadDataDisplay;

    bool m_waitingForAdc;

    void sendPacket(const QByteArray &payload);
    void setupUi();
    QByteArray hexStringToByteArray(const QString &hex);
};

#endif
