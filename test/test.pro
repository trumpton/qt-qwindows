# test.pro - a QPlainTextEdit with blank lines, to test the patched qwindows plugin (QTBUG-148651).
# Build it with build_test.bat, which builds the plugin too.  Not used by the plugin build itself.

TEMPLATE = app
CONFIG += console
QT += core gui widgets
TARGET = test

SOURCES += main.cpp uiaprobe.cpp
HEADERS += uiaprobe.h

LIBS += ole32.lib oleaut32.lib uiautomationcore.lib user32.lib
