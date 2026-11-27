QT += core gui qml quick quickcontrols2 dbus network sql

CONFIG += c++17 release link_pkgconfig
PKGCONFIG += poppler-qt6

TARGET = translate-rmg
TEMPLATE = app

HEADERS += \
    src/backend.h \
    src/database.h \
    src/filepicker.h \
    src/glossary.h \
    src/googletranslate.h \
    src/theme.h \
    src/translator.h

SOURCES += \
    src/main.cpp \
    src/backend.cpp \
    src/database.cpp \
    src/filepicker.cpp \
    src/glossary.cpp \
    src/googletranslate.cpp \
    src/theme.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc
