QT += core gui network sql dbus testlib

CONFIG += c++17 testcase link_pkgconfig
PKGCONFIG += poppler-qt6

TARGET = translate-rmg_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += \
    ../src/backend.h \
    ../src/database.h \
    ../src/filepicker.h \
    ../src/glossary.h \
    ../src/googletranslate.h \
    ../src/theme.h \
    ../src/translator.h

SOURCES += \
    translate-rmg_tests.cpp \
    ../src/backend.cpp \
    ../src/database.cpp \
    ../src/filepicker.cpp \
    ../src/glossary.cpp \
    ../src/googletranslate.cpp \
    ../src/theme.cpp \
    ../src/translator.cpp
