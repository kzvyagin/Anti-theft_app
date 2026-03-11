#include <auroraapp.h>
#include <QtQuick>
#include "LogSaver.h"
#include "mlpack.h"

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> application(Aurora::Application::application(argc, argv));
    application->setOrganizationName(QStringLiteral("ru.template"));
    application->setApplicationName(QStringLiteral("untitled2"));

    QScopedPointer<QQuickView> view(Aurora::Application::createView());

    // Создаем объекты
    LogSaver logSaver;
    MLPack mlPack;

    // Регистрируем в QML контексте
    QQmlContext *context = view->rootContext();
    context->setContextProperty("logSaver", &logSaver);
    context->setContextProperty("mlPack", &mlPack);

    // Загружаем QML
    view->setSource(Aurora::Application::pathTo(QStringLiteral("qml/untitled2.qml")));
    view->show();

    return application->exec();
}
