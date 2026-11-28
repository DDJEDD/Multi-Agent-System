/****************************************************************************
** Meta object code from reading C++ file 'telegramaccountclient.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.11.1)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../telegramaccountclient.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'telegramaccountclient.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.11.1. It"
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
struct qt_meta_tag_ZN21TelegramAccountClientE_t {};
} // unnamed namespace

template <> constexpr inline auto TelegramAccountClient::qt_create_metaobjectdata<qt_meta_tag_ZN21TelegramAccountClientE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "TelegramAccountClient",
        "statusChanged",
        "",
        "status",
        "authorizationError",
        "message",
        "authorizationReady",
        "loggedOut",
        "userMessageReceived",
        "chatId",
        "userId",
        "text",
        "QJsonObject",
        "operationFailed",
        "chatsLoaded",
        "QJsonArray",
        "chats",
        "messagesLoaded",
        "messages",
        "messageReceived",
        "messageSent",
        "profileLoaded",
        "profile"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'statusChanged'
        QtMocHelpers::SignalData<void(const QString &)>(1, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 3 },
        }}),
        // Signal 'authorizationError'
        QtMocHelpers::SignalData<void(const QString &)>(4, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 5 },
        }}),
        // Signal 'authorizationReady'
        QtMocHelpers::SignalData<void()>(6, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'loggedOut'
        QtMocHelpers::SignalData<void()>(7, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'userMessageReceived'
        QtMocHelpers::SignalData<void(qint64, qint64, const QString &, const QJsonObject &)>(8, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::LongLong, 9 }, { QMetaType::LongLong, 10 }, { QMetaType::QString, 11 }, { 0x80000000 | 12, 5 },
        }}),
        // Signal 'operationFailed'
        QtMocHelpers::SignalData<void(const QString &)>(13, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 5 },
        }}),
        // Signal 'chatsLoaded'
        QtMocHelpers::SignalData<void(const QJsonArray &)>(14, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 15, 16 },
        }}),
        // Signal 'messagesLoaded'
        QtMocHelpers::SignalData<void(qint64, const QJsonArray &)>(17, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::LongLong, 9 }, { 0x80000000 | 15, 18 },
        }}),
        // Signal 'messageReceived'
        QtMocHelpers::SignalData<void(const QJsonObject &)>(19, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 12, 5 },
        }}),
        // Signal 'messageSent'
        QtMocHelpers::SignalData<void(const QJsonObject &)>(20, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 12, 5 },
        }}),
        // Signal 'profileLoaded'
        QtMocHelpers::SignalData<void(const QJsonObject &)>(21, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 12, 22 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
    };
    return QtMocHelpers::metaObjectData<TelegramAccountClient, qt_meta_tag_ZN21TelegramAccountClientE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject TelegramAccountClient::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN21TelegramAccountClientE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN21TelegramAccountClientE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN21TelegramAccountClientE_t>.metaTypes,
    nullptr
} };

void TelegramAccountClient::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<TelegramAccountClient *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->statusChanged((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 1: _t->authorizationError((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 2: _t->authorizationReady(); break;
        case 3: _t->loggedOut(); break;
        case 4: _t->userMessageReceived((*reinterpret_cast<std::add_pointer_t<qint64>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<qint64>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[3])),(*reinterpret_cast<std::add_pointer_t<QJsonObject>>(_a[4]))); break;
        case 5: _t->operationFailed((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 6: _t->chatsLoaded((*reinterpret_cast<std::add_pointer_t<QJsonArray>>(_a[1]))); break;
        case 7: _t->messagesLoaded((*reinterpret_cast<std::add_pointer_t<qint64>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QJsonArray>>(_a[2]))); break;
        case 8: _t->messageReceived((*reinterpret_cast<std::add_pointer_t<QJsonObject>>(_a[1]))); break;
        case 9: _t->messageSent((*reinterpret_cast<std::add_pointer_t<QJsonObject>>(_a[1]))); break;
        case 10: _t->profileLoaded((*reinterpret_cast<std::add_pointer_t<QJsonObject>>(_a[1]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (TelegramAccountClient::*)(const QString & )>(_a, &TelegramAccountClient::statusChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (TelegramAccountClient::*)(const QString & )>(_a, &TelegramAccountClient::authorizationError, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (TelegramAccountClient::*)()>(_a, &TelegramAccountClient::authorizationReady, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (TelegramAccountClient::*)()>(_a, &TelegramAccountClient::loggedOut, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (TelegramAccountClient::*)(qint64 , qint64 , const QString & , const QJsonObject & )>(_a, &TelegramAccountClient::userMessageReceived, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (TelegramAccountClient::*)(const QString & )>(_a, &TelegramAccountClient::operationFailed, 5))
            return;
        if (QtMocHelpers::indexOfMethod<void (TelegramAccountClient::*)(const QJsonArray & )>(_a, &TelegramAccountClient::chatsLoaded, 6))
            return;
        if (QtMocHelpers::indexOfMethod<void (TelegramAccountClient::*)(qint64 , const QJsonArray & )>(_a, &TelegramAccountClient::messagesLoaded, 7))
            return;
        if (QtMocHelpers::indexOfMethod<void (TelegramAccountClient::*)(const QJsonObject & )>(_a, &TelegramAccountClient::messageReceived, 8))
            return;
        if (QtMocHelpers::indexOfMethod<void (TelegramAccountClient::*)(const QJsonObject & )>(_a, &TelegramAccountClient::messageSent, 9))
            return;
        if (QtMocHelpers::indexOfMethod<void (TelegramAccountClient::*)(const QJsonObject & )>(_a, &TelegramAccountClient::profileLoaded, 10))
            return;
    }
}

const QMetaObject *TelegramAccountClient::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *TelegramAccountClient::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN21TelegramAccountClientE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int TelegramAccountClient::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 11)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 11;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 11)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 11;
    }
    return _id;
}

// SIGNAL 0
void TelegramAccountClient::statusChanged(const QString & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 0, nullptr, _t1);
}

// SIGNAL 1
void TelegramAccountClient::authorizationError(const QString & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 1, nullptr, _t1);
}

// SIGNAL 2
void TelegramAccountClient::authorizationReady()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void TelegramAccountClient::loggedOut()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void TelegramAccountClient::userMessageReceived(qint64 _t1, qint64 _t2, const QString & _t3, const QJsonObject & _t4)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 4, nullptr, _t1, _t2, _t3, _t4);
}

// SIGNAL 5
void TelegramAccountClient::operationFailed(const QString & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 5, nullptr, _t1);
}

// SIGNAL 6
void TelegramAccountClient::chatsLoaded(const QJsonArray & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 6, nullptr, _t1);
}

// SIGNAL 7
void TelegramAccountClient::messagesLoaded(qint64 _t1, const QJsonArray & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 7, nullptr, _t1, _t2);
}

// SIGNAL 8
void TelegramAccountClient::messageReceived(const QJsonObject & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 8, nullptr, _t1);
}

// SIGNAL 9
void TelegramAccountClient::messageSent(const QJsonObject & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 9, nullptr, _t1);
}

// SIGNAL 10
void TelegramAccountClient::profileLoaded(const QJsonObject & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 10, nullptr, _t1);
}
QT_WARNING_POP
