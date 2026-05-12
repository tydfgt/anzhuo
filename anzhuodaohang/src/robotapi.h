#ifndef ROBOTAPI_H
#define ROBOTAPI_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QAtomicInt>
#include <QVariantList>

class RobotAPI : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
    Q_PROPERTY(QString token READ token NOTIFY tokenChanged)
    Q_PROPERTY(QString baseUrl READ baseUrl WRITE setBaseUrl NOTIFY baseUrlChanged)

    // Robot status properties
    Q_PROPERTY(double batteryPercentage READ batteryPercentage NOTIFY statusUpdated)
    Q_PROPERTY(double worldX READ worldX NOTIFY statusUpdated)
    Q_PROPERTY(double worldY READ worldY NOTIFY statusUpdated)
    Q_PROPERTY(double theta READ theta NOTIFY statusUpdated)
    Q_PROPERTY(bool emergencyStop READ emergencyStop NOTIFY statusUpdated)
    Q_PROPERTY(bool lidar READ lidar NOTIFY statusUpdated)
    Q_PROPERTY(bool imu READ imu NOTIFY statusUpdated)
    Q_PROPERTY(bool odom READ odom NOTIFY statusUpdated)
    Q_PROPERTY(bool gps READ gps NOTIFY statusUpdated)
    Q_PROPERTY(int anticollision READ anticollision NOTIFY statusUpdated)
    Q_PROPERTY(int currentWorking READ currentWorking NOTIFY statusUpdated)
    Q_PROPERTY(int ultrasonic READ ultrasonic NOTIFY statusUpdated)
    Q_PROPERTY(int ultrasonicNum READ ultrasonicNum NOTIFY statusUpdated)
    Q_PROPERTY(int ultrasonicGetObs READ ultrasonicGetObs NOTIFY statusUpdated)
    Q_PROPERTY(int cameraNum READ cameraNum NOTIFY statusUpdated)
    Q_PROPERTY(int charge READ charge NOTIFY statusUpdated)
    Q_PROPERTY(int error READ error NOTIFY statusUpdated)
    Q_PROPERTY(int io READ io NOTIFY statusUpdated)
    Q_PROPERTY(int rechargeRes READ rechargeRes NOTIFY statusUpdated)
    Q_PROPERTY(int type READ type NOTIFY statusUpdated)
    Q_PROPERTY(int lidarNum READ lidarNum NOTIFY statusUpdated)
    Q_PROPERTY(int gpsNum READ gpsNum NOTIFY statusUpdated)
    Q_PROPERTY(QString mapName READ mapName NOTIFY statusUpdated)
    Q_PROPERTY(QString currentMapName READ currentMapName NOTIFY statusUpdated)
    Q_PROPERTY(bool mapScanEx READ mapScanEx NOTIFY statusUpdated)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(int pollIntervalMs READ pollIntervalMs WRITE setPollIntervalMs NOTIFY pollIntervalMsChanged)

    // GPS properties
    Q_PROPERTY(double gpsLatitude READ gpsLatitude NOTIFY gpsUpdated)
    Q_PROPERTY(double gpsLongitude READ gpsLongitude NOTIFY gpsUpdated)
    Q_PROPERTY(double gpsAltitude READ gpsAltitude NOTIFY gpsUpdated)
    Q_PROPERTY(double gpsYaw READ gpsYaw NOTIFY gpsUpdated)
    Q_PROPERTY(int gpsStatus READ gpsStatus NOTIFY gpsUpdated)
    Q_PROPERTY(int gpsService READ gpsService NOTIFY gpsUpdated)

    // Mapping properties
    Q_PROPERTY(bool mapping READ mapping NOTIFY mappingChanged)
    Q_PROPERTY(QString mappingMapName READ mappingMapName NOTIFY mappingChanged)
    Q_PROPERTY(QString mapImageUrl READ mapImageUrl NOTIFY mapImageUrlChanged)
    Q_PROPERTY(QVariantList mapList READ mapList NOTIFY mapListUpdated)
    Q_PROPERTY(QString useMap READ useMap NOTIFY useMapChanged)

public:
    explicit RobotAPI(QObject *parent = nullptr);
    ~RobotAPI();

    bool connected() const { return m_connected; }
    QString token() const { return m_token; }
    QString baseUrl() const { return m_baseUrl; }
    void setBaseUrl(const QString &url);

    double batteryPercentage() const { return m_batteryPercentage; }
    double worldX() const { return m_worldX; }
    double worldY() const { return m_worldY; }
    double theta() const { return m_theta; }
    bool emergencyStop() const { return m_emergencyStop; }
    bool lidar() const { return m_lidar; }
    bool imu() const { return m_imu; }
    bool odom() const { return m_odom; }
    bool gps() const { return m_gps; }
    int anticollision() const { return m_anticollision; }
    int currentWorking() const { return m_currentWorking; }
    int ultrasonic() const { return m_ultrasonic; }
    int ultrasonicNum() const { return m_ultrasonicNum; }
    int ultrasonicGetObs() const { return m_ultrasonicGetObs; }
    int cameraNum() const { return m_cameraNum; }
    int charge() const { return m_charge; }
    int error() const { return m_error; }
    int io() const { return m_io; }
    int rechargeRes() const { return m_rechargeRes; }
    int type() const { return m_type; }
    int lidarNum() const { return m_lidarNum; }
    int gpsNum() const { return m_gpsNum; }
    QString mapName() const { return m_mapName; }
    QString currentMapName() const { return m_currentMapName; }
    bool mapScanEx() const { return m_mapScanEx; }
    QString lastError() const { return m_lastError; }
    int pollIntervalMs() const { return m_pollIntervalMs; }
    void setPollIntervalMs(int ms);

    double gpsLatitude() const { return m_gpsLatitude; }
    double gpsLongitude() const { return m_gpsLongitude; }
    double gpsAltitude() const { return m_gpsAltitude; }
    double gpsYaw() const { return m_gpsYaw; }
    int gpsStatus() const { return m_gpsStatus; }
    int gpsService() const { return m_gpsService; }

    bool mapping() const { return m_mapping; }
    QString mappingMapName() const { return m_mappingMapName; }
    QString mapImageUrl() const { return m_mapImageUrl; }
    QVariantList mapList() const { return m_mapList; }
    QString useMap() const { return m_useMap; }
    QString mapEditorImageUrl() const { return m_mapEditorImageUrl; }
    QString obstacleData() const { return m_obstacleData; }

    Q_INVOKABLE void login(const QString &userCode = "admin", const QString &password = "admin123");
    Q_INVOKABLE void logout();
    Q_INVOKABLE void fetchStatus();
    Q_INVOKABLE void fetchGps();
    Q_INVOKABLE void setPaused(bool paused);

    // Mapping API
    Q_INVOKABLE void beginMap(const QString &mapName);
    Q_INVOKABLE void stopScanMap();
    Q_INVOKABLE void cancelScanMap();
    Q_INVOKABLE void refreshMapImage();
    Q_INVOKABLE void fetchMapList();
    Q_INVOKABLE void fetchMapPng(const QString &mapName);
    Q_INVOKABLE void fetchSingleMapInfo(const QString &mapName);
    Q_INVOKABLE void fetchUseMap();
    Q_INVOKABLE void switchMap(const QString &mapName);
    Q_INVOKABLE void deleteMap(const QString &mapName);

    // Obstacle & Map Edit API
    Q_INVOKABLE void getObstacle(const QString &mapName);
    Q_INVOKABLE void setObstacle(const QString &mapName, const QString &json);
    Q_INVOKABLE void editMap(const QString &mapName, const QString &json);

    // Map editor image
    Q_PROPERTY(QString mapEditorImageUrl READ mapEditorImageUrl NOTIFY mapEditorImageUrlChanged)
    Q_PROPERTY(QString obstacleData READ obstacleData NOTIFY obstacleDataChanged)

signals:
    void connectedChanged();
    void tokenChanged();
    void baseUrlChanged();
    void statusUpdated();
    void lastErrorChanged();
    void pollIntervalMsChanged();
    void loginSuccess();
    void loginFailed(const QString &reason);
    void gpsUpdated();
    void mappingChanged();
    void mapImageUrlChanged();
    void mapListUpdated();
    void useMapChanged();
    void obstacleDataChanged();
    void mapEditorImageUrlChanged();
    void mapImageReady(const QString &path);
    void commandResult(const QString &cmd, bool success, const QString &msg);

private:
    QNetworkAccessManager *m_net;
    QTimer *m_pollTimer;
    QNetworkReply *m_pendingReply = nullptr;

    bool m_connected = false;
    QString m_token;
    QString m_baseUrl = "http://192.168.1.102:8888";

    double m_batteryPercentage = 0;
    double m_worldX = 0;
    double m_worldY = 0;
    double m_theta = 0;
    bool m_emergencyStop = false;
    bool m_lidar = false;
    bool m_imu = false;
    bool m_odom = false;
    bool m_gps = false;
    int m_anticollision = 0;
    int m_currentWorking = 0;
    int m_ultrasonic = 0;
    int m_ultrasonicNum = 0;
    int m_ultrasonicGetObs = 0;
    int m_cameraNum = 0;
    int m_charge = 0;
    int m_error = 0;
    int m_io = 0;
    int m_rechargeRes = 0;
    int m_type = 0;
    int m_lidarNum = 0;
    int m_gpsNum = 0;
    QString m_mapName;
    QString m_currentMapName;
    bool m_mapScanEx = false;
    QString m_lastError;
    int m_pollIntervalMs = 1000;

    double m_gpsLatitude = 0;
    double m_gpsLongitude = 0;
    double m_gpsAltitude = 0;
    double m_gpsYaw = 0;
    int m_gpsStatus = -1;
    int m_gpsService = 0;
    QAtomicInt m_paused = 0;
    QAtomicInt m_alive = 1;

    bool m_mapping = false;
    QString m_mappingMapName;
    QString m_mapImageUrl;
    QVariantList m_mapList;
    QString m_useMap;
    QString m_mapEditorImageUrl;
    QString m_obstacleData;
    QTimer *m_mapImageTimer = nullptr;

    void setError(const QString &err);
};

#endif
