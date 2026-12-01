#define NOMINMAX
#include "uiaprobe.h"

#include <QFileInfo>
#include <QPoint>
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

QStringList diagnostics;

QString hresultError(const char *call, HRESULT hr)
{
    return QStringLiteral("%1 failed: 0x%2").arg(QLatin1String(call)).arg(quint32(hr), 8, 16, QLatin1Char('0'));
}

// The text of a BSTR, which is freed
QString bstrText(BSTR bstr)
{
    QString text = bstr ? QString::fromWCharArray(bstr, int(SysStringLen(bstr))) : QString();
    if (bstr)
        SysFreeString(bstr);
    return text;
}

// What UI Automation says about an element
QString describe(IUIAutomationElement *element)
{
    CONTROLTYPEID type = 0;
    BSTR name = nullptr;
    BSTR className = nullptr;
    element->get_CurrentControlType(&type);
    element->get_CurrentName(&name);
    element->get_CurrentClassName(&className);
    return QStringLiteral("control type %1, name [%2], class [%3]")
        .arg(type).arg(bstrText(name)).arg(bstrText(className));
}

// Gets the text pattern of an element, if it has one
bool textPatternOf(IUIAutomationElement *element, ComPtr<IUIAutomationTextPattern> *pattern)
{
    ComPtr<IUIAutomationTextPattern> candidate;
    const HRESULT hr = element->GetCurrentPatternAs(UIA_TextPatternId, IID_IUIAutomationTextPattern,
                                                    reinterpret_cast<void **>(&candidate.p));
    if (FAILED(hr) || !candidate.p)
        return false;
    pattern->p = candidate.p;
    candidate.p = nullptr;
    return true;
}

} // namespace

QStringList uiaDiagnostics()
{
    return diagnostics;
}

bool uiaCaretLine(QWidget *textBox, QString *line, QString *error)
{
    diagnostics.clear();

    ComPtr<IUIAutomation> uia;
    HRESULT hr = CoCreateInstance(CLSID_CUIAutomation, nullptr, CLSCTX_INPROC_SERVER, IID_IUIAutomation,
                                  reinterpret_cast<void **>(&uia.p));
    if (FAILED(hr)) { *error = hresultError("CoCreateInstance", hr); return false; }

    // the top-level window
    ComPtr<IUIAutomationElement> window;
    const HWND hwnd = reinterpret_cast<HWND>(textBox->window()->winId());
    hr = uia.p->ElementFromHandle(hwnd, &window.p);
    if (FAILED(hr) || !window.p) { *error = hresultError("ElementFromHandle", hr); return false; }
    diagnostics << QStringLiteral("window: %1").arg(describe(window.p));

    ComPtr<IUIAutomationElement> edit;
    ComPtr<IUIAutomationTextPattern> pattern;

    // every element in the window: the text box is the first with a text pattern
    ComPtr<IUIAutomationCondition> anything;
    hr = uia.p->CreateTrueCondition(&anything.p);
    if (FAILED(hr) || !anything.p) { *error = hresultError("CreateTrueCondition", hr); return false; }

    ComPtr<IUIAutomationElementArray> elements;
    hr = window.p->FindAll(TreeScope_Descendants, anything.p, &elements.p);
    if (FAILED(hr) || !elements.p) { *error = hresultError("FindAll", hr); return false; }
    int count = 0;
    elements.p->get_Length(&count);
    diagnostics << QStringLiteral("elements in the window: %1").arg(count);

    for (int i = 0; i < count; ++i) {
        ComPtr<IUIAutomationElement> element;
        if (FAILED(elements.p->GetElement(i, &element.p)) || !element.p)
            continue;
        ComPtr<IUIAutomationTextPattern> candidate;
        const bool hasPattern = textPatternOf(element.p, &candidate);
        if (i < 20)
            diagnostics << QStringLiteral("  %1: %2%3").arg(i + 1).arg(describe(element.p))
                               .arg(hasPattern ? QStringLiteral(", has a text pattern") : QString());
        if (hasPattern && !pattern.p) {
            edit.p = element.p;          // keep the element and its pattern alive
            element.p = nullptr;
            pattern.p = candidate.p;
            candidate.p = nullptr;
        }
    }

    // if the text box is not among them, the element at the centre of the text box
    if (!pattern.p) {
        const QPoint centre = textBox->mapToGlobal(textBox->rect().center());
        const qreal scale = textBox->devicePixelRatioF();
        POINT point;
        point.x = LONG(centre.x() * scale);
        point.y = LONG(centre.y() * scale);
        ComPtr<IUIAutomationElement> atPoint;
        hr = uia.p->ElementFromPoint(point, &atPoint.p);
        if (FAILED(hr) || !atPoint.p) {
            diagnostics << QStringLiteral("element at the centre of the text box (%1, %2): %3")
                               .arg(point.x).arg(point.y).arg(hresultError("ElementFromPoint", hr));
        } else {
            ComPtr<IUIAutomationTextPattern> candidate;
            const bool hasPattern = textPatternOf(atPoint.p, &candidate);
            diagnostics << QStringLiteral("element at the centre of the text box (%1, %2): %3%4")
                               .arg(point.x).arg(point.y).arg(describe(atPoint.p))
                               .arg(hasPattern ? QStringLiteral(", has a text pattern") : QString());
            if (hasPattern) {
                edit.p = atPoint.p;
                atPoint.p = nullptr;
                pattern.p = candidate.p;
                candidate.p = nullptr;
            }
        }
    }

    if (!pattern.p) {
        *error = QStringLiteral("no element with a text pattern was found (see the diagnostics)");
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
    *line = bstrText(text);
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
