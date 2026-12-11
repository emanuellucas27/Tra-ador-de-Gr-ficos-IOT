#ifndef MQTTCLIENT_H
#define MQTTCLIENT_H

#include <mqtt/async_client.h>

#include <QObject>
#include <QString>
#include <memory>

class MqttClient : public QObject, public virtual mqtt::callback {
    Q_OBJECT

public:
    explicit MqttClient(QObject* parent = nullptr);
    ~MqttClient() override;

public slots:
    void connectToBroker(const QString& host, const QString& clientId = QStringLiteral("qt_mqtt_client"));
    void disconnectFromBroker();
    void publish(const QString& topic, const QString& message, int qos = 1, bool retained = false);
    void subscribe(const QString& topic, int qos = 1);

signals:
    void mqttConnected();
    void mqttDisconnected();
    void messageReceived(const QString& topic, const QString& message);
    void errorOccurred(const QString& error);

public:
    void connected(const std::string& cause) override;
    void connection_lost(const std::string& cause) override;
    void message_arrived(mqtt::const_message_ptr msg) override;

private:
    std::unique_ptr<mqtt::async_client> client;
};

#endif // MQTTCLIENT_H