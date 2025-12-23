#include "commanddialog.h"
#include "utils.h"
#include <QMessageBox>
#include <QRegularExpressionValidator>
#include <QDateTime>

CommandDialog::CommandDialog(QWidget *parent)
    : QDialog(parent), m_waitingForAdc(false)
{
    setupUi();
    setWindowTitle("Готовые команды");
    resize(800, 600);
}

void CommandDialog::setupUi() {
    auto *mainLayout = new QGridLayout(this);

    //  LED Control 1
    auto *gbLed1 = new QGroupBox("Световая индикация 1");
    auto *layoutLed1 = new QHBoxLayout(gbLed1);
    auto *btnOn1 = new QPushButton("Вкл LED");
    auto *btnOff1 = new QPushButton("Выкл LED");
    connect(btnOn1, &QPushButton::clicked, this, &CommandDialog::onBtnLedOnClick);
    connect(btnOff1, &QPushButton::clicked, this, &CommandDialog::onBtnLedOffClick);
    layoutLed1->addWidget(btnOn1);
    layoutLed1->addWidget(btnOff1);

    // LED Control 2
    auto *gbLed2 = new QGroupBox("Световая индикация 2");
    auto *layoutLed2 = new QHBoxLayout(gbLed2);
    auto *btnOn2 = new QPushButton("Вкл LED 2");
    auto *btnOff2 = new QPushButton("Выкл LED 2");
    connect(btnOn2, &QPushButton::clicked, this, &CommandDialog::onBtnLedOn2Click);
    connect(btnOff2, &QPushButton::clicked, this, &CommandDialog::onBtnLedOff2Click);
    layoutLed2->addWidget(btnOn2);
    layoutLed2->addWidget(btnOff2);

    auto *gbBlink = new QGroupBox("Мигание");
    auto *layoutBlink = new QFormLayout(gbBlink);
    leDutyCycle = new QLineEdit();
    leFrequency = new QLineEdit();
    leDutyCycle->setValidator(new QIntValidator(0, 100, this));
    leFrequency->setValidator(new QIntValidator(1, 35000, this));
    auto *btnBlink = new QPushButton("Запуск мигания");
    connect(btnBlink, &QPushButton::clicked, this, &CommandDialog::onBtnBlinkingClick);
    layoutBlink->addRow("Скважность (%):", leDutyCycle);
    layoutBlink->addRow("Частота (Гц):", leFrequency);
    layoutBlink->addWidget(btnBlink);

    // ADC
    auto *gbAdc = new QGroupBox("АЦП");
    auto *layoutAdc = new QGridLayout(gbAdc);
    auto *btnAdc = new QPushButton("Получить данные АЦП");
    leAdcHex = new QLineEdit(); leAdcHex->setReadOnly(true);
    leAdcDec = new QLineEdit(); leAdcDec->setReadOnly(true);
    connect(btnAdc, &QPushButton::clicked, this, &CommandDialog::onBtnAdcClick);
    layoutAdc->addWidget(btnAdc, 0, 0, 1, 2);
    layoutAdc->addWidget(new QLabel("HEX:"), 1, 0);
    layoutAdc->addWidget(leAdcHex, 1, 1);
    layoutAdc->addWidget(new QLabel("DEC:"), 2, 0);
    layoutAdc->addWidget(leAdcDec, 2, 1);

    //  Flash
    auto *gbFlash = new QGroupBox("Работа с Flash");
    auto *layoutFlash = new QFormLayout(gbFlash);

    auto *hexValidator = new QRegularExpressionValidator(QRegularExpression("[0-9a-fA-F]{8}"), this);

    leReadAddr = new QLineEdit(); leReadAddr->setValidator(hexValidator);
    leReadDataDisplay = new QLineEdit(); leReadDataDisplay->setReadOnly(true);
    auto *btnRead = new QPushButton("Чтение Flash");

    leWriteAddr = new QLineEdit(); leWriteAddr->setValidator(hexValidator);
    leWriteData = new QLineEdit(); leWriteData->setValidator(hexValidator);
    auto *btnWrite = new QPushButton("Запись Flash");

    connect(btnRead, &QPushButton::clicked, this, &CommandDialog::onBtnFlashReadClick);
    connect(btnWrite, &QPushButton::clicked, this, &CommandDialog::onBtnFlashWriteClick);

    layoutFlash->addRow("Адрес чтения (HEX):", leReadAddr);
    layoutFlash->addWidget(btnRead);
    layoutFlash->addRow("Считано:", leReadDataDisplay);
    layoutFlash->addRow(new QLabel("---"));
    layoutFlash->addRow("Адрес записи (HEX):", leWriteAddr);
    layoutFlash->addRow("Данные (HEX):", leWriteData);
    layoutFlash->addWidget(btnWrite);

    auto *btnReset = new QPushButton("Сброс МК");
    btnReset->setStyleSheet("background-color: #ffcccc;");
    connect(btnReset,


            &QPushButton::clicked, this, &CommandDialog::onBtnResetClick);

    mainLayout->addWidget(gbLed1, 0, 0);
    mainLayout->addWidget(gbLed2, 0, 1);
    mainLayout->addWidget(gbBlink, 1, 0);
    mainLayout->addWidget(gbAdc, 1, 1);
    mainLayout->addWidget(gbFlash, 2, 0, 1, 2);
    mainLayout->addWidget(btnReset, 3, 0, 1, 2);
}

QByteArray CommandDialog::hexStringToByteArray(const QString &hex) {
    QString cleanHex = hex.simplified().replace(" ", "");
    if (cleanHex.length() % 2 != 0) cleanHex.prepend('0');
    return QByteArray::fromHex(cleanHex.toUtf8());
}

void CommandDialog::sendPacket(const QByteArray &payload) {
    QByteArray packet;
    packet.append(static_cast<char>(0xAE));
    packet.append(static_cast<char>(0x55));
    packet.append(payload);
    packet.append(static_cast<char>(0xAE));
    packet.append(static_cast<char>(0x56));

    emit sendData(packet);
    emit logMessage(QString("Отправлено (CMD): %1").arg(QString(packet.toHex(' ').toUpper())));
}

void CommandDialog::onBtnLedOnClick() { sendPacket(QByteArray::fromHex("020100016C9C01")); }
void CommandDialog::onBtnLedOffClick() { sendPacket(QByteArray::fromHex("02010001AC5D00")); }
void CommandDialog::onBtnLedOn2Click() { sendPacket(QByteArray::fromHex("06010002DD21AEA601")); }
void CommandDialog::onBtnLedOff2Click() { sendPacket(QByteArray::fromHex("060100021DE0AEA600")); }

void CommandDialog::onBtnResetClick() { sendPacket(QByteArray::fromHex("0403000014F1")); }

void CommandDialog::onBtnAdcClick() {
    if (m_waitingForAdc) {
        QMessageBox::warning(this, "Ошибка", "Ожидание предыдущего ответа");
        return;
    }
    leAdcHex->clear();
    leAdcDec->clear();
    m_waitingForAdc = true;
    sendPacket(QByteArray::fromHex("0102000018A0"));
}

void CommandDialog::onBtnBlinkingClick() {
    bool ok1, ok2;
    int duty = leDutyCycle->text().toInt(&ok1);
    int freq = leFrequency->text().toInt(&ok2);

    if (!ok1 || !ok2) {
        QMessageBox::warning(this, "Ошибка", "Неверные данные");
        return;
    }

    QByteArray body;
    body.append(static_cast<char>(0x03));
    body.append(static_cast<char>(0x01));
    body.append(static_cast<char>(0x00));
    body.append(static_cast<char>(0x03));

    QByteArray calcData;
    calcData.append(static_cast<char>(0x03));
    calcData.append(static_cast<char>(0x01));
    calcData.append(static_cast<char>(0x00));
    calcData.append(static_cast<char>(0x03));
    calcData.append(static_cast<char>(duty));
    calcData.append(static_cast<char>((freq >> 8) & 0xFF));
    calcData.append(static_cast<char>(freq & 0xFF));

    uint16_t crc = Utils::calculateCRC16(calcData);

    body.append(static_cast<char>((crc >> 8) & 0xFF));
    body.append(static_cast<char>(crc & 0xFF));
    body.append(static_cast<char>(duty));
    body.append(static_cast<char>((freq >> 8) & 0xFF));
    body.append(static_cast<char>(freq & 0xFF));

    sendPacket(body);
}

void CommandDialog::onBtnFlashReadClick() {
    QString addrStr = leReadAddr->text();
    if (addrStr.length() != 8) {
        QMessageBox::warning(this, "Ошибка", "Адрес должен быть 8 символов HEX");
        return;
    }
    QByteArray addr = QByteArray::fromHex(addrStr.toUtf8());

    QByteArray payload;
    payload.append(static_cast<char>(0x05));
    payload.append(static_cast<char>(0x02));
    payload.append(static_cast<char>(0x00));
    payload.append(static_cast<char>(0x04));
    payload.append(addr);

    uint16_t crc = Utils::calculateCRC16(payload);

    QByteArray body;
    body.append(static_cast<char>(0x05));
    body.append(static_cast<char>(0x02));
    body.append(static_cast<char>(0x00));
    body.append(static_cast<char>(0x04));
    body.append(static_cast<char>((crc >> 8) & 0xFF));
    body.append(static_cast<char>(crc & 0xFF));
    body.append(addr);

    sendPacket(body);
}

void CommandDialog::onBtnFlashWriteClick() {
    QString addrStr = leWriteAddr->text();
    QString dataStr = leWriteData->text();

    if (addrStr.length() != 8 || dataStr.length() != 8) {
        QMessageBox::warning(this, "Ошибка", "Адрес и данные должны быть по 8 символов HEX");
        return;
    }

    QByteArray addr = QByteArray::fromHex(addrStr.toUtf8());
    QByteArray data = QByteArray::fromHex(dataStr.toUtf8());

    QByteArray payload;
    payload.append(static_cast<char>(0x05));
    payload.append(static_cast<char>(0x01));
    payload.append(static_cast<char>(0x00));
    payload.append(static_cast<char>(0x08));
    payload.append(addr);
    payload.append(data);

    uint16_t crc = Utils::calculateCRC16(payload);

    QByteArray body;
    body.append(static_cast<char>(0x05));
    body.append(static_cast<char>(0x01));
    body.append(static_cast<char>(0x00));
    body.append(static_cast<char>(0x08));
    body.append(static_cast<char>((crc >> 8) & 0xFF));
    body.append(static_cast<char>(crc & 0xFF));
    body.append(addr);
    body.append(data);

    sendPacket(body);
}

void CommandDialog::onPacketReceived(const QByteArray &packet) {


    if (m_waitingForAdc) {
        if (packet.size() >= 14 &&
            (uint8_t)packet[0] == 0xAE &&
            (uint8_t)packet[1] == 0x55) {

            uint8_t b1 = (uint8_t)packet[10];
            uint8_t b2 = (uint8_t)packet[11];
            uint16_t val = (b1 << 8) | b2;

            leAdcHex->setText(QString("%1%2").arg(b1, 2, 16, QChar('0')).arg(b2, 2, 16, QChar('0')).toUpper());
            leAdcDec->setText(QString::number(val));
            m_waitingForAdc = false;
        }
    }
}
