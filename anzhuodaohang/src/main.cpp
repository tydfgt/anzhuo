#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QCoreApplication>
#include "src/mapgridmodel.h"
#include "src/agvcontroller.h"
#include "src/navigationengine.h"
#include "src/robotapi.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName("AGVNav");
    app.setApplicationName("AGV Navigator");

    QQuickStyle::setStyle("Material");

    MapGridModel mapModel;
    AGVController agvController;
    NavigationEngine navEngine;
    RobotAPI robotAPI;

    QObject::connect(&navEngine, &NavigationEngine::pathGenerated,
                     &agvController, &AGVController::onPathReceived);
    QObject::connect(&agvController, &AGVController::positionChanged,
                     &mapModel, &MapGridModel::updateAGVPosition);
    QObject::connect(&agvController, &AGVController::positionChanged,
                     &navEngine, &NavigationEngine::onAGVPositionUpdated);

    // Pause/resume API polling on app background/foreground
    QObject::connect(&app, &QGuiApplication::applicationStateChanged,
                     [&robotAPI, &agvController](Qt::ApplicationState state) {
                         bool paused = (state != Qt::ApplicationActive);
                         robotAPI.setPaused(paused);
                         agvController.setPaused(paused);
                     });

    QQmlApplicationEngine engine;

    engine.rootContext()->setContextProperty("mapModel", &mapModel);
    engine.rootContext()->setContextProperty("agvController", &agvController);
    engine.rootContext()->setContextProperty("navEngine", &navEngine);
    engine.rootContext()->setContextProperty("robotAPI", &robotAPI);

    engine.load(QUrl(QStringLiteral("qrc:/qml/main.qml")));

    return app.exec();
}
