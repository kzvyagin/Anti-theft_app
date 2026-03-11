#ifndef MLPACK_H
#define MLPACK_H

#include <QObject>
#include <QVector>
#include <QMap>
#include <QDateTime>
#include <QMutex>
#include <QVariant>

struct SensorReading {
    QDateTime timestamp;
    QString sensorType;
    QVector<float> values; // Для разных осей
};

struct AnomalyDetection {
    QString type;
    float threshold;
    float currentValue;
    float deviation;
    QString description;
};

class MLPack : public QObject
{
    Q_OBJECT
public:
    explicit MLPack(QObject *parent = nullptr);

    Q_INVOKABLE void addReading(const QString &sensorType, float value1, float value2 = 0, float value3 = 0);
    Q_INVOKABLE QString analyzeAccelerometer(float x, float y, float z);
    Q_INVOKABLE QString analyzeLightSensor(float lux);
    Q_INVOKABLE QString detectAnomalies();
    Q_INVOKABLE void clearData();
    Q_INVOKABLE QVariantMap getStatistics(const QString &sensorType);
    Q_INVOKABLE bool isSuddenMovement(float x, float y, float z);
    Q_INVOKABLE float predictNextValue(const QString &sensorType);

private:
    QMap<QString, QVector<SensorReading>> sensorData;
    QMutex mutex;

    // Пороговые значения для разных датчиков
    static constexpr float ACC_THRESHOLD = 2.5;      // Порог для акселерометра
    static constexpr float GYRO_THRESHOLD = 3.0;     // Порог для гироскопа
    static constexpr float LUX_CHANGE_THRESHOLD = 50.0; // Порог для освещенности

    // Статистические параметры
    float calculateMean(const QVector<float> &values);
    float calculateStdDev(const QVector<float> &values, float mean);
    float calculateMovingAverage(const QVector<float> &values, int windowSize);
    bool isSpike(float value, const QVector<float> &history);
    QVector<float> getRecentValues(const QString &sensorType, int count);

    // Анализ трендов
    QString analyzeTrend(const QVector<float> &values);
    float calculateTrendSlope(const QVector<float> &values);
};

#endif // MLPACK_H
