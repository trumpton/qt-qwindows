#ifndef UIAPROBE_H
#define UIAPROBE_H

#include <QString>

class QWidget;

// The caret line of a text box, as UI Automation gives it to a screen reader: the caret (the selection) is expanded to
// TextUnit_Line, and the text of that range is returned, with its line break if it has one.  Returns false, with the
// reason in error, if it can not be found.  The text box must be in a visible window.
bool uiaCaretLine(QWidget *textBox, QString *line, QString *error);

// The qwindows plugin in use by this process: its path, size and date
QString platformPluginInfo();

#endif // UIAPROBE_H
