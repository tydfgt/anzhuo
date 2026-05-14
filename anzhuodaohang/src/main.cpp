#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QCoreApplication>
#include "src/mapgridmodel.h"
#include "src/agvcontroller.h"
#include "src/navigationengine.h"
#include "src/robotapi.h"
#include "src/piapi.h"
#include "src/mjpegstreamer.h"
#include "src/mjpegvideoitem.h"
#include "src/audiostreamer.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName("AGVNav");
    app.setApplicationName("粤水电履带机器人");

    QQuickStyle::setStyle("Material");

    MapGridModel mapModel;
    AGVController agvController;
    NavigationEngine navEngine;
    RobotAPI robotAPI;
    PiAPI piAPI;
    MjpegStreamer mjpegStreamer;
    AudioStreamer audioStreamer;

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

    qmlRegisterType<MjpegVideoItem>("AGVNav", 1, 0, "MjpegVideoItem");

    engine.rootContext()->setContextProperty("mapModel", &mapModel);
    engine.rootContext()->setContextProperty("agvController", &agvController);
    engine.rootContext()->setContextProperty("navEngine", &navEngine);
    engine.rootContext()->setContextProperty("robotAPI", &robotAPI);
    engine.rootContext()->setContextProperty("piAPI", &piAPI);
    engine.rootContext()->setContextProperty("mjpegStreamer", &mjpegStreamer);
    engine.rootContext()->setContextProperty("audioStreamer", &audioStreamer);

    engine.load(QUrl(QStringLiteral("qrc:/qml/main.qml")));

    return app.exec();
}
