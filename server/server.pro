QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
CONFIG   += c++17
TEMPLATE = app
TARGET    = ChatServer

SOURCES += main.cpp \
           server.cpp \
           clientworker.cpp
HEADERS += server.h \
           clientworker.h
FORMS   += server.ui
