/****************************************************************************
** Meta object code from reading C++ file 'mapgridmodel.h'
**
** Created by: The Qt Meta Object Compiler version 68 (Qt 6.8.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "src/mapgridmodel.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'mapgridmodel.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN12MapGridModelE_t {};
} // unnamed namespace


#ifdef QT_MOC_HAS_STRINGDATA
static constexpr auto qt_meta_stringdata_ZN12MapGridModelE = QtMocHelpers::stringData(
    "MapGridModel",
    "rowsChanged",
    "",
    "colsChanged",
    "agvPositionChanged",
    "mappingActiveChanged",
    "mapUpdated",
    "updateAGVPosition",
    "row",
    "col",
    "setCell",
    "type",
    "getCell",
    "clearMap",
    "generateDemoMap",
    "startMapping",
    "stopMapping",
    "rows",
    "cols",
    "agvRow",
    "agvCol",
    "mappingActive"
);
#else  // !QT_MOC_HAS_STRINGDATA
#error "qtmochelpers.h not found or too old."
#endif // !QT_MOC_HAS_STRINGDATA

Q_CONSTINIT static const uint qt_meta_data_ZN12MapGridModelE[] = {

 // content:
      12,       // revision
       0,       // classname
       0,    0, // classinfo
      12,   14, // methods
       5,  112, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       5,       // signalCount

 // signals: name, argc, parameters, tag, flags, initial metatype offsets
       1,    0,   86,    2, 0x06,    6 /* Public */,
       3,    0,   87,    2, 0x06,    7 /* Public */,
       4,    0,   88,    2, 0x06,    8 /* Public */,
       5,    0,   89,    2, 0x06,    9 /* Public */,
       6,    0,   90,    2, 0x06,   10 /* Public */,

 // slots: name, argc, parameters, tag, flags, initial metatype offsets
       7,    2,   91,    2, 0x0a,   11 /* Public */,

 // methods: name, argc, parameters, tag, flags, initial metatype offsets
      10,    3,   96,    2, 0x02,   14 /* Public */,
      12,    2,  103,    2, 0x102,   18 /* Public | MethodIsConst  */,
      13,    0,  108,    2, 0x02,   21 /* Public */,
      14,    0,  109,    2, 0x02,   22 /* Public */,
      15,    0,  110,    2, 0x02,   23 /* Public */,
      16,    0,  111,    2, 0x02,   24 /* Public */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void, QMetaType::Int, QMetaType::Int,    8,    9,

 // methods: parameters
    QMetaType::Void, QMetaType::Int, QMetaType::Int, QMetaType::Int,    8,    9,   11,
    QMetaType::Int, QMetaType::Int, QMetaType::Int,    8,    9,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

 // properties: name, type, flags, notifyId, revision
      17, QMetaType::Int, 0x00015103, uint(0), 0,
      18, QMetaType::Int, 0x00015103, uint(1), 0,
      19, QMetaType::Int, 0x00015001, uint(2), 0,
      20, QMetaType::Int, 0x00015001, uint(2), 0,
      21, QMetaType::Bool, 0x00015001, uint(3), 0,

       0        // eod
};

Q_CONSTINIT const QMetaObject MapGridModel::staticMetaObject = { {
    QMetaObject::SuperData::link<QAbstractListModel::staticMetaObject>(),
    qt_meta_stringdata_ZN12MapGridModelE.offsetsAndSizes,
    qt_meta_data_ZN12MapGridModelE,
    qt_static_metacall,
    nullptr,
    qt_incomplete_metaTypeArray<qt_meta_tag_ZN12MapGridModelE_t,
        // property 'rows'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'cols'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'agvRow'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'agvCol'
        QtPrivate::TypeAndForceComplete<int, std::true_type>,
        // property 'mappingActive'
        QtPrivate::TypeAndForceComplete<bool, std::true_type>,
        // Q_OBJECT / Q_GADGET
        QtPrivate::TypeAndForceComplete<MapGridModel, std::true_type>,
        // method 'rowsChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'colsChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'agvPositionChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'mappingActiveChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'mapUpdated'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'updateAGVPosition'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'setCell'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'getCell'
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'clearMap'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'generateDemoMap'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'startMapping'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'stopMapping'
        QtPrivate::TypeAndForceComplete<void, std::false_type>
    >,
    nullptr
} };

void MapGridModel::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<MapGridModel *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->rowsChanged(); break;
        case 1: _t->colsChanged(); break;
        case 2: _t->agvPositionChanged(); break;
        case 3: _t->mappingActiveChanged(); break;
        case 4: _t->mapUpdated(); break;
        case 5: _t->updateAGVPosition((*reinterpret_cast< std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<int>>(_a[2]))); break;
        case 6: _t->setCell((*reinterpret_cast< std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<int>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<int>>(_a[3]))); break;
        case 7: { int _r = _t->getCell((*reinterpret_cast< std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<int>>(_a[2])));
            if (_a[0]) *reinterpret_cast< int*>(_a[0]) = std::move(_r); }  break;
        case 8: _t->clearMap(); break;
        case 9: _t->generateDemoMap(); break;
        case 10: _t->startMapping(); break;
        case 11: _t->stopMapping(); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _q_method_type = void (MapGridModel::*)();
            if (_q_method_type _q_method = &MapGridModel::rowsChanged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 0;
                return;
            }
        }
        {
            using _q_method_type = void (MapGridModel::*)();
            if (_q_method_type _q_method = &MapGridModel::colsChanged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 1;
                return;
            }
        }
        {
            using _q_method_type = void (MapGridModel::*)();
            if (_q_method_type _q_method = &MapGridModel::agvPositionChanged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 2;
                return;
            }
        }
        {
            using _q_method_type = void (MapGridModel::*)();
            if (_q_method_type _q_method = &MapGridModel::mappingActiveChanged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 3;
                return;
            }
        }
        {
            using _q_method_type = void (MapGridModel::*)();
            if (_q_method_type _q_method = &MapGridModel::mapUpdated; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 4;
                return;
            }
        }
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast< int*>(_v) = _t->rows(); break;
        case 1: *reinterpret_cast< int*>(_v) = _t->cols(); break;
        case 2: *reinterpret_cast< int*>(_v) = _t->agvRow(); break;
        case 3: *reinterpret_cast< int*>(_v) = _t->agvCol(); break;
        case 4: *reinterpret_cast< bool*>(_v) = _t->mappingActive(); break;
        default: break;
        }
    }
    if (_c == QMetaObject::WriteProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: _t->setRows(*reinterpret_cast< int*>(_v)); break;
        case 1: _t->setCols(*reinterpret_cast< int*>(_v)); break;
        default: break;
        }
    }
}

const QMetaObject *MapGridModel::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MapGridModel::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_ZN12MapGridModelE.stringdata0))
        return static_cast<void*>(this);
    return QAbstractListModel::qt_metacast(_clname);
}

int MapGridModel::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QAbstractListModel::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 12)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 12;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 12)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 12;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 5;
    }
    return _id;
}

// SIGNAL 0
void MapGridModel::rowsChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void MapGridModel::colsChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void MapGridModel::agvPositionChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void MapGridModel::mappingActiveChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void MapGridModel::mapUpdated()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}
QT_WARNING_POP
