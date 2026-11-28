# The privileged helper that pkexec runs. It links only QtCore and QtNetwork,
# and keeps its objects apart from the app's so both build in one directory.
QT = core network

CONFIG += c++17 release console
CONFIG -= app_bundle
TARGET = sentry-helper
TEMPLATE = app

OBJECTS_DIR = .obj-helper
MOC_DIR = .moc-helper

INCLUDEPATH += src

HEADERS += src/scope.h
SOURCES += src/helper.cpp src/scope.cpp
