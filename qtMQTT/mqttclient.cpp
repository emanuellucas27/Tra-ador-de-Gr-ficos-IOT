#include "mqttclient.h"

#include <QDebug>
#include <QThread>

namespace {
QString buildMqttUri(const QString& host) {
    QString trimmed = host.trimmed();
    if (trimmed.startsWith("tcp://", Qt::CaseInsensitive) ||
        trimmed.startsWith("ws://", Qt::CaseInsensitive) ||
        trimmed.startsWith("ssl://", Qt::CaseInsensitive) ||
        trimmed.startsWith("wss://", Qt::CaseInsensitive)) {
        return trimmed;
    }
    if (trimmed.contains(':')) {
        return "tcp://" + trimmed;
    }
    return "tcp://" + trimmed + ":1883";
}
}

MqttClient::MqttClient(QObject* parent) : QObject{parent} {}

MqttClient::~MqttClient() {
    disconnectFromBroker();
    client.reset();
}

void MqttClient::connectToBroker(const QString& host, const QString& clientId) {
    const QString uri = buildMqttUri(host);
    const std::string id =
        clientId.trimmed().isEmpty() ? "Qt-Paho-Client-DCA3303"
                                     : clientId.trimmed().toStdString();

    try {
        if (client) {
            disconnectFromBroker();
            client.reset();
        }

        client = std::make_unique<mqtt::async_client>(uri.toStdString(), id);
        client->set_callback(*this);

        mqtt::connect_options connOpts;
        connOpts.set_clean_session(true);

        qDebug() << "Iniciando conexao MQTT para" << uri
                 << "na thread:" << QThread::currentThread();

        client->connect(connOpts);
    } catch (const mqtt::exception& e) {
        emit errorOccurred(QString::fromStdString(e.what()));
    }
}

void MqttClient::connected(const std::string& cause) {
    Q_UNUSED(cause);

    qDebug() << "MqttClient: MQTT conectado";
    emit mqttConnected();

    subscribe("dca3303-ufrn/esp32-01/sensor_data", 1);
}

void MqttClient::connection_lost(const std::string& cause) {
    qDebug() << "MQTT desconectado:" << QString::fromStdString(cause);
    emit mqttDisconnected();
}

void MqttClient::message_arrived(mqtt::const_message_ptr msg) {
    if (!msg) return;

    const QString topic = QString::fromStdString(msg->get_topic());
    const QString message = QString::fromStdString(msg->to_string());

    qDebug() << "Mensagem MQTT recebida";
    qDebug() << "Topico:" << topic;
    qDebug() << "Mensagem:" << message;

    emit messageReceived(topic, message);
}

void MqttClient::publish(const QString& topic, const QString& message, int qos,
                         bool retained) {
    if (!client || !client->is_connected()) return;

    try {
        auto msg = mqtt::make_message(topic.toStdString(), message.toStdString());
        msg->set_qos(qos);
        msg->set_retained(retained);
        client->publish(msg);
    } catch (const mqtt::exception& e) {
        emit errorOccurred(QString::fromStdString(e.what()));
    }
}

void MqttClient::subscribe(const QString& topic, int qos) {
    if (!client || !client->is_connected()) return;

    try {
        client->subscribe(topic.toStdString(), qos);
    } catch (const mqtt::exception& e) {
        emit errorOccurred(QString::fromStdString(e.what()));
    }
}

void MqttClient::disconnectFromBroker() {
    if (!client) return;

    try {
        if (client->is_connected()) {
            client->disconnect()->wait();
        }
    } catch (const mqtt::exception& e) {
        qDebug() << "Erro ao desconectar:" << QString::fromStdString(e.what());
    }
}