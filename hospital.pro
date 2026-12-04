QT += core gui widgets sql

CONFIG += c++17
TEMPLATE = app
TARGET = hospital

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    database.cpp \
    patientdialog.cpp \
    sexdelegate.cpp \
    crudpage.cpp \
    recorddialog.cpp

HEADERS += \
    mainwindow.h \
    database.h \
    patientdialog.h \
    sexdelegate.h \
    crudpage.h \
    recorddialog.h

FORMS += \
    mainwindow.ui \
    patientdialog.ui

# 构建产物不进入版本库
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
