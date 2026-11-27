QT += core gui network quick quickcontrols2 testlib dbus

CONFIG += c++17 testcase
TARGET = megasena_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += \
    ../src/backend.h \
    ../src/theme.h \
    ../src/translator.h

SOURCES += \
    megasena_tests.cpp \
    ../src/backend.cpp \
    ../src/theme.cpp \
    ../src/translator.cpp
