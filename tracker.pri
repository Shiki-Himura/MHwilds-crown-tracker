# Build the same widgets and resources in the application and the offscreen test runner.
QT += widgets
CONFIG += c++17
INCLUDEPATH += $$PWD

SOURCES += \
    $$PWD/crownprogress.cpp \
    $$PWD/dashboardtheme.cpp \
    $$PWD/mainwindow.cpp \
    $$PWD/monstercard.cpp \
    $$PWD/monsterdetailssheet.cpp

HEADERS += \
    $$PWD/crownprogress.h \
    $$PWD/dashboardtheme.h \
    $$PWD/mainwindow.h \
    $$PWD/monstercard.h \
    $$PWD/monsterdetailssheet.h

FORMS += $$PWD/mainwindow.ui
RESOURCES += $$PWD/MHWildsIcons.qrc

win32 {
    QT += network
    SOURCES += $$PWD/weaknessinstaller.cpp
    HEADERS += $$PWD/weaknessinstaller.h
    RESOURCES += $$PWD/weaknessinstaller.qrc
}
