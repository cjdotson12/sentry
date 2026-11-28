QT += core gui qml quick quickcontrols2 network

CONFIG += c++17 release
TARGET = sentry
TEMPLATE = app

INCLUDEPATH += src

HEADERS += \
    src/cli.h \
    src/explain.h \
    src/filtermodel.h \
    src/history.h \
    src/keyedlistmodel.h \
    src/oui.h \
    src/parsers.h \
    src/scanner.h \
    src/scope.h \
    src/theme.h \
    src/toolcheck.h \
    src/trafficmonitor.h \
    src/translator.h \
    src/wifimonitor.h

SOURCES += \
    src/main.cpp \
    src/cli.cpp \
    src/explain.cpp \
    src/filtermodel.cpp \
    src/history.cpp \
    src/keyedlistmodel.cpp \
    src/oui.cpp \
    src/parsers.cpp \
    src/scanner.cpp \
    src/scope.cpp \
    src/theme.cpp \
    src/toolcheck.cpp \
    src/trafficmonitor.cpp \
    src/translator.cpp \
    src/wifimonitor.cpp

RESOURCES += src/resources.qrc
