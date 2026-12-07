QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
CONFIG   += c++17
TEMPLATE = app
TARGET    = ChatClient

SOURCES += main.cpp \
           loginwidget.cpp \
           chatwindow.cpp
HEADERS += loginwidget.h \
           chatwindow.h
FORMS   += loginwidget.ui \
           chatwindow.ui
