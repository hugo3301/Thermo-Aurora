TEMPLATE = app
TARGET = ru.tpu.Fakel
CONFIG += c++14
QT += quick network sql
SOURCES += main.cpp
HEADERS += monitor.h
RESOURCES += ui.qrc
unix {
    CONFIG += link_pkgconfig
    PKGCONFIG += auroraapp
    QT += dbus
    DEFINES += AURORA
    target.path = /usr/bin
    desktop.files = ru.tpu.Fakel.desktop
    desktop.path = /usr/share/applications
    INSTALLS += target desktop
}
unix {
    AURORA_ICON_SIZES = 86 108 128 172
    for(size, AURORA_ICON_SIZES) {
        iconName = icon$${size}
        $${iconName}.files = icons/$${size}x$${size}/$${TARGET}.png
        $${iconName}.path = /usr/share/icons/hicolor/$${size}x$${size}/apps
        INSTALLS += $$iconName
    }
}
