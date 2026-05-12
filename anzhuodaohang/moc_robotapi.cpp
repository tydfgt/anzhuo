/****************************************************************************
** Meta object code from reading C++ file 'robotapi.h'
**
** Created by: The Qt Meta Object Compiler version 68 (Qt 6.8.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "src/robotapi.h"
#include <QtNetwork/QSslError>
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'robotapi.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 68
#error "This file was generated using the moc from 6.8.3. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {
struct qt_meta_tag_ZN8RobotAPIE_t {};
} // unnamed namespace


#ifdef QT_MOC_HAS_STRINGDATA
static constexpr auto qt_meta_stringdata_ZN8RobotAPIE = QtMocHelpers::stringData(
    "RobotAPI",
    "connectedChanged",
    "",
    "tokenChanged",
    "baseUrlChanged",
    "statusUpdated",
    "lastErrorChanged",
    "pollIntervalMsChanged",
    "loginSuccess",
    "loginFailed",
    "reason",
    "gpsUpdated",
    "mappingChanged",
    "mapImageUrlChanged",
    "mapListUpdated",
    "useMapChanged",
    "obstacleDataChanged",
    "mapEditorImageUrlChanged",
    "mapImageReady",
    "path",
    "commandResult",
    "cmd",
    "success",
    "msg",
    "login",
    "userCode",
    "password",
    "logout",
    "fetchStatus",
    "fetchGps",
    "setPaused",
    "paused",
    "beginMap",
    "mapName",
    "stopScanMap",
    "cancelScanMap",
    "refreshMapImage",
    "fetchMapList",
    "fetchMapPng",
    "fetchSingleMapInfo",
    "fetchUseMap",
    "switchMap",
    "deleteMap",
    "getObstacle",
    "setObstacle",
    "json",
    "editMap",
    "connected",
    "token",
    "baseUrl",
    "batteryPercentage",
    "worldX",
    "worldY",
    "theta",
    "emergencyStop",
    "lidar",
    "imu",
    "odom",
    "gps",
    "anticollision",
    "currentWorking",
    "ultrasonic",
    "ultrasonicNum",
    "ultrasonicGetObs",
    "cameraNum",
    "charge",
    "error",
    "io",
    "rechargeRes",
    "type",
    "lidarNum",
    "gpsNum",
    "currentMapName",
    "mapScanEx",
    "lastError",
    "pollIntervalMs",
    "gpsLatitude",
    "gpsLongitude",
    "gpsAltitude",
    "gpsYaw",
    "gpsStatus",
    "gpsService",
    "mapping",
    "mappingMapName",
    "mapImageUrl",
    "mapList",
    "QVariantList",
    "useMap",
    "mapEditorImageUrl",
    "obstacleData"
);
#else  // !QT_MOC_HAS_STRINGDATA
#error "qtmochelpers.h not found or too old."
#endif // !QT_MOC_HAS_STRINGDATA

Q_CONSTINIT static const uint qt_meta_data_ZN8RobotAPIE[] = {

 // content:
      12,       // revision
       0,       // classname
       0,    0, // classinfo
      37,   14, // methods
      43,  311, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
      17,       // signalCount

 // signals: name, argc, parameters, tag, flags, initial metatype offsets
       1,    0,  236,    2, 0x06,   44 /* Public */,
       3,    0,  237,    2, 0x06,   45 /* Public */,
       4,    0,  238,    2, 0x06,   46 /* Public */,
       5,    0,  239,    2, 0x06,   47 /* Public */,
       6,    0,  240,    2, 0x06,   48 /* Public */,
       7,    0,  241,    2, 0x06,   49 /* Public */,
       8,    0,  242,    2, 0x06,   50 /* Public */,
       9,    1,  243,    2, 0x06,   51 /* Public */,
      11,    0,  246,    2, 0x06,   53 /* Public */,
      12,    0,  247,    2, 0x06,   54 /* Public */,
      13,    0,  248,    2, 0x06,   55 /* Public */,
      14,    0,  249,    2, 0x06,   56 /* Public */,
      15,    0,  250,    2, 0x06,   57 /* Public */,
      16,    0,  251,    2, 0x06,   58 /* Public */,
      17,    0,  252,    2, 0x06,   59 /* Public */,
      18,    1,  253,    2, 0x06,   60 /* Public */,
      20,    3,  256,    2, 0x06,   62 /* Public */,

 // methods: name, argc, parameters, tag, flags, initial metatype offsets
      24,    2,  263,    2, 0x02,   66 /* Public */,
      24,    1,  268,    2, 0x22,   69 /* Public | MethodCloned */,
      24,    0,  271,    2, 0x22,   71 /* Public | MethodCloned */,
      27,    0,  272,    2, 0x02,   72 /* Public */,
      28,    0,  273,    2, 0x02,   73 /* Public */,
      29,    0,  274,    2, 0x02,   74 /* Public */,
      30,    1,  275,    2, 0x02,   75 /* Public */,
      32,    1,  278,    2, 0x02,   77 /* Public */,
      34,    0,  281,    2, 0x02,   79 /* Public */,
      35,    0,  282,    2, 0x02,   80 /* Public */,
      36,    0,  283,    2, 0x02,   81 /* Public */,
      37,    0,  284,    2, 0x02,   82 /* Public */,
      38,    1,  285,    2, 0x02,   83 /* Public */,
      39,    1,  288,    2, 0x02,   85 /* Public */,
      40,    0,  291,    2, 0x02,   87 /* Public */,
      41,    1,  292,    2, 0x02,   88 /* Public */,
      42,    1,  295,    2, 0x02,   90 /* Public */,
      43,    1,  298,    2, 0x02,   92 /* Public */,
      44,    2,  301,    2, 0x02,   94 /* Public */,
      46,    2,  306,    2, 0x02,   97 /* Public */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   10,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   19,
    QMetaType::Void, QMetaType::QString, QMetaType::Bool, QMetaType::QString,   21,   22,   23,

 // methods: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,   25,   26,
    QMetaType::Void, QMetaType::QString,   25,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,   31,
    QMetaType::Void, QMetaType::QString,   33,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   33,
    QMetaType::Void, QMetaType::QString,   33,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   33,
    QMetaType::Void, QMetaType::QString,   33,
    QMetaType::Void, QMetaType::QString,   33,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,   33,   45,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,   33,   45,

 // properties: name, type, flags, notifyId, revision
      47, QMetaType::Bool, 0x00015001, uint(0), 0,
      48, QMetaType::QString, 0x00015001, uint(1), 0,
      49, QMetaType::QString, 0x00015103, uint(2), 0,
      50, QMetaType::Double, 0x00015001, uint(3), 0,
      51, QMetaType::Double, 0x00015001, uint(3), 0,
      52, QMetaType::Double, 0x00015001, uint(3), 0,
      53, QMetaType::Double, 0x00015001, uint(3), 0,
      54, QMetaType::Bool, 0x00015001, uint(3), 0,
      55, QMetaType::Bool, 0x00015001, uint(3), 0,
      56, QMetaType::Bool, 0x00015001, uint(3), 0,
      57, QMetaType::Bool, 0x00015001, uint(3), 0,
      58, QMetaType::Bool, 0x00015001, uint(3), 0,
      59, QMetaType::Int, 0x00015001, uint(3), 0,
      60, QMetaType::Int, 0x00015001, uint(3), 0,
      61, QMetaType::Int, 0x00015001, uint(3), 0,
      62, QMetaType::Int, 0x00015001, uint(3), 0,
      63, QMetaType::Int, 0x00015001, uint(3), 0,
      64, QMetaType::Int, 0x00015001, uint(3), 0,
      65, QMetaType::Int, 0x00015001, uint(3), 0,
      66, QMetaType::Int, 0x00015001, uint(3), 0,
      67, QMetaType::Int, 0x00015001, uint(3), 0,
      68, QMetaType::Int, 0x00015001, uint(3), 0,
      69, QMetaType::Int, 0x00015001, uint(3), 0,
      70, QMetaType::Int, 0x00015001, uint(3), 0,
      71, QMetaType::Int, 0x00015001, uint(3), 0,
      33, QMetaType::QString, 0x00015001, uint(3), 0,
      72, QMetaType::QString, 0x00015001, uint(3), 0,
      73, QMetaType::Bool, 0x00015001, uint(3), 0,
      74, QMetaType::QString, 0x00015001, uint(4), 0,
      75, QMetaType::Int, 0x00015103, uint(5), 0,
      76, QMetaType::Double, 0x00015001, uint(8), 0,
      77, QMetaType::Double, 0x00015001, uint(8), 0,
      78, QMetaType::Double, 0x00015001, uint(8), 0,
      79, QMetaType::Double, 0x00015001, uint(8), 0,
      80, QMetaType::Int, 0x00015001, uint(8), 0,
      81, QMetaType::Int, 0x00015001, uint(8), 0,
      82, QMetaType::Bool, 0x00015001, uint(9), 0,
      83, QMetaType::QString, 0x00015001, uint(9), 0,
      84, QMetaType::QString, 0x00015001, uint(10), 0,
      85, 0x80000000 | 86, 0x00015009, uint(11), 0,
      87, QMetaType::QString, 0x00015001, uint(12), 0,
      88, QMetaType::QString, 0x00015001, uint(14), 0,
      89, QMetaType::QString, 0x00015001, uint(13), 0,

       0        // eod
};

Q_CONSTINIT const QMetaObject RobotAPI::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_ZN8RobotAPIE.offsetsAndSizes,
    qt_meta_data_ZN8RobotAPIE,
    qt_static_metacall,
    nullptr,
    qt_incomplete_metaTypeArray<qt_meta_tag_ZN8RobotAPIE_t,
        // property 'connected'
        QtPrivate::TypeAndForceComplete<bool, std::true_type>,
        // property 'token'
        QtPrivate::TypeAndForceComplete<QString, std::true_type>,
        // property 'baseUrl'
        QtPrivate::TypeAndForceComplete<QString, std::true_type>,
        // property 'batteryPercentage'
        QtPrivate::TypeAndForceComplete<double, std::true_type>,
        // property 'worldX'
        QtPrivate::TypeAndForceComplete<double, std::true_type>,
        // property 'worldY'
        QtPrivate::TypeAndForceComplete<double, std::true_type>,
        // property 'theta'
        QtPrivate::TypeAndForceComplete<double, std::true_type>,
        // property 'emergencyStop'
        QtPrivate::TypeAndForceComplete<bool, std::true_type>,
        // property 'lidar'
        QtPrivate::TypeAndForceComplete<bool, std::true_type>,
        // property 'imu'
        QtPrivate::TypeAndForceComplete<bool, std::true_type>,
        // property 'odom'
        QtPrivate::TypeAndForceComplete<bool, std::true_type>,
        // property 'gps'
        QtPrivate::TypeAndForceComplete<bool, std::true_type>,
        // property 'anticollision'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'currentWorking'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'ultrasonic'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'ultrasonicNum'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'ultrasonicGetObs'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'cameraNum'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'charge'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'error'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'io'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'rechargeRes'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'type'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'lidarNum'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'gpsNum'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'mapName'
        QtPrivate::TypeAndForceComplete<QString, std::true_type>,
        // property 'currentMapName'
        QtPrivate::TypeAndForceComplete<QString, std::true_type>,
        // property 'mapScanEx'
        QtPrivate::TypeAndForceComplete<bool, std::true_type>,
        // property 'lastError'
        QtPrivate::TypeAndForceComplete<QString, std::true_type>,
        // property 'pollIntervalMs'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'gpsLatitude'
        QtPrivate::TypeAndForceComplete<double, std::true_type>,
        // property 'gpsLongitude'
        QtPrivate::TypeAndForceComplete<double, std::true_type>,
        // property 'gpsAltitude'
        QtPrivate::TypeAndForceComplete<double, std::true_type>,
        // property 'gpsYaw'
        QtPrivate::TypeAndForceComplete<double, std::true_type>,
        // property 'gpsStatus'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'gpsService'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'mapping'
        QtPrivate::TypeAndForceComplete<bool, std::true_type>,
        // property 'mappingMapName'
        QtPrivate::TypeAndForceComplete<QString, std::true_type>,
        // property 'mapImageUrl'
        QtPrivate::TypeAndForceComplete<QString, std::true_type>,
        // property 'mapList'
        QtPrivate::TypeAndForceComplete<QVariantList, std::true_type>,
        // property 'useMap'
        QtPrivate::TypeAndForceComplete<QString, std::true_type>,
        // property 'mapEditorImageUrl'
        QtPrivate::TypeAndForceComplete<QString, std::true_type>,
        // property 'obstacleData'
        QtPrivate::TypeAndForceComplete<QString, std::true_type>,
        // Q_OBJECT / Q_GADGET
        QtPrivate::TypeAndForceComplete<RobotAPI, std::true_type>,
        // method 'connectedChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'tokenChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'baseUrlChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'statusUpdated'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'lastErrorChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'pollIntervalMsChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'loginSuccess'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'loginFailed'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'gpsUpdated'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'mappingChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'mapImageUrlChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'mapListUpdated'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'useMapChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'obstacleDataChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'mapEditorImageUrlChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'mapImageReady'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'commandResult'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<bool, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'login'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'login'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'login'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'logout'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'fetchStatus'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'fetchGps'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'setPaused'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<bool, std::false_type>,
        // method 'beginMap'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'stopScanMap'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'cancelScanMap'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'refreshMapImage'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'fetchMapList'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'fetchMapPng'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'fetchSingleMapInfo'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'fetchUseMap'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'switchMap'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'deleteMap'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'getObstacle'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'setObstacle'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'editMap'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>
    >,
    nullptr
} };

void RobotAPI::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<RobotAPI *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->connectedChanged(); break;
        case 1: _t->tokenChanged(); break;
        case 2: _t->baseUrlChanged(); break;
        case 3: _t->statusUpdated(); break;
        case 4: _t->lastErrorChanged(); break;
        case 5: _t->pollIntervalMsChanged(); break;
        case 6: _t->loginSuccess(); break;
        case 7: _t->loginFailed((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 8: _t->gpsUpdated(); break;
        case 9: _t->mappingChanged(); break;
        case 10: _t->mapImageUrlChanged(); break;
        case 11: _t->mapListUpdated(); break;
        case 12: _t->useMapChanged(); break;
        case 13: _t->obstacleDataChanged(); break;
        case 14: _t->mapEditorImageUrlChanged(); break;
        case 15: _t->mapImageReady((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 16: _t->commandResult((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<bool>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[3]))); break;
        case 17: _t->login((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2]))); break;
        case 18: _t->login((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 19: _t->login(); break;
        case 20: _t->logout(); break;
        case 21: _t->fetchStatus(); break;
        case 22: _t->fetchGps(); break;
        case 23: _t->setPaused((*reinterpret_cast< std::add_pointer_t<bool>>(_a[1]))); break;
        case 24: _t->beginMap((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 25: _t->stopScanMap(); break;
        case 26: _t->cancelScanMap(); break;
        case 27: _t->refreshMapImage(); break;
        case 28: _t->fetchMapList(); break;
        case 29: _t->fetchMapPng((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 30: _t->fetchSingleMapInfo((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 31: _t->fetchUseMap(); break;
        case 32: _t->switchMap((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 33: _t->deleteMap((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 34: _t->getObstacle((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 35: _t->setObstacle((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2]))); break;
        case 36: _t->editMap((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _q_method_type = void (RobotAPI::*)();
            if (_q_method_type _q_method = &RobotAPI::connectedChanged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 0;
                return;
            }
        }
        {
            using _q_method_type = void (RobotAPI::*)();
            if (_q_method_type _q_method = &RobotAPI::tokenChanged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 1;
                return;
            }
        }
        {
            using _q_method_type = void (RobotAPI::*)();
            if (_q_method_type _q_method = &RobotAPI::baseUrlChanged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 2;
                return;
            }
        }
        {
            using _q_method_type = void (RobotAPI::*)();
            if (_q_method_type _q_method = &RobotAPI::statusUpdated; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 3;
                return;
            }
        }
        {
            using _q_method_type = void (RobotAPI::*)();
            if (_q_method_type _q_method = &RobotAPI::lastErrorChanged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 4;
                return;
            }
        }
        {
            using _q_method_type = void (RobotAPI::*)();
            if (_q_method_type _q_method = &RobotAPI::pollIntervalMsChanged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 5;
                return;
            }
        }
        {
            using _q_method_type = void (RobotAPI::*)();
            if (_q_method_type _q_method = &RobotAPI::loginSuccess; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 6;
                return;
            }
        }
        {
            using _q_method_type = void (RobotAPI::*)(const QString & );
            if (_q_method_type _q_method = &RobotAPI::loginFailed; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 7;
                return;
            }
        }
        {
            using _q_method_type = void (RobotAPI::*)();
            if (_q_method_type _q_method = &RobotAPI::gpsUpdated; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 8;
                return;
            }
        }
        {
            using _q_method_type = void (RobotAPI::*)();
            if (_q_method_type _q_method = &RobotAPI::mappingChanged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 9;
                return;
            }
        }
        {
            using _q_method_type = void (RobotAPI::*)();
            if (_q_method_type _q_method = &RobotAPI::mapImageUrlChanged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 10;
                return;
            }
        }
        {
            using _q_method_type = void (RobotAPI::*)();
            if (_q_method_type _q_method = &RobotAPI::mapListUpdated; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 11;
                return;
            }
        }
        {
            using _q_method_type = void (RobotAPI::*)();
            if (_q_method_type _q_method = &RobotAPI::useMapChanged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 12;
                return;
            }
        }
        {
            using _q_method_type = void (RobotAPI::*)();
            if (_q_method_type _q_method = &RobotAPI::obstacleDataChanged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 13;
                return;
            }
        }
        {
            using _q_method_type = void (RobotAPI::*)();
            if (_q_method_type _q_method = &RobotAPI::mapEditorImageUrlChanged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 14;
                return;
            }
        }
        {
            using _q_method_type = void (RobotAPI::*)(const QString & );
            if (_q_method_type _q_method = &RobotAPI::mapImageReady; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 15;
                return;
            }
        }
        {
            using _q_method_type = void (RobotAPI::*)(const QString & , bool , const QString & );
            if (_q_method_type _q_method = &RobotAPI::commandResult; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 16;
                return;
            }
        }
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast< bool*>(_v) = _t->connected(); break;
        case 1: *reinterpret_cast< QString*>(_v) = _t->token(); break;
        case 2: *reinterpret_cast< QString*>(_v) = _t->baseUrl(); break;
        case 3: *reinterpret_cast< double*>(_v) = _t->batteryPercentage(); break;
        case 4: *reinterpret_cast< double*>(_v) = _t->worldX(); break;
        case 5: *reinterpret_cast< double*>(_v) = _t->worldY(); break;
        case 6: *reinterpret_cast< double*>(_v) = _t->theta(); break;
        case 7: *reinterpret_cast< bool*>(_v) = _t->emergencyStop(); break;
        case 8: *reinterpret_cast< bool*>(_v) = _t->lidar(); break;
        case 9: *reinterpret_cast< bool*>(_v) = _t->imu(); break;
        case 10: *reinterpret_cast< bool*>(_v) = _t->odom(); break;
        case 11: *reinterpret_cast< bool*>(_v) = _t->gps(); break;
        case 12: *reinterpret_cast< int*>(_v) = _t->anticollision(); break;
        case 13: *reinterpret_cast< int*>(_v) = _t->currentWorking(); break;
        case 14: *reinterpret_cast< int*>(_v) = _t->ultrasonic(); break;
        case 15: *reinterpret_cast< int*>(_v) = _t->ultrasonicNum(); break;
        case 16: *reinterpret_cast< int*>(_v) = _t->ultrasonicGetObs(); break;
        case 17: *reinterpret_cast< int*>(_v) = _t->cameraNum(); break;
        case 18: *reinterpret_cast< int*>(_v) = _t->charge(); break;
        case 19: *reinterpret_cast< int*>(_v) = _t->error(); break;
        case 20: *reinterpret_cast< int*>(_v) = _t->io(); break;
        case 21: *reinterpret_cast< int*>(_v) = _t->rechargeRes(); break;
        case 22: *reinterpret_cast< int*>(_v) = _t->type(); break;
        case 23: *reinterpret_cast< int*>(_v) = _t->lidarNum(); break;
        case 24: *reinterpret_cast< int*>(_v) = _t->gpsNum(); break;
        case 25: *reinterpret_cast< QString*>(_v) = _t->mapName(); break;
        case 26: *reinterpret_cast< QString*>(_v) = _t->currentMapName(); break;
        case 27: *reinterpret_cast< bool*>(_v) = _t->mapScanEx(); break;
        case 28: *reinterpret_cast< QString*>(_v) = _t->lastError(); break;
        case 29: *reinterpret_cast< int*>(_v) = _t->pollIntervalMs(); break;
        case 30: *reinterpret_cast< double*>(_v) = _t->gpsLatitude(); break;
        case 31: *reinterpret_cast< double*>(_v) = _t->gpsLongitude(); break;
        case 32: *reinterpret_cast< double*>(_v) = _t->gpsAltitude(); break;
        case 33: *reinterpret_cast< double*>(_v) = _t->gpsYaw(); break;
        case 34: *reinterpret_cast< int*>(_v) = _t->gpsStatus(); break;
        case 35: *reinterpret_cast< int*>(_v) = _t->gpsService(); break;
        case 36: *reinterpret_cast< bool*>(_v) = _t->mapping(); break;
        case 37: *reinterpret_cast< QString*>(_v) = _t->mappingMapName(); break;
        case 38: *reinterpret_cast< QString*>(_v) = _t->mapImageUrl(); break;
        case 39: *reinterpret_cast< QVariantList*>(_v) = _t->mapList(); break;
        case 40: *reinterpret_cast< QString*>(_v) = _t->useMap(); break;
        case 41: *reinterpret_cast< QString*>(_v) = _t->mapEditorImageUrl(); break;
        case 42: *reinterpret_cast< QString*>(_v) = _t->obstacleData(); break;
        default: break;
        }
    }
    if (_c == QMetaObject::WriteProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 2: _t->setBaseUrl(*reinterpret_cast< QString*>(_v)); break;
        case 29: _t->setPollIntervalMs(*reinterpret_cast< int*>(_v)); break;
        default: break;
        }
    }
}

const QMetaObject *RobotAPI::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *RobotAPI::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_ZN8RobotAPIE.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int RobotAPI::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 37)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 37;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 37)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 37;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 43;
    }
    return _id;
}

// SIGNAL 0
void RobotAPI::connectedChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void RobotAPI::tokenChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void RobotAPI::baseUrlChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void RobotAPI::statusUpdated()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void RobotAPI::lastErrorChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void RobotAPI::pollIntervalMsChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}

// SIGNAL 6
void RobotAPI::loginSuccess()
{
    QMetaObject::activate(this, &staticMetaObject, 6, nullptr);
}

// SIGNAL 7
void RobotAPI::loginFailed(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 7, _a);
}

// SIGNAL 8
void RobotAPI::gpsUpdated()
{
    QMetaObject::activate(this, &staticMetaObject, 8, nullptr);
}

// SIGNAL 9
void RobotAPI::mappingChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 9, nullptr);
}

// SIGNAL 10
void RobotAPI::mapImageUrlChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 10, nullptr);
}

// SIGNAL 11
void RobotAPI::mapListUpdated()
{
    QMetaObject::activate(this, &staticMetaObject, 11, nullptr);
}

// SIGNAL 12
void RobotAPI::useMapChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 12, nullptr);
}

// SIGNAL 13
void RobotAPI::obstacleDataChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 13, nullptr);
}

// SIGNAL 14
void RobotAPI::mapEditorImageUrlChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 14, nullptr);
}

// SIGNAL 15
void RobotAPI::mapImageReady(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 15, _a);
}

// SIGNAL 16
void RobotAPI::commandResult(const QString & _t1, bool _t2, const QString & _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 16, _a);
}
QT_WARNING_POP
