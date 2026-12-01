// test - a QPlainTextEdit with blank lines, for testing the patched qwindows plugin (QTBUG-148651).
//
//   test                      shows the window, for testing by hand (NVDA, Accessibility Insights)
//   test --probe [logfile]    checks the caret line at every line of the text, through UI Automation (the route NVDA uses
//                             for braille) and through IAccessible2 (Qt's own text interface), writes what it finds to
//                             logfile (default probe.txt) and to the console, and exits.  The exit code is 0 when every
//                             UI Automation line is right.
//
// The text is in testLines().  An empty line is a blank line.

#include <QAccessible>
#include <QAccessibleInterface>
#include <QAccessibleTextInterface>
#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QGuiApplication>
#include <QPlainTextEdit>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextStream>
#include <QThread>
#include <QVBoxLayout>
#include <QWidget>

#include <cstdio>

#include "uiaprobe.h"

static QFile logFile;

// Writes a line to the console and to the log file
static void logLine(const QString &text)
{
    std::fprintf(stdout, "%s\n", qUtf8Printable(text));
    std::fflush(stdout);
    if (logFile.isOpen()) {
        QTextStream out(&logFile);
        out << text << "\n";
    }
}

// The test text.  Blank lines: first in the text, one, two, four and eighty in a row, and a blank last line in the document.
static QStringList testLines()
{
    QStringList lines;
    lines << QString();                                                   // 1: blank first line
    lines << QStringLiteral("Line 2: after a blank first line");
    lines << QStringLiteral("Line 3: no blank line before this one");
    lines << QString();                                                   // 4
    lines << QStringLiteral("Line 5: after one blank line");
    lines << QString() << QString();                                      // 6, 7
    lines << QStringLiteral("Line 8: after two blank lines");
    lines << QString() << QString() << QString() << QString();            // 9 to 12
    lines << QStringLiteral("Line 13: after four blank lines");
    for (int i = 0; i < 80; ++i)                                          // 14 to 93
        lines << QString();
    lines << QStringLiteral("Line 94: after eighty blank lines");
    lines << QStringLiteral("Line 95: the last text line");
    return lines;
}

// An empty line is shown as <empty>, and a line break as \n
static QString visible(const QString &s)
{
    if (s.isEmpty())
        return QStringLiteral("<empty>");
    QString r = s;
    r.replace(QLatin1Char('\n'), QStringLiteral("\\n"));
    r.replace(QLatin1Char('\r'), QStringLiteral("\\r"));
    return r;
}

// A line without its line break
static QString lineOf(const QString &s)
{
    QString r = s;
    if (r.endsWith(QLatin1Char('\n')))
        r.chop(1);
    return r;
}

// Checks the caret line at every line of the text.  Returns the number of UI Automation lines that were wrong or not found.
static int runProbe(QPlainTextEdit *editor)
{
    QAccessibleInterface *accessible = QAccessible::queryAccessibleInterface(editor);
    QAccessibleTextInterface *text = accessible ? accessible->textInterface() : nullptr;
    logLine(QStringLiteral("IAccessible2 text interface: %1")
            .arg(text ? QStringLiteral("available") : QStringLiteral("NOT available")));

    int uiaPass = 0, uiaFail = 0, uiaError = 0, ia2Pass = 0, ia2Fail = 0;
    int number = 0;
    bool diagnosticsShown = false;
    for (QTextBlock block = editor->document()->begin(); block.isValid(); block = block.next()) {
        ++number;
        QTextCursor cursor(block);                       // the caret at the start of this line
        editor->setTextCursor(cursor);
        for (int i = 0; i < 2; ++i) {
            QCoreApplication::processEvents();
            QThread::msleep(10);
        }

        const QString expected = block.text();

        QString uia, uiaReason;
        const bool uiaOk = uiaCaretLine(editor, &uia, &uiaReason);
        const bool uiaGood = uiaOk && lineOf(uia) == expected;
        if (!uiaOk) {
            ++uiaError;
            if (!diagnosticsShown) {                 // explain the first failure, once
                diagnosticsShown = true;
                logLine(QStringLiteral("UIA diagnostics, from the first failure:"));
                for (const QString &d : uiaDiagnostics())
                    logLine(QStringLiteral("  ") + d);
            }
        } else if (uiaGood) ++uiaPass; else ++uiaFail;

        QString ia2 = QStringLiteral("-");
        bool ia2Good = false;
        if (text) {
            int start = 0, end = 0;
            ia2 = text->textAtOffset(block.position(), QAccessible::LineBoundary, &start, &end);
            ia2Good = lineOf(ia2) == expected;
            if (ia2Good) ++ia2Pass; else ++ia2Fail;
        }

        const QString uiaStatus = !uiaOk ? QStringLiteral("ERROR") : (uiaGood ? QStringLiteral("PASS") : QStringLiteral("FAIL"));
        const QString ia2Status = !text ? QStringLiteral("-") : (ia2Good ? QStringLiteral("PASS") : QStringLiteral("FAIL"));

        logLine(QStringLiteral("line %1  pos %2  expected [%3]  UIA %4 [%5]  IA2 %6 [%7]")
                .arg(number, 3).arg(block.position(), 4)
                .arg(visible(expected))
                .arg(uiaStatus).arg(uiaOk ? visible(uia) : uiaReason)
                .arg(ia2Status).arg(visible(ia2)));
    }

    logLine(QStringLiteral("RESULT UIA (the route NVDA uses for braille): %1 PASS, %2 FAIL, %3 ERROR")
            .arg(uiaPass).arg(uiaFail).arg(uiaError));
    logLine(QStringLiteral("RESULT IA2 (Qt's text interface): %1 PASS, %2 FAIL")
            .arg(ia2Pass).arg(ia2Fail));
    return uiaFail + uiaError;
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    const bool probe = argc > 1 && QString::fromLocal8Bit(argv[1]) == QLatin1String("--probe");
    const QString logName = (probe && argc > 2) ? QString::fromLocal8Bit(argv[2]) : QStringLiteral("probe.txt");

    if (probe) {
        logFile.setFileName(logName);
        if (!logFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
            std::fprintf(stderr, "cannot write the log file %s\n", qUtf8Printable(logName));
    }

    QAccessible::setActive(true);

    // The text box is inside a window, as it is in the applications.  On its own it would be a top-level window, and
    // Qt gives a top-level widget the Window role, not the text role, so UI Automation would not see a text box.
    QWidget host;
    host.setWindowTitle(QStringLiteral("QT-QWINDOWS test - QTBUG-148651"));
    QPlainTextEdit *editor = new QPlainTextEdit(&host);
    editor->setPlainText(testLines().join(QLatin1Char('\n')) + QLatin1Char('\n'));
    QVBoxLayout *layout = new QVBoxLayout(&host);
    layout->addWidget(editor);
    host.resize(720, 520);
    host.show();
    editor->setFocus();

    if (!probe)
        return app.exec();

    for (int i = 0; i < 10; ++i) {                       // let the window and the accessibility bridge settle
        QCoreApplication::processEvents();
        QThread::msleep(50);
    }

    logLine(QStringLiteral("QT-QWINDOWS QTBUG-148651 probe"));
    logLine(QStringLiteral("Qt version: %1").arg(QString::fromLatin1(qVersion())));
    logLine(QStringLiteral("platform: %1").arg(QGuiApplication::platformName()));
    logLine(platformPluginInfo());
    logLine(QStringLiteral("text: %1 lines, and the document has one more, empty, line at the end")
            .arg(testLines().size()));
    const int failures = runProbe(editor);
    logLine(QStringLiteral("exit code %1").arg(failures ? 1 : 0));
    logFile.close();
    return failures ? 1 : 0;
}
