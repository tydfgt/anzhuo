#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlError>
#include <QJniObject>
#include <android/log.h>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "XunJianTV", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "XunJianTV", __VA_ARGS__)

// 快速退出辅助类
class FastQuit : public QObject {
    Q_OBJECT
public:
    Q_INVOKABLE void quit() {
        QJniObject activity = QJniObject::callStaticObjectMethod(
            "org/qtproject/qt/android/QtNative", "activity",
            "()Landroid/app/Activity;");
        if (activity.isValid()) {
            activity.callMethod<void>("finish");
        }
        ::_exit(0);
    }
};

int main(int argc, char *argv[])
{
    LOGI("App starting...");

    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;

    FastQuit fastQuit;
    engine.rootContext()->setContextProperty("fastQuit", &fastQuit);

    LOGI("Loading QML...");

    const QUrl url(QStringLiteral("qrc:/main.qml"));

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() {
            LOGE("QML object creation FAILED!");
            QCoreApplication::exit(-1);
        },
        Qt::QueuedConnection);

    QObject::connect(
        &engine,
        &QQmlEngine::warnings,
        &app,
        [](const QList<QQmlError> &warnings) {
            for (const auto &w : warnings) {
                LOGE("QML ERROR: %s", qPrintable(w.toString()));
            }
            QCoreApplication::exit(-1);
        });

    engine.load(url);

    if (engine.rootObjects().isEmpty()) {
        LOGE("No root objects after loading QML!");
        return -1;
    }

    LOGI("QML loaded successfully, %d root objects",
         static_cast<int>(engine.rootObjects().size()));

    return app.exec();
}

#include "main.moc"
