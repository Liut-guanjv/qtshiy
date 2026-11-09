QT += core gui widgets

TARGET = shiy2
TEMPLATE = app

SOURCES += main.cpp\
        mainwindow.cpp \
    aboutdialog.cpp \
    codeditor.cpp \
    editorsubwin.cpp \
    finddialog.cpp \
    replacedialog.cpp

HEADERS  += mainwindow.h \
    aboutdialog.h \
    codeditor.h \
    editorsubwin.h \
    finddialog.h \
    replacedialog.h

FORMS    += mainwindow.ui \
    aboutdialog.ui \
    finddialog.ui \
    replacedialog.ui

RESOURCES += \
    tu.qrc
