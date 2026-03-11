#include "mlpack.h"
#include <QtMath>
#include <QDebug>
#include <algorithm>

MLPack::MLPack(QObject *parent) : QObject(parent)
{
}

void MLPack::addReading(const QString &sensorType, float value1, float value2, float value3)
{
    QMutexLocker locker(&mutex);

    SensorReading reading;
    reading.timestamp = QDateTime::currentDateTime();
    reading.sensorType = sensorType;
    reading.values.append(value1);

    if (value2 != 0 || value3 != 0) {
        reading.values.append(value2);
        reading.values.append(value3);
    }

    sensorData[sensorType].append(reading);

    // Ограничиваем историю для производительности
    if (sensorData[sensorType].size() > 1000) {
        sensorData[sensorType].removeFirst();
    }
}

QString MLPack::analyzeAccelerometer(float x, float y, float z)
{
    addReading("accelerometer", x, y, z);

    float magnitude = qSqrt(x*x + y*y + z*z);
    QString analysis = "Акселерометр: ";

    // Анализ движения
    if (magnitude > 15.0) {
        analysis += "ОЧЕНЬ РЕЗКОЕ ДВИЖЕНИЕ! ";
    } else if (magnitude > 10.0) {
        analysis += "Резкое движение. ";
    } else if (magnitude > 5.0) {
        analysis += "Умеренное движение. ";
    } else {
        analysis += "Состояние покоя. ";
    }

    // Анализ ориентации
    if (qAbs(x) > 9.0) {
        analysis += "Устройство повернуто боком. ";
    }
    if (qAbs(y) > 9.0) {
        analysis += "Устройство вертикально. ";
    }
    if (qAbs(z) > 9.0) {
        analysis += "Устройство горизонтально. ";
    }

    // Детекция падения
    if (magnitude < 0.5 && sensorData["accelerometer"].size() > 5) {
        auto recent = getRecentValues("accelerometer", 5);
        float avgMagnitude = 0;
        for (int i = 0; i < recent.size()/3; i++) {
            float mx = recent[i*3];
            float my = recent[i*3 + 1];
            float mz = recent[i*3 + 2];
            avgMagnitude += qSqrt(mx*mx + my*my + mz*mz);
        }
        avgMagnitude /= (recent.size()/3);

        if (avgMagnitude > 9.0 && magnitude < 0.5) {
            analysis += "ВОЗМОЖНО ПАДЕНИЕ!";
        }
    }

    return analysis;
}

QString MLPack::analyzeLightSensor(float lux)
{
    addReading("lightsensor", lux);

    QString analysis = "Освещенность: ";

    // Классификация уровня освещенности
    if (lux < 10) {
        analysis += "Очень темно (ночь/темное помещение). ";
    } else if (lux < 50) {
        analysis += "Слабое освещение (сумерки/пасмурно). ";
    } else if (lux < 200) {
        analysis += "Умеренное освещение (искусственный свет). ";
    } else if (lux < 1000) {
        analysis += "Яркий свет (дневной свет в помещении). ";
    } else {
        analysis += "Очень ярко (прямой солнечный свет). ";
    }

    // Детекция резких изменений
    auto recent = getRecentValues("lightsensor", 10);
    if (recent.size() > 5) {
        float avg = calculateMean(recent);
        float stdDev = calculateStdDev(recent, avg);

        if (stdDev > LUX_CHANGE_THRESHOLD) {
            analysis += "Нестабильное освещение. ";
        }

        // Проверка на вспышку
        if (recent.size() > 2) {
            float lastDiff = qAbs(lux - recent.last());
            if (lastDiff > LUX_CHANGE_THRESHOLD * 3) {
                analysis += "Обнаружена вспышка света! ";
            }
        }
    }

    return analysis;
}

QString MLPack::detectAnomalies()
{
    QString anomalies;
    int anomalyCount = 0;

    QMutexLocker locker(&mutex);

    for (auto it = sensorData.begin(); it != sensorData.end(); ++it) {
        const QString &sensorType = it.key();
        const QVector<SensorReading> &readings = it.value();

        if (readings.size() < 10) continue;

        QVector<float> values;
        for (const auto &reading : readings) {
            for (float val : reading.values) {
                values.append(val);
            }
        }

        float mean = calculateMean(values);
        float stdDev = calculateStdDev(values, mean);

        // Проверка последних показаний на аномалии
        if (!readings.isEmpty()) {
            const auto &last = readings.last();
            for (int i = 0; i < last.values.size(); i++) {
                float zScore = qAbs(last.values[i] - mean) / (stdDev + 0.001); // избегаем деления на 0

                if (zScore > 3.0) {
                    anomalyCount++;
                    anomalies += QString("%1: аномалия (z-score=%2)\n")
                        .arg(sensorType)
                        .arg(zScore, 0, 'f', 2);
                }
            }
        }
    }

    if (anomalyCount == 0) {
        return "Аномалий не обнаружено";
    }

    return QString("Обнаружено %1 аномалий:\n%2").arg(anomalyCount).arg(anomalies);
}

QString MLPack::analyzeTrend(const QVector<float> &values)
{
    if (values.size() < 5) return "Недостаточно данных";

    float slope = calculateTrendSlope(values);

    if (slope > 1.0) {
        return "Резкий рост";
    } else if (slope > 0.1) {
        return "Плавный рост";
    } else if (slope < -1.0) {
        return "Резкое падение";
    } else if (slope < -0.1) {
        return "Плавное падение";
    } else {
        return "Стабильно";
    }
}

float MLPack::calculateTrendSlope(const QVector<float> &values)
{
    if (values.size() < 2) return 0;

    int n = values.size();
    float sumX = 0, sumY = 0, sumXY = 0, sumX2 = 0;

    for (int i = 0; i < n; i++) {
        sumX += i;
        sumY += values[i];
        sumXY += i * values[i];
        sumX2 += i * i;
    }

    float denominator = n * sumX2 - sumX * sumX;
    if (denominator == 0) return 0;

    return (n * sumXY - sumX * sumY) / denominator;
}

bool MLPack::isSuddenMovement(float x, float y, float z)
{
    auto recent = getRecentValues("accelerometer", 3);
    if (recent.size() < 3) return false;

    float currentMagnitude = qSqrt(x*x + y*y + z*z);
    float prevMagnitude = 0;

    for (int i = recent.size() - 3; i < recent.size(); i++) {
        float px = recent[i];
        float py = recent[i+1];
        float pz = recent[i+2];
        prevMagnitude += qSqrt(px*px + py*py + pz*pz);
    }
    prevMagnitude /= 3;

    return qAbs(currentMagnitude - prevMagnitude) > ACC_THRESHOLD;
}

float MLPack::predictNextValue(const QString &sensorType)
{
    auto values = getRecentValues(sensorType, 10);
    if (values.size() < 3) return 0;

    // Простая линейная регрессия для прогноза
    float slope = calculateTrendSlope(values);
    float lastValue = values.last();

    return lastValue + slope;
}

QVariantMap MLPack::getStatistics(const QString &sensorType)
{
    QVariantMap stats;

    QMutexLocker locker(&mutex);

    if (!sensorData.contains(sensorType) || sensorData[sensorType].isEmpty()) {
        stats["error"] = "Нет данных для датчика " + sensorType;
        return stats;
    }

    QVector<float> allValues;
    for (const auto &reading : sensorData[sensorType]) {
        for (float val : reading.values) {
            allValues.append(val);
        }
    }

    float mean = calculateMean(allValues);
    float stdDev = calculateStdDev(allValues, mean);
    float min = *std::min_element(allValues.begin(), allValues.end());
    float max = *std::max_element(allValues.begin(), allValues.end());

    stats["mean"] = mean;
    stats["stdDev"] = stdDev;
    stats["min"] = min;
    stats["max"] = max;
    stats["samples"] = allValues.size();
    stats["trend"] = analyzeTrend(allValues);
    stats["duration"] = sensorData[sensorType].last().timestamp
        .secsTo(sensorData[sensorType].first().timestamp);

    return stats;
}

void MLPack::clearData()
{
    QMutexLocker locker(&mutex);
    sensorData.clear();
}

float MLPack::calculateMean(const QVector<float> &values)
{
    if (values.isEmpty()) return 0;

    float sum = 0;
    for (float v : values) {
        sum += v;
    }
    return sum / values.size();
}

float MLPack::calculateStdDev(const QVector<float> &values, float mean)
{
    if (values.size() < 2) return 0;

    float sum = 0;
    for (float v : values) {
        sum += (v - mean) * (v - mean);
    }
    return qSqrt(sum / (values.size() - 1));
}

QVector<float> MLPack::getRecentValues(const QString &sensorType, int count)
{
    QVector<float> result;

    QMutexLocker locker(&mutex);

    if (!sensorData.contains(sensorType)) return result;

    const auto &readings = sensorData[sensorType];
    int start = qMax(0, readings.size() - count);

    for (int i = start; i < readings.size(); i++) {
        for (float val : readings[i].values) {
            result.append(val);
        }
    }

    return result;
}

bool MLPack::isSpike(float value, const QVector<float> &history)
{
    if (history.size() < 5) return false;

    QVector<float> recent = history.mid(history.size() - 5, 5);
    float mean = calculateMean(recent);
    float stdDev = calculateStdDev(recent, mean);

    return qAbs(value - mean) > 3 * stdDev;
}

float MLPack::calculateMovingAverage(const QVector<float> &values, int windowSize)
{
    if (values.isEmpty()) return 0;

    int n = qMin(windowSize, values.size());
    QVector<float> lastN = values.mid(values.size() - n, n);

    return calculateMean(lastN);
}
