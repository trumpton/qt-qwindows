#define NOMINMAX
#include "uiaprobe.h"

#include <QFileInfo>
#include <QWidget>

#include <windows.h>
#include <objbase.h>
#include <oleauto.h>
#include <UIAutomation.h>

namespace {

// Holds a COM interface pointer, and releases it when it goes out of scope
template <class T>
struct ComPtr
{
    T *p = nullptr;
    ComPtr() = default;
    ComPtr(const ComPtr &) = delete;
    ComPtr &operator=(const ComPtr &) = delete;
    ~ComPtr() { if (p) p->Release(); }
};

QString hresultError(const char *call, HRESULT hr)
{
    return QStringLiteral("%1 failed: 0x%2").arg(QLatin1String(call)).arg(quint32(hr), 8, 16, QLatin1Char('0'));
}

} // namespace

bool uiaCaretLine(QWidget *textBox, QString *line, QString *error)
{
    ComPtr<IUIAutomation> uia;
    HRESULT hr = CoCreateInstance(CLSID_CUIAutomation, nullptr, CLSCTX_INPROC_SERVER, IID_IUIAutomation,
                                  reinterpret_cast<void **>(&uia.p));
    if (FAILED(hr)) { *error = hresultError("CoCreateInstance", hr); return false; }

    // the top-level window, then the edit control inside it, which is the text box
    ComPtr<IUIAutomationElement> window;
    hr = uia.p->ElementFromHandle(reinterpret_cast<HWND>(textBox->window()->winId()), &window.p);
    if (FAILED(hr) || !window.p) { *error = hresultError("ElementFromHandle", hr); return false; }

    // the text box is the first element in the window that has a text pattern.  (Qt does not always give a text box
    // the Edit control type, so the control type is not used to find it.)
    ComPtr<IUIAutomationCondition> anything;
    hr = uia.p->CreateTrueCondition(&anything.p);
    if (FAILED(hr) || !anything.p) { *error = hresultError("CreateTrueCondition", hr); return false; }

    ComPtr<IUIAutomationElementArray> elements;
    hr = window.p->FindAll(TreeScope_Descendants, anything.p, &elements.p);
    if (FAILED(hr) || !elements.p) { *error = hresultError("FindAll", hr); return false; }
    int count = 0;
    elements.p->get_Length(&count);

    ComPtr<IUIAutomationElement> edit;
    ComPtr<IUIAutomationTextPattern> pattern;
    for (int i = 0; i < count && !pattern.p; ++i) {
        ComPtr<IUIAutomationElement> element;
        if (FAILED(elements.p->GetElement(i, &element.p)) || !element.p)
            continue;
        ComPtr<IUIAutomationTextPattern> candidate;
        const HRESULT found = element.p->GetCurrentPatternAs(UIA_TextPatternId, IID_IUIAutomationTextPattern,
                                                             reinterpret_cast<void **>(&candidate.p));
        if (SUCCEEDED(found) && candidate.p) {
            edit.p = element.p;          // keep the element and its pattern alive
            element.p = nullptr;
            pattern.p = candidate.p;
            candidate.p = nullptr;
        }
    }
    if (!pattern.p) {
        *error = QStringLiteral("no element with a text pattern among the %1 elements of the window").arg(count);
        return false;
    }

    // the caret is the selection, a range with no text
    ComPtr<IUIAutomationTextRangeArray> selection;
    hr = pattern.p->GetSelection(&selection.p);
    if (FAILED(hr) || !selection.p) { *error = hresultError("GetSelection", hr); return false; }
    int selectionCount = 0;
    selection.p->get_Length(&selectionCount);
    if (selectionCount < 1) { *error = QStringLiteral("the selection is empty, so there is no caret"); return false; }

    ComPtr<IUIAutomationTextRange> caret;
    hr = selection.p->GetElement(0, &caret.p);
    if (FAILED(hr) || !caret.p) { *error = hresultError("GetElement", hr); return false; }

    // the caret, expanded to the line as a screen reader expands it
    ComPtr<IUIAutomationTextRange> lineRange;
    hr = caret.p->Clone(&lineRange.p);
    if (FAILED(hr) || !lineRange.p) { *error = hresultError("Clone", hr); return false; }
    hr = lineRange.p->ExpandToEnclosingUnit(TextUnit_Line);
    if (FAILED(hr)) { *error = hresultError("ExpandToEnclosingUnit(TextUnit_Line)", hr); return false; }

    BSTR text = nullptr;
    hr = lineRange.p->GetText(-1, &text);
    if (FAILED(hr)) { *error = hresultError("GetText", hr); return false; }
    *line = QString::fromWCharArray(text ? text : L"", text ? int(SysStringLen(text)) : 0);
    if (text) SysFreeString(text);
    return true;
}

QString platformPluginInfo()
{
    HMODULE module = GetModuleHandleW(L"qwindowsd.dll");
    if (!module) module = GetModuleHandleW(L"qwindows.dll");
    if (!module) return QStringLiteral("plugin: no qwindows module is loaded in this process");

    wchar_t path[1024];
    const DWORD length = GetModuleFileNameW(module, path, DWORD(sizeof(path) / sizeof(path[0])));
    const QString file = QString::fromWCharArray(path, int(length));
    const QFileInfo info(file);
    return QStringLiteral("plugin: %1 (%2 bytes, dated %3)")
        .arg(file).arg(info.size()).arg(info.lastModified().toString(Qt::ISODate));
}
