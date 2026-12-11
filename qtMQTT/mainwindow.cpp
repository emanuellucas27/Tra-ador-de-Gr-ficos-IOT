#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <mqtt/exception.h>

#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QList>
#include <QMetaObject>
#include <QPainter>
#include <QPointF>
#include <QTextEdit>
#include <QThread>
#include <QVBoxLayout>
#include <iostream>

const QString TOPIC{"dca3303-ufrn/esp32-01/sensor_data"};

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);

    tempSeries = new QLineSeries(this);
    tempChart = new QChart();
    tempChart->addSeries(tempSeries);
    tempChart->setTitle("Temperatura");

    tempAxisX = new QValueAxis(this);
    tempAxisX->setRange(0, MAX_SAMPLES - 1);
    tempAxisX->setLabelFormat("%d");
    tempAxisX->setTickCount(6);

    tempAxisY = new QValueAxis(this);
    tempAxisY->setRange(0, 50);

    tempChart->addAxis(tempAxisX, Qt::AlignBottom);
    tempChart->addAxis(tempAxisY, Qt::AlignLeft);
    tempSeries->attachAxis(tempAxisX);
    tempSeries->attachAxis(tempAxisY);

    auto* tempView = new QChartView(tempChart, this);
    tempView->setRenderHint(QPainter::Antialiasing);


    if (ui->tempChartWidget) {
        if (!ui->tempChartWidget->layout()) {
            ui->tempChartWidget->setLayout(new QVBoxLayout(ui->tempChartWidget));
        }
        ui->tempChartWidget->layout()->addWidget(tempView);
    }

    luxSeries = new QLineSeries(this);
    luxChart = new QChart();
    luxChart->addSeries(luxSeries);
    luxChart->setTitle("Luminosidade");

    luxAxisX = new QValueAxis(this);
    luxAxisX->setRange(0, MAX_SAMPLES - 1);
    luxAxisX->setLabelFormat("%d");
    luxAxisX->setTickCount(6);

    luxAxisY = new QValueAxis(this);
    luxAxisY->setRange(0, 100);

    luxChart->addAxis(luxAxisX, Qt::AlignBottom);
    luxChart->addAxis(luxAxisY, Qt::AlignLeft);
    luxSeries->attachAxis(luxAxisX);
    luxSeries->attachAxis(luxAxisY);

    auto* luxView = new QChartView(luxChart, this);
    luxView->setRenderHint(QPainter::Antialiasing);


    if (ui->luxChartWidget) {
        if (!ui->luxChartWidget->layout()) {
            ui->luxChartWidget->setLayout(new QVBoxLayout(ui->luxChartWidget));
        }
        ui->luxChartWidget->layout()->addWidget(luxView);
    }

    mqttThread = new QThread(this);
    mqttClient = new MqttClient();
    mqttClient->moveToThread(mqttThread);


    connect(this, &MainWindow::requestConnect, mqttClient,
            [this](const QString& host) {
                QMetaObject::invokeMethod(
                    mqttClient,
                    [this, host]() {
                        mqttClient->connectToBroker(
                            host, QStringLiteral("Qt-Paho-Client-DCA3303"));
                    },
                    Qt::QueuedConnection);
            });


    connect(this, &MainWindow::requestPublish, mqttClient,
            [this](const QString& topic, const QString& message) {
                QMetaObject::invokeMethod(
                    mqttClient,
                    [this, topic, message]() {
                        mqttClient->publish(topic, message, 1, false);
                    },
                    Qt::QueuedConnection);
            });


    connect(this, &MainWindow::requestDisconnect, mqttClient,
            &MqttClient::disconnectFromBroker);

    connect(mqttClient, &MqttClient::mqttConnected, this,
            &MainWindow::connected);
    connect(mqttClient, &MqttClient::messageReceived, this,
            &MainWindow::newMessage);
    connect(mqttClient, &MqttClient::errorOccurred, this,
            [](const QString& error) { qDebug() << "Erro MQTT:" << error; });

    connect(mqttThread, &QThread::finished, mqttClient, &QObject::deleteLater);

    mqttThread->start();
    emit requestConnect("test.mosquitto.org");
}

MainWindow::~MainWindow() {
    if (mqttThread) {
        if (mqttThread->isRunning() && mqttClient) {
            QMetaObject::invokeMethod(mqttClient, "disconnectFromBroker",
                                      Qt::BlockingQueuedConnection);
        }
        mqttThread->quit();
        mqttThread->wait();
    }
    delete ui;
}

void MainWindow::connected() {
    qDebug() << "cliente MQTT conectado";
    try {
        qDebug() << "Assinando topico: " << TOPIC << "\n";
    } catch (const mqtt::exception& e) {
        std::cerr << "Erro ao assinar topico: " << e.what() << '\n';
    }
}

void MainWindow::newMessage(const QString& topic, const QString& message) {
    qDebug() << "Interface: " << topic;
    qDebug() << "Interface: " << message;

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8(), &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        qDebug() << "Erro JSON:" << parseError.errorString();
        return;
    }

    if (!doc.isObject()) {
        qDebug() << "Mensagem JSON invalida.";
        return;
    }

    QJsonObject obj = doc.object();

    const QString device = obj["device"].toString();
    const double temperature = obj["temperature"].toDouble();
    const int luminosityRaw = obj["luminosity_raw"].toInt();
    const int luminosityPercent = obj["luminosity_percent"].toInt();
    const QString timestamp = obj["timestamp"].toString();

    qDebug() << "Dispositivo:" << device;
    qDebug() << "Temperatura:" << temperature;
    qDebug() << "Luminosidade bruta:" << luminosityRaw;
    qDebug() << "Luminosidade:" << luminosityPercent << "%";
    qDebug() << "Timestamp:" << timestamp;


    if (ui->textEdit) {
        ui->textEdit->append(
            QString("[%1] %2 | Temperatura: %3 °C | Luminosidade: %4%")
                .arg(timestamp)
                .arg(device)
                .arg(temperature, 0, 'f', 2)
                .arg(luminosityPercent));
    }

    tempSamples.append(temperature);
    if (tempSamples.size() > MAX_SAMPLES) {
        tempSamples.removeFirst();
    }
    if (tempSeries) {
        QList<QPointF> tempPoints;
        tempPoints.reserve(tempSamples.size());
        for (int i = 0; i < tempSamples.size(); ++i) {
            tempPoints.append(QPointF(static_cast<qreal>(i),
                                      static_cast<qreal>(tempSamples.at(i))));
        }
        tempSeries->replace(tempPoints);
    }

    luxSamples.append(luminosityPercent);
    if (luxSamples.size() > MAX_SAMPLES) {
        luxSamples.removeFirst();
    }
    if (luxSeries) {
        QList<QPointF> luxPoints;
        luxPoints.reserve(luxSamples.size());
        for (int i = 0; i < luxSamples.size(); ++i) {
            luxPoints.append(QPointF(static_cast<qreal>(i),
                                     static_cast<qreal>(luxSamples.at(i))));
        }
        luxSeries->replace(luxPoints);
    }
}