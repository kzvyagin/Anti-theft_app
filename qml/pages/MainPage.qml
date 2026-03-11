import QtQuick 2.0
import Sailfish.Silica 1.0
import QtSensors 5.2

Page {
    id: mainPage

    property real previousLux: -1
    property real prevAccX: 0
    property real prevAccY: 0
    property real prevAccZ: 0

    // Свойства для анализа ML
    property string mlAnalysis: ""
    property string mlAnomalies: ""
    property var sensorStats: ({})

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: contentColumn.height

        Column {
            id: contentColumn
            width: parent.width
            spacing: Theme.paddingLarge

            PageHeader { title: "Монитор датчиков с ML анализом" }

            // Отображение показаний
            Label {
                id: luxText
                text: lightSensor.reading ? qsTr("%1 lux").arg(lightSensor.reading.illuminance) : qsTr("Unknown")
                color: Theme.highlightColor
                anchors.horizontalCenter: parent.horizontalCenter
            }

            Label {
                id: accText
                text: qsTr("Акселерометр: X=%1, Y=%2, Z=%3")
                    .arg(accelerometer.reading ? accelerometer.reading.x.toFixed(2) : "0.00")
                    .arg(accelerometer.reading ? accelerometer.reading.y.toFixed(2) : "0.00")
                    .arg(accelerometer.reading ? accelerometer.reading.z.toFixed(2) : "0.00")
                color: Theme.highlightColor
                anchors.horizontalCenter: parent.horizontalCenter
                wrapMode: Text.Wrap
            }

            // ML анализ в реальном времени
            SectionHeader { text: "ML Анализ" }

            Label {
                text: mlAnalysis
                color: Theme.secondaryColor
                width: parent.width - 2*Theme.horizontalPageMargin
                x: Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
            }

            Label {
                text: mlAnomalies
                color: "red"
                width: parent.width - 2*Theme.horizontalPageMargin
                x: Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                visible: mlAnomalies.length > 0
            }

            // Статистика
            SectionHeader { text: "Статистика" }

            Repeater {
                model: Object.keys(sensorStats)

                Label {
                    text: modelData + ": " + JSON.stringify(sensorStats[modelData], null, 2)
                    color: Theme.secondaryColor
                    width: parent.width - 2*Theme.horizontalPageMargin
                    x: Theme.horizontalPageMargin
                    wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontSizeExtraSmall
                }
            }

            // Кнопки управления
            Button {
                text: "Просмотреть логи"
                onClicked: pageStack.push(Qt.resolvedUrl("LogsPage.qml"))
                anchors.horizontalCenter: parent.horizontalCenter
            }

            Button {
                text: "Сохранить логи"
                onClicked: saveLogs()
                anchors.horizontalCenter: parent.horizontalCenter
            }

            Button {
                text: "Анализ аномалий"
                onClicked: {
                    mlAnomalies = mlPack.detectAnomalies()
                    updateStatistics()
                }
                anchors.horizontalCenter: parent.horizontalCenter
            }

            Button {
                text: "Очистить данные ML"
                onClicked: {
                    mlPack.clearData()
                    mlAnalysis = "Данные очищены"
                    mlAnomalies = ""
                    sensorStats = ({})
                }
                anchors.horizontalCenter: parent.horizontalCenter
            }
        }
    }

    LightSensor {
        id: lightSensor
        active: true
        onReadingChanged: {
            if (reading) {
                var lux = reading.illuminance;
                appWindow.bufferLog("LightSensor", qsTr("%1 lux").arg(lux));

                // ML анализ освещенности
                mlAnalysis = mlPack.analyzeLightSensor(lux);

                if (previousLux >= 0 && Math.abs(lux - previousLux) > appWindow.luxChangeThreshold) {
                    luxText.color = "red";
                    appWindow.addLog("LightSensor", "Резкое изменение освещённости: Δ=" +
                                   Math.abs(lux - previousLux).toFixed(2) + " lux");
                } else {
                    luxText.color = Theme.highlightColor;
                }
                previousLux = lux;
            }
        }
    }

    Accelerometer {
        id: accelerometer
        active: true
        onReadingChanged: {
            if (reading) {
                var dx = Math.abs(reading.x - prevAccX);
                var dy = Math.abs(reading.y - prevAccY);
                var dz = Math.abs(reading.z - prevAccZ);

                // ML анализ акселерометра
                mlAnalysis = mlPack.analyzeAccelerometer(reading.x, reading.y, reading.z);

                var isSuddenMove = dx > appWindow.accThreshold ||
                                 dy > appWindow.accThreshold ||
                                 dz > appWindow.accThreshold;

                appWindow.bufferLog("Accelerometer", qsTr("X=%1, Y=%2, Z=%3")
                    .arg(reading.x.toFixed(2))
                    .arg(reading.y.toFixed(2))
                    .arg(reading.z.toFixed(2)));

                if (isSuddenMove) {
                    accText.color = "red";
                    appWindow.addLog("Accelerometer", "Резкое изменение: ΔX=" +
                                   dx.toFixed(2) + ", ΔY=" + dy.toFixed(2) + ", ΔZ=" + dz.toFixed(2));
                } else {
                    accText.color = Theme.highlightColor;
                }

                prevAccX = reading.x;
                prevAccY = reading.y;
                prevAccZ = reading.z;
            }
        }
    }

    Timer {
        interval: 5000
        running: true
        repeat: true
        onTriggered: updateStatistics()
    }

    function updateStatistics() {
        sensorStats = {
            "accelerometer": mlPack.getStatistics("accelerometer"),
            "lightsensor": mlPack.getStatistics("lightsensor")
        }
    }

    function saveLogs() {
        // Реализация сохранения...
        console.log("Логи сохранены");
    }
}
