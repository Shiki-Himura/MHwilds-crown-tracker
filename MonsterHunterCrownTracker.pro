include(tracker.pri)
SOURCES += main.cpp

# Preserve qmake install locations for supported non-Windows targets.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
