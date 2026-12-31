#include "handwriting.h"

#include <QMetaObject>
#include <QPointer>
#include <QThread>

QRectF Handwriting::box(const Ink &ink)
{
    qreal left = 1e9, top = 1e9, right = -1e9, bottom = -1e9;
    for (const QList<QPointF> &stroke : ink) {
        for (const QPointF &p : stroke) {
            left = qMin(left, p.x());
            right = qMax(right, p.x());
            top = qMin(top, p.y());
            bottom = qMax(bottom, p.y());
        }
    }
    return right < left ? QRectF() : QRectF(left, top, right - left, bottom - top);
}

QList<Handwriting::Ink> Handwriting::lines(const Ink &ink)
{
    QList<Ink> out;
    for (const QList<QPointF> &stroke : ink) {
        if (stroke.isEmpty())
            continue;
        if (!out.isEmpty()) {
            const QRectF line = box(out.last()), s = box({stroke});
            // Flat and wide is a line under the words, not the next line of them.
            const bool underline = s.height() < 0.25 * line.height() && s.width() > 0.3 * line.width();
            if (underline || s.center().y() < line.bottom() || s.left() > line.center().x()) {
                out.last().append(stroke);
                continue;
            }
        }
        out.append(Ink{stroke});
    }
    return out;
}

#ifdef Q_OS_WIN
#include <QVarLengthArray>
#include <windows.h>
#include <oleauto.h>
#include <msinkaut.h>

// MinGW's msinkaut.h has the ink itself but not the recognizer context or the class ids, so the context
// is used through IDispatch, by name, the way scripts use it.
static const CLSID InkDisp = {0x937c1a34, 0x151d, 0x4610, {0x9c, 0xa6, 0xa8, 0xcc, 0x9b, 0xdb, 0x5d, 0x83}};
static const CLSID InkRecognizerContext = {0xaac46a37, 0x9229, 0x4fc0, {0x8c, 0xce, 0x44, 0x97, 0x56, 0x9b, 0xf4, 0xd1}};
static const IID InkDispIid = {0x9d398fa0, 0xc4e2, 0x4fcd, {0x99, 0x73, 0x97, 0x5c, 0xaa, 0xf4, 0x7e, 0xa6}};

namespace {
template <typename T>
struct Com { // releases what it holds
    T *p = nullptr;
    ~Com()
    {
        if (p)
            p->Release();
    }
    T *operator->() const { return p; }
};

DISPID name(IDispatch *object, const wchar_t *member)
{
    DISPID id = DISPID_UNKNOWN;
    LPOLESTR n = const_cast<LPOLESTR>(member);
    object->GetIDsOfNames(IID_NULL, &n, 1, LOCALE_USER_DEFAULT, &id);
    return id;
}

// Arguments go in reverse order, as IDispatch wants them.
HRESULT call(IDispatch *object, const wchar_t *member, WORD how, QVarLengthArray<VARIANT, 2> args, VARIANT *result)
{
    const DISPID id = name(object, member);
    if (id == DISPID_UNKNOWN)
        return DISP_E_UNKNOWNNAME;
    DISPID put = DISPID_PROPERTYPUT;
    DISPPARAMS params{args.data(), nullptr, UINT(args.size()), 0};
    if (how & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) {
        params.rgdispidNamedArgs = &put;
        params.cNamedArgs = 1;
    }
    return object->Invoke(id, IID_NULL, LOCALE_USER_DEFAULT, how, &params, result, nullptr, nullptr);
}

QString read(const Handwriting::Ink &ink)
{
    Com<IInkDisp> disp;
    if (FAILED(CoCreateInstance(InkDisp, nullptr, CLSCTX_INPROC_SERVER, InkDispIid, reinterpret_cast<void **>(&disp.p))))
        return {};
    for (const QList<QPointF> &stroke : ink) {
        if (stroke.isEmpty())
            continue;
        // X, Y pairs in HIMETRIC: hundredths of a millimetre, 2540 to the inch.
        SAFEARRAY *packets = SafeArrayCreateVector(VT_I4, 0, ULONG(stroke.size() * 2));
        if (!packets)
            return {};
        LONG *values = nullptr;
        SafeArrayAccessData(packets, reinterpret_cast<void **>(&values));
        for (qsizetype i = 0; i < stroke.size(); ++i) {
            values[2 * i] = LONG(stroke[i].x() * 2540 / 96);
            values[2 * i + 1] = LONG(stroke[i].y() * 2540 / 96);
        }
        SafeArrayUnaccessData(packets);
        VARIANT data, description;
        VariantInit(&data);
        VariantInit(&description);
        data.vt = VT_ARRAY | VT_I4;
        data.parray = packets;
        Com<IInkStrokeDisp> made;
        const HRESULT hr = disp->CreateStroke(data, description, &made.p);
        SafeArrayDestroy(packets);
        if (FAILED(hr))
            return {};
    }
    Com<IInkStrokes> strokes;
    if (FAILED(disp->get_Strokes(&strokes.p)) || !strokes.p)
        return {};

    Com<IDispatch> context;
    if (FAILED(CoCreateInstance(InkRecognizerContext, nullptr, CLSCTX_INPROC_SERVER, IID_IDispatch, reinterpret_cast<void **>(&context.p))))
        return {};
    VARIANT arg;
    VariantInit(&arg);
    arg.vt = VT_DISPATCH;
    arg.pdispVal = strokes.p; // borrowed: not released by the context call
    if (FAILED(call(context.p, L"Strokes", DISPATCH_PROPERTYPUTREF, {arg}, nullptr)))
        return {};
    call(context.p, L"EndInkInput", DISPATCH_METHOD, {}, nullptr);

    LONG status = 0;
    VARIANT out, result;
    VariantInit(&out);
    VariantInit(&result);
    out.vt = VT_I4 | VT_BYREF;
    out.plVal = &status;
    if (FAILED(call(context.p, L"Recognize", DISPATCH_METHOD, {out}, &result)) || result.vt != VT_DISPATCH || !result.pdispVal) {
        VariantClear(&result);
        return {};
    }
    VARIANT top;
    VariantInit(&top);
    QString text;
    if (SUCCEEDED(call(result.pdispVal, L"TopString", DISPATCH_PROPERTYGET, {}, &top)) && top.vt == VT_BSTR && top.bstrVal)
        text = QString::fromWCharArray(top.bstrVal, int(SysStringLen(top.bstrVal)));
    VariantClear(&top);
    VariantClear(&result);
    return text.trimmed();
}
} // namespace

bool Handwriting::available()
{
    static const bool has = [] {
        HKEY key = nullptr;
        // Present where Windows has a handwriting recognizer installed.
        const bool found = RegOpenKeyExW(HKEY_CLASSES_ROOT, L"CLSID\\{AAC46A37-9229-4FC0-8CCE-4497569BF4D1}", 0, KEY_READ, &key) == ERROR_SUCCESS;
        if (key)
            RegCloseKey(key);
        return found;
    }();
    return has;
}

void Handwriting::recognize(const QList<Ink> &lines, QObject *context, std::function<void(const QStringList &)> done)
{
    QPointer<QObject> back(context);
    QThread *worker = QThread::create([lines, back, done = std::move(done)] {
        const bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED));
        QStringList text;
        for (const Ink &line : lines)
            text << read(line);
        if (text.contains(QString()))
            text.clear();
        if (com)
            CoUninitialize();
        if (back)
            QMetaObject::invokeMethod(back, [done, text] { done(text); }, Qt::QueuedConnection);
    });
    QObject::connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    worker->start();
}

#else

bool Handwriting::available()
{
    return false;
}

void Handwriting::recognize(const QList<Ink> &, QObject *context, std::function<void(const QStringList &)> done)
{
    QMetaObject::invokeMethod(context, [done] { done({}); }, Qt::QueuedConnection);
}

#endif
