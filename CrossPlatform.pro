QT += widgets

CONFIG += c++17 console
CONFIG -= app_bundle

TEMPLATE = app
TARGET = CrossPlatform

SOURCES += \
    main.cpp \
    platformsupport.cpp \
    pathsdialog.cpp \
    mainwindow.cpp

HEADERS += \
    platformsupport.h \
    pathsdialog.h \
    mainwindow.h

# Условная компиляция на уровне qmake: одна и та же .pro собирается на Windows
# и Linux. Метаданные и установка задаются платформенными областями win32/unix.
win32 {
    VERSION = 1.0.0.0
    QMAKE_TARGET_PRODUCT = "CrossPlatform Lab17"
    QMAKE_TARGET_DESCRIPTION = "ЛР17: условная компиляция, трей, QStandardPaths"
}

unix:!macx {
    target.path = /usr/local/bin
    INSTALLS += target
}
