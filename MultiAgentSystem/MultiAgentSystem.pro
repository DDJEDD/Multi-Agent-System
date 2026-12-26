QT += core gui network multimedia multimediawidgets
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
CONFIG += c++17
DEFINES += APP_SRC_DIR=\\\"$$PWD\\\"
INCLUDEPATH += $$PWD/src

SOURCES += $$files($$PWD/src/*.cpp, true) \
    $$files($$PWD/ui/*.cpp, true) \

HEADERS += $$files($$PWD/src/*.h, true) \
    $$files($$PWD/ui/*.h, true) \

FORMS   += $$files($$PWD/src/*.ui, true) \
    $$files($$PWD/ui/*.ui, true)

INCLUDEPATH += $$PWD/src $$PWD/ui