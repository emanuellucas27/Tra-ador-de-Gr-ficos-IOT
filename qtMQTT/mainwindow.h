#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QThread>
#include <QList>
#include <QtCharts>

#include "mqttclient.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

public slots:
    void connected();
    void newMessage(const QString& topic, const QString& message);

signals:
    void requestConnect(const QString& host);
    void requestPublish(const QString& topic, const QString& message);
    void requestDisconnect();

private:
    static constexpr int MAX_SAMPLES = 20;

    Ui::MainWindow *ui;

    QThread* mqttThread = nullptr;
    MqttClient* mqttClient = nullptr;

    QLineSeries* tempSeries = nullptr;
    QChart* tempChart = nullptr;
    QValueAxis* tempAxisX = nullptr;
    QValueAxis* tempAxisY = nullptr;
    QList<double> tempSamples;

    QLineSeries* luxSeries = nullptr;
    QChart* luxChart = nullptr;
    QValueAxis* luxAxisX = nullptr;
    QValueAxis* luxAxisY = nullptr;
    QList<int> luxSamples;
};

#endif // MAINWINDOW_H