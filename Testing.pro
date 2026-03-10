QT       += core gui
QT       += core
QT       += widgets
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17
LIBS += -lws2_32
QT += network

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

INCLUDEPATH += \
    D:/curl-8.11.0_4-win64-mingw/include
LIBS += \
    D:/curl-8.11.0_4-win64-mingw/bin/libcurl-x64.dll


SOURCES += \
    email.cpp \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    email.h \
    information.h \
    mainwindow.h \
    json.hpp \
    picture.cpp \
    txt.h \
    smtp_client.cpp \
    imap_client.cpp \
    parse_eml.cpp \
    bb_spider.cpp \
    nocpr.cpp \
    httplib.h \
    convert.cpp \
    processsed_announcement.cpp \
    first.cpp \
    mtest.cpp
    # more_con_datadeal.cpp

FORMS += \
    email.ui \
    mainwindow.ui

TRANSLATIONS += \
    Testing_zh_CN.ts
CONFIG += lrelease
CONFIG += embed_translations

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
