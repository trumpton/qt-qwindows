# qwindows.pro - the Qt 6.12.0 Windows platform plugin (qwindows.dll), with the QTBUG-148651 fix.
#
# This builds the plugin on its own, against the installed Qt 6.12.0 SDK (MSVC 2022, 64-bit). It does not build Qt.
# The sources in src\ are Qt 6.12.0's qtbase/src/plugins/platforms/windows, with the QTBUG-148651 patch applied to
# src\uiautomation\qwindowsuiatextrangeprovider.cpp.
#
# Use build_qwindows.bat rather than running qmake by hand.

TEMPLATE = lib
CONFIG += plugin dll
QT += core-private gui-private opengl-private

# Debug builds are named qwindowsd.dll, as Qt's own debug plugin is
TARGET = qwindows
CONFIG(debug, debug|release): TARGET = qwindowsd

DEFINES += QT_NO_CAST_FROM_ASCII
INCLUDEPATH += src 3rdparty

SOURCES += $$files($$PWD/src/*.cpp, true)
HEADERS += $$files($$PWD/src/*.h, true)
RESOURCES += openglblacklists.qrc cursors.qrc

LIBS += advapi32.lib dwmapi.lib gdi32.lib uxtheme.lib imm32.lib ole32.lib oleaut32.lib setupapi.lib \
        shell32.lib shlwapi.lib user32.lib winmm.lib winspool.lib wtsapi32.lib shcore.lib comdlg32.lib \
        d3d9.lib runtimeobject.lib mscms.lib opengl32.lib uiautomationcore.lib
