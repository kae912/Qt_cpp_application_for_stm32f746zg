#include "mainwindow.h"
#include "commanddialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QDateTime>
#include <QLabel>
#include <QGroupBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), serial(new QSerialPort(this)), m_cmdDialog(nullptr)
{
    setupUi();
    updatePortList();

    connect(serial, &QSerialPort::readyRead, this, &MainWindow::onSerialDataReceived);
}

MainWindow::~MainWindow() {
    if (serial->isOpen()) serial->close();
    if (m_cmdDialog) delete m_cmdDialog;
}

void MainWindow::setupUi() {
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);

    QVBoxLayout *leftLayout = new QVBoxLayout();

    cbPorts = new QComboBox();
    cbBaudRate = new QComboBox();
    cbBaudRate->addItems({"9600", "19200", "38400", "57600", "115200"});
    cbBaudRate->setCurrentText("115200");

    cbParity = new QComboBox();
    cbParity->addItem("None", QSerialPort::NoParity);
    cbParity->addItem("Odd", QSerialPort::OddParity);
    cbParity->addItem("Even", QSerialPort::EvenParity);

    cbDataBits = new QComboBox();
    cbDataBits->addItem("8", QSerialPort::Data8);
    cbDataBits->addItem("7", QSerialPort::Data7);

    cbStopBits = new QComboBox();
    cbStopBits->addItem("1", QSerialPort::OneStop);
    cbStopBits->addItem("2", QSerialPort::TwoStop);

    btnConnect = new QPushButton("Подключиться");
    btnConnect->setStyleSheet("background-color: #ccffcc;");
    connect(btnConnect, &QPushButton::clicked, this, &MainWindow::onBtnConnectClick);

    btnDisconnect = new QPushButton("Отключиться");
    btnDisconnect->setStyleSheet("background-color: #ffcccc;");
    connect(btnDisconnect, &QPushButton::clicked, this, &MainWindow::onBtnDisconnectClick);

    leftLayout->addWidget(new QLabel("Порт:"));
    leftLayout->addWidget(cbPorts);
    leftLayout->addWidget(new QLabel("Скорость:"));
    leftLayout->addWidget(cbBaudRate);
    leftLayout->addWidget(new QLabel("Четность:"));
    leftLayout->addWidget(cbParity);
    leftLayout->addWidget(new QLabel("Биты данных:"));
    leftLayout->addWidget(cbDataBits);
    leftLayout->addWidget(new QLabel("Стоп-биты:"));
    leftLayout->addWidget(cbStopBits);
    leftLayout->addWidget(btnConnect);
    leftLayout->addWidget(btnDisconnect);
    leftLayout->addStretch();

    QVBoxLayout *midLayout = new QVBoxLayout();
    txtSent = new QTextEdit(); txtSent->setReadOnly(true);
    txtReceived = new QTextEdit(); txtReceived->setReadOnly(true);

    cbReceiveMode = new QComboBox();
    cbReceiveMode->addItems({"ASCII", "HEX"});
    cbReceiveMode->setCurrentText("HEX");

    midLayout->addWidget(new QLabel("Отправленные данные:"));
    midLayout->addWidget(txtSent);
    midLayout->addWidget(new QLabel("Принятые данные:"));
    QHBoxLayout *recvHeader = new QHBoxLayout();
    recvHeader->addWidget(new QLabel("Режим отображения:"));
    recvHeader->addWidget(cbReceiveMode);
    recvHeader->addStretch();
    midLayout->addLayout(recvHeader);
    midLayout->addWidget(txtReceived);

    QVBoxLayout *rightLayout = new QVBoxLayout();
    txtMessage = new QTextEdit();
    txtMessage->setMaximumHeight(100);

    cbMode = new QComboBox();
    cbMode->addItems({"ASCII", "HEX"});
    cbMode->setCurrentText("HEX");

    btnSend = new QPushButton("Отправить");
    btnSend->setStyleSheet("background-color: #ffcc99;");
    connect(btnSend, &QPushButton::clicked, this, &MainWindow::onBtnSendClick);

    btnOpenForm2 = new QPushButton("Готовые команды (Form2)");
    btnOpenForm2->setStyleSheet("background-color: #ffffcc;");
    connect(btnOpenForm2, &QPushButton::clicked, this, &MainWindow::onBtnOpenForm2Click);

    rightLayout->addWidget(new QLabel("Ввод сообщения:"));
    rightLayout->addWidget(txtMessage);
    QHBoxLayout *sendOpts = new QHBoxLayout();
    sendOpts->addWidget(cbMode);
    sendOpts->addWidget(btnSend);
    rightLayout->addLayout(sendOpts);
    rightLayout->addWidget(btnOpenForm2);
    rightLayout->addStretch();

    mainLayout->addLayout(leftLayout, 1);
    mainLayout->addLayout(midLayout, 3);
    mainLayout->addLayout(rightLayout, 2);

    resize(1100, 600);
    setWindowTitle("USART Transmitter");
}

void MainWindow::updatePortList() {
    cbPorts->clear();
    const auto infos = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : infos) {
        cbPorts->addItem(info.portName());
    }
}

void MainWindow::onBtnConnectClick() {
    if (cbPorts->count() == 0) return;

    serial->setPortName(cbPorts->currentText());
    serial->setBaudRate(cbBaudRate->currentText().toInt());
    serial->setParity(static_cast<QSerialPort::Parity>(cbParity->currentData().toInt()));
    serial->setDataBits(static_cast<QSerialPort::DataBits>(cbDataBits->currentData().toInt()));
    serial->setStopBits(static_cast<QSerialPort::StopBits>(cbStopBits->currentData().toInt()));

    if (serial->open(QIODevice::ReadWrite)) {
        QMessageBox::information(this, "Успех", "Порт открыт: " + serial->portName());
    } else {
        QMessageBox::critical(this, "Ошибка", "Не удалось открыть порт: " + serial->errorString());
    }
}

void MainWindow::onBtnDisconnectClick() {
    if (serial->isOpen()) {
        serial->close();
        QMessageBox::information(this, "Инфо", "Порт закрыт");
    }
}

void MainWindow::onBtnSendClick() {
    if (!serial->isOpen()) {
        QMessageBox::warning(this, "Ошибка", "Порт не открыт");
        return;
    }

    QString msg = txtMessage->toPlainText().trimmed();
    if (msg.isEmpty()) return;

    QByteArray data;
    if (cbMode->currentText() == "HEX") {
        msg = msg.replace(" ", "");
        QRegularExpression hexMatcher("^[0-9a-fA-F]+$");
        if (!hexMatcher.match(msg).hasMatch() || msg.length() % 2 != 0) {
            QMessageBox::warning(this, "Ошибка", "Неверный формат HEX");
            return;
        }
        data = QByteArray::fromHex(msg.toUtf8());
        appendLog(QString("Отправлено (HEX): %1").arg(msg.toUpper()));
    } else {
        data = msg.toUtf8();
        appendLog(QString("Отправлено (ASCII): %1").arg(msg));
    }

    serial->write(data);
}

void MainWindow::sendDataToPort(const QByteArray &data) {
    if (serial && serial->isOpen()) {
        serial->write(data);
    } else {
        QMessageBox::warning(this, "Ошибка", "Порт не открыт для отправки команды");
    }
}

void MainWindow::appendLog(const QString &msg) {
    QString time = QDateTime::currentDateTime().toString("HH:mm:ss");
    txtSent->append(QString("[%1] %2").arg(time, msg));
}

void MainWindow::onSerialDataReceived() {
    QByteArray data = serial->readAll();
    m_readBuffer.append(data);

    if (cbReceiveMode->currentText() == "HEX") {
        QString hex = data.toHex(' ').toUpper();
        txtReceived->append(QString("[%1] RX(HEX): %2").arg(QDateTime::currentDateTime().toString("HH:mm:ss"), hex));
    } else {
        txtReceived->append(QString("[%1] RX(ASCII): %2").arg(QDateTime::currentDateTime().toString("HH:mm:ss"), QString(data)));
    }

    while (true) {
        int footerIndex = -1;

        for(int i = 0; i < m_readBuffer.size() - 1; ++i) {
            if ((uint8_t)m_readBuffer[i] == 0xAE && (uint8_t)m_readBuffer[i+1] == 0x56) {
                footerIndex = i + 1;
                break;
            }
        }

        if (footerIndex != -1) {

            QByteArray packet = m_readBuffer.left(footerIndex + 1);
            m_readBuffer.remove(0, footerIndex + 1);


            if (m_cmdDialog && m_cmdDialog->isVisible()) {
                emit packetReceived(packet);
            }
        } else {
            break;
        }

        if (m_readBuffer.size() > 4096) m_readBuffer.clear();
    }
}

void MainWindow::onBtnOpenForm2Click() {
    if (!m_cmdDialog) {
        m_cmdDialog = new CommandDialog(this);

        connect(m_cmdDialog, &CommandDialog::sendData, this, &MainWindow::sendDataToPort);
        connect(m_cmdDialog, &CommandDialog::logMessage, this, &MainWindow::appendLog);
        connect(this, &MainWindow::packetReceived, m_cmdDialog, &CommandDialog::onPacketReceived);
    }
    m_cmdDialog->show();
    m_cmdDialog->raise();
    m_cmdDialog->activateWindow();
}
