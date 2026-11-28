QT += core gui qml quick network testlib
CONFIG += c++17 testcase
TARGET = sentry_tests
TEMPLATE = app

INCLUDEPATH += ../src
DEFINES += FIXTURES=\\\"$$PWD/fixtures\\\"

HEADERS += ../src/explain.h ../src/filtermodel.h ../src/history.h ../src/keyedlistmodel.h ../src/oui.h \
           ../src/parsers.h ../src/scope.h ../src/theme.h ../src/translator.h ../src/trafficmonitor.h \
           ../src/wifimonitor.h
SOURCES += sentry_tests.cpp ../src/explain.cpp ../src/filtermodel.cpp ../src/history.cpp \
           ../src/keyedlistmodel.cpp ../src/oui.cpp ../src/parsers.cpp ../src/scope.cpp ../src/theme.cpp \
           ../src/translator.cpp ../src/trafficmonitor.cpp ../src/wifimonitor.cpp
RESOURCES += ../src/resources.qrc
