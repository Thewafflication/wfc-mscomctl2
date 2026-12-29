// The COM side of a WFC control library: DllGetClassObject and a class
// factory whose objects are late-bound (IDispatch) controls described by the
// member table of the library. This file is identical in every WFC control
// library (wfc-mscomctl, wfc-comdlg32, wfc-mswinsck, wfc-mscomctl2); a WFC
// test fails when the copies differ. Windows only; internal to the WFC
// libraries.
//
// An object made here needs no WFC evaluator. It knows its members from the
// table: GetIDsOfNames finds a member by name (any case), a property that has
// a setter stores the Variant it is given and the getter returns it, and a
// method is accepted and returns Empty. The behaviour of the control (events,
// drawing, the work of the methods) is still in the evaluator, and moves into
// the library later (see ROADMAP.md).
//
// A library moves the behaviour of a class by giving get_class_object a
// BehaviourFactory: the Behaviour it makes for the class sees every property
// access first and may keep the property itself (an UpDown keeps Min, Max and
// Value in its model and refuses a Value outside the range). What it does not
// handle is stored and accepted as above.
//
// A Behaviour that raises events outside a property access (a collection item
// that is selected by the program) is given the control's event raiser by
// attach(): the function raises the event called `name` on every sink with
// the arguments the Behaviour gives, in the order of the call (a By Ref
// argument, such as Cancel, is a VT_BYREF Variant the sink can change).
//
// The input of the user (a click, a key, the end of a label edit) reaches a
// Behaviour through the member WfcInput(Action, Argument), which every
// control that has a Behaviour answers: a window host forwards what the
// user did, in the words of the WFC input scripts (`click`, `select`, `key`,
// `edit`), and the Behaviour changes its state and raises the events.

// A control also offers one connection point for its events: a client that
// advises a sink gets the events a Behaviour names, by their dispatch ids
// from the event table of the class.

#ifndef WFC_CLASS_FACTORY_HPP
#define WFC_CLASS_FACTORY_HPP

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <objbase.h>
#include <ocidl.h>
#include <oleauto.h>

#include <wfc/ocx/control_class.hpp>
#include <wfc/ocx/registration.hpp>

#include <atomic>
#include <cstddef>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <new>
#include <string>
#include <utility>
#include <vector>

namespace wfc::com {

inline std::atomic<long> g_objects{0};
inline std::atomic<long> g_locks{0};

namespace detail {

inline std::string narrow(const wchar_t* text) {
    std::string result;
    for (; text != nullptr && *text != L'\0'; ++text) {
        result.push_back(*text < 128 ? static_cast<char>(*text) : '?');
    }
    return result;
}

inline bool same_name(const char* a, const std::string& b) {
    return _stricmp(a, b.c_str()) == 0;
}

inline std::string lower(const char* text) {
    std::string result(text);
    for (char& c : result) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return result;
}

// A refused access: the error a Visual Basic client sees is `error`.
inline HRESULT fail(EXCEPINFO* exception, const long error) {
    if (exception != nullptr) {
        *exception = EXCEPINFO{};
        exception->scode = static_cast<SCODE>(
            0x800A0000UL | static_cast<unsigned long>(error));
        exception->bstrSource = SysAllocString(L"WFC");
        exception->bstrDescription = SysAllocString(
            error == 380 ? L"Invalid property value" : L"Control error");
    }
    return DISP_E_EXCEPTION;
}

}  // namespace detail

// The behaviour of one control, made by the library (see the top of the file).
// `member` is the member's name in lower case; `index` holds the arguments of
// a parameterized property (DayBold(date)), the last one first as COM passes
// them. Each function returns S_OK when
// it handled the access, S_FALSE when the control should do what it does for
// any member, and E_FAIL with `*error` set to a Visual Basic error number
// (380 for an invalid property value) to refuse it.
class Behaviour {
public:
    struct Index {
        const VARIANT* arguments = nullptr;
        UINT count = 0;
    };

    virtual ~Behaviour() = default;

    // Called once, when the control is made, with the control's event raiser
    // (see the top of the file). The raiser lives as long as the behaviour.
    virtual void attach(std::function<void(const std::string& name,
                                           std::vector<VARIANT>& arguments)>
                            raiser) {
        static_cast<void>(raiser);
    }

    // The input of the user (see the top of the file); S_FALSE when the
    // action means nothing to this control.
    virtual HRESULT input(const std::string& action,
                          const std::string& argument) {
        static_cast<void>(action);
        static_cast<void>(argument);
        return S_FALSE;
    }

    // `events` takes the names of the events to raise once the access is done.
    virtual HRESULT put(const std::string& member, const Index& index,
                        const VARIANT& value, long* error,
                        std::vector<std::string>* events) {
        static_cast<void>(member);
        static_cast<void>(index);
        static_cast<void>(value);
        static_cast<void>(error);
        static_cast<void>(events);
        return S_FALSE;
    }

    virtual HRESULT get(const std::string& member, const Index& index,
                        VARIANT* result, long* error) {
        static_cast<void>(member);
        static_cast<void>(index);
        static_cast<void>(result);
        static_cast<void>(error);
        return S_FALSE;
    }

    virtual HRESULT call(const std::string&, const Index&, VARIANT*, long*) {
        return S_FALSE;
    }
    // After a refusal: may replace the general source and description in
    // `exception` (SysReAllocString) by what the original control says.
    virtual void describe(long, EXCEPINFO&) {}
};

// Makes the behaviour of the class called `class_name`; null when the class has
// none (its objects only store their properties).
using BehaviourFactory = std::unique_ptr<Behaviour> (*)(const char* class_name);

// A control of one class of the library.
class Control final : public IDispatch,
                      public IConnectionPointContainer,
                      public IConnectionPoint {
public:
    Control(const wfc::ui::ControlClass* control,
            std::unique_ptr<Behaviour> behaviour)
        : control_(control), behaviour_(std::move(behaviour)) {
        ++g_objects;
        if (behaviour_ != nullptr) {
            behaviour_->attach([this](const std::string& name,
                                      std::vector<VARIANT>& arguments) {
                raise_with(name, arguments);
            });
        }
    }

    Control(const Control&) = delete;
    Control& operator=(const Control&) = delete;

    ~Control() {
        for (auto& entry : values_) {
            VariantClear(&entry.second);
        }
        for (auto& sink : sinks_) {
            sink.second->Release();
        }
        --g_objects;
    }

    HRESULT __stdcall QueryInterface(REFIID iid, void** object) override {
        if (object == nullptr) {
            return E_POINTER;
        }
        if (IsEqualIID(iid, IID_IUnknown) || IsEqualIID(iid, IID_IDispatch)) {
            *object = static_cast<IDispatch*>(this);
            AddRef();
            return S_OK;
        }
        if (IsEqualIID(iid, IID_IConnectionPointContainer)) {
            *object = static_cast<IConnectionPointContainer*>(this);
            AddRef();
            return S_OK;
        }
        if (IsEqualIID(iid, IID_IConnectionPoint)) {
            *object = static_cast<IConnectionPoint*>(this);
            AddRef();
            return S_OK;
        }
        *object = nullptr;
        return E_NOINTERFACE;
    }

    ULONG __stdcall AddRef() override {
        return static_cast<ULONG>(++references_);
    }

    ULONG __stdcall Release() override {
        const long left = --references_;
        if (left == 0) {
            delete this;
        }
        return static_cast<ULONG>(left);
    }

    // IConnectionPointContainer: one connection point, for the events of the
    // class, whatever source interface the client asks for.
    HRESULT __stdcall EnumConnectionPoints(IEnumConnectionPoints**) override {
        return E_NOTIMPL;
    }

    HRESULT __stdcall FindConnectionPoint(REFIID,
                                          IConnectionPoint** point) override {
        if (point == nullptr) {
            return E_POINTER;
        }
        *point = static_cast<IConnectionPoint*>(this);
        AddRef();
        return S_OK;
    }

    // IConnectionPoint.
    HRESULT __stdcall GetConnectionInterface(IID* iid) override {
        if (iid == nullptr) {
            return E_POINTER;
        }
        *iid = IID_IDispatch;
        return S_OK;
    }

    HRESULT __stdcall GetConnectionPointContainer(
        IConnectionPointContainer** container) override {
        if (container == nullptr) {
            return E_POINTER;
        }
        *container = static_cast<IConnectionPointContainer*>(this);
        AddRef();
        return S_OK;
    }

    HRESULT __stdcall Advise(IUnknown* sink, DWORD* cookie) override {
        if (sink == nullptr || cookie == nullptr) {
            return E_POINTER;
        }
        IDispatch* dispatch = nullptr;
        if (sink->QueryInterface(IID_IDispatch,
                                 reinterpret_cast<void**>(&dispatch)) != S_OK) {
            return CONNECT_E_CANNOTCONNECT;
        }
        *cookie = ++last_cookie_;
        sinks_[*cookie] = dispatch;
        return S_OK;
    }

    HRESULT __stdcall Unadvise(DWORD cookie) override {
        const auto found = sinks_.find(cookie);
        if (found == sinks_.end()) {
            return CONNECT_E_NOCONNECTION;
        }
        found->second->Release();
        sinks_.erase(found);
        return S_OK;
    }

    HRESULT __stdcall EnumConnections(IEnumConnections**) override {
        return E_NOTIMPL;
    }

    HRESULT __stdcall GetTypeInfoCount(UINT* count) override {
        if (count == nullptr) {
            return E_POINTER;
        }
        *count = 0;
        return S_OK;
    }

    HRESULT __stdcall GetTypeInfo(UINT, LCID, ITypeInfo** info) override {
        if (info != nullptr) {
            *info = nullptr;
        }
        return E_NOTIMPL;
    }

    HRESULT __stdcall GetIDsOfNames(REFIID, LPOLESTR* names, UINT count, LCID,
                                    DISPID* ids) override {
        if (names == nullptr || ids == nullptr) {
            return E_POINTER;
        }
        HRESULT result = S_OK;
        for (UINT i = 0; i < count; ++i) {
            ids[i] = DISPID_UNKNOWN;
        }
        for (UINT i = 0; i < count; ++i) {
            // Only the first name is a member; the rest are parameters.
            const std::string wanted = detail::narrow(names[i]);
            const wfc::ui::MemberRow* found = nullptr;
            if (i == 0 && behaviour_ != nullptr &&
                detail::same_name("WfcInput", wanted)) {
                ids[i] = kInputId;
                continue;
            }
            if (i == 0) {
                for (std::size_t m = 0; m < control_->member_count; ++m) {
                    if (detail::same_name(control_->members[m].name, wanted)) {
                        found = &control_->members[m];
                        break;
                    }
                }
            }
            if (found != nullptr) {
                ids[i] = static_cast<DISPID>(found->id);
            } else {
                result = DISP_E_UNKNOWNNAME;
            }
        }
        return result;
    }

    // Raises the event called `name` with `arguments` (in the order of the
    // call; COM wants them last first).
    void raise_with(const std::string& name, std::vector<VARIANT>& arguments) {
        for (std::size_t e = 0; e < control_->event_count; ++e) {
            if (!detail::same_name(control_->events[e].name, name)) {
                continue;
            }
            const DISPID id = static_cast<DISPID>(control_->events[e].id);
            std::vector<VARIANT> reversed(arguments.rbegin(), arguments.rend());
            DISPPARAMS parameters = {
                reversed.empty() ? nullptr : reversed.data(), nullptr,
                static_cast<UINT>(reversed.size()), 0};
            const auto copy = sinks_;
            for (const auto& sink : copy) {
                sink.second->Invoke(id, IID_NULL, 0, DISPATCH_METHOD,
                                    &parameters, nullptr, nullptr, nullptr);
            }
            return;
        }
    }

    // Raises the event called `name` on every sink (any letter case). A
    // cancellable event has one By Ref Integer argument (Cancel); the result
    // says whether a sink set it.
    bool raise(const std::string& name, const bool cancellable = false) {
        for (std::size_t e = 0; e < control_->event_count; ++e) {
            if (!detail::same_name(control_->events[e].name, name)) {
                continue;
            }
            const DISPID id = static_cast<DISPID>(control_->events[e].id);
            SHORT cancel = 0;
            VARIANT argument;
            VariantInit(&argument);
            argument.vt = VT_I2 | VT_BYREF;
            argument.piVal = &cancel;
            DISPPARAMS parameters = {cancellable ? &argument : nullptr, nullptr,
                                     cancellable ? 1U : 0U, 0};
            // A sink may unadvise while it is called: walk a copy.
            const auto copy = sinks_;
            for (const auto& sink : copy) {
                sink.second->Invoke(id, IID_NULL, 0, DISPATCH_METHOD,
                                    &parameters, nullptr, nullptr, nullptr);
            }
            return cancel != 0;
        }
        return false;
    }

    HRESULT __stdcall Invoke(DISPID id, REFIID, LCID, WORD flags,
                             DISPPARAMS* parameters, VARIANT* result,
                             EXCEPINFO* exception, UINT*) override {
        if (id == kInputId && behaviour_ != nullptr) {
            // WfcInput(Action, Argument): the arguments come last first.
            if (parameters == nullptr || parameters->cArgs < 1 ||
                parameters->cArgs > 2) {
                return DISP_E_BADPARAMCOUNT;
            }
            const auto text = [&](const UINT position) {
                VARIANT plain;
                VariantInit(&plain);
                std::string out;
                if (VariantChangeType(&plain, &parameters->rgvarg[position], 0,
                                      VT_BSTR) == S_OK) {
                    out = detail::narrow(plain.bstrVal);
                }
                VariantClear(&plain);
                return out;
            };
            const std::string action = text(parameters->cArgs - 1U);
            const std::string argument =
                parameters->cArgs == 2U ? text(0) : std::string{};
            if (result != nullptr) {
                VariantInit(result);
            }
            behaviour_->input(action, argument);
            return S_OK;
        }
        std::string member;
        bool getter = false;
        bool setter = false;
        bool method = false;
        for (std::size_t m = 0; m < control_->member_count; ++m) {
            const wfc::ui::MemberRow& row = control_->members[m];
            if (static_cast<DISPID>(row.id) != id) {
                continue;
            }
            member = detail::lower(row.name);
            getter = getter || row.kind == 'g';
            setter = setter || row.kind == 'l' || row.kind == 's';
            method = method || row.kind == 'm';
        }
        if (!getter && !setter && !method) {
            return DISP_E_MEMBERNOTFOUND;
        }
        if ((flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) != 0) {
            if (!setter || parameters == nullptr || parameters->cArgs < 1) {
                return DISP_E_MEMBERNOTFOUND;
            }
            // The value is the last argument (the first of rgvarg).
            if (behaviour_ != nullptr) {
                long error = 0;
                std::vector<std::string> events;
                const Behaviour::Index index{parameters->rgvarg + 1,
                                             parameters->cArgs - 1};
                const HRESULT handled = behaviour_->put(
                    member, index, parameters->rgvarg[0], &error, &events);
                if (handled == E_FAIL) {
                    return refuse(exception, error);
                }
                if (handled == S_OK) {
                    for (const std::string& name : events) {
                        raise(name);
                    }
                    return S_OK;
                }
            }
            VARIANT& slot = values_[id];
            VariantClear(&slot);
            VariantInit(&slot);
            return VariantCopyInd(&slot, &parameters->rgvarg[0]);
        }
        if ((flags & DISPATCH_PROPERTYGET) != 0 && getter) {
            if (result != nullptr) {
                VariantInit(result);
                if (behaviour_ != nullptr) {
                    long error = 0;
                    const Behaviour::Index index{
                        parameters != nullptr ? parameters->rgvarg : nullptr,
                        parameters != nullptr ? parameters->cArgs : 0};
                    const HRESULT handled =
                        behaviour_->get(member, index, result, &error);
                    if (handled == E_FAIL) {
                        return refuse(exception, error);
                    }
                    if (handled == S_OK) {
                        return S_OK;
                    }
                }
                const auto found = values_.find(id);
                if (found != values_.end()) {
                    return VariantCopy(result, &found->second);
                }
            }
            return S_OK;
        }
        if ((flags & DISPATCH_METHOD) != 0 && method) {
            if (result != nullptr) {
                VariantInit(result);
            }
            if (behaviour_ != nullptr) {
                const Behaviour::Index arguments{
                    parameters != nullptr ? parameters->rgvarg : nullptr,
                    parameters != nullptr ? parameters->cArgs : 0};
                if (arguments.count != 0 && arguments.arguments == nullptr) {
                    return DISP_E_BADPARAMCOUNT;
                }
                long error = 0;
                const HRESULT handled =
                    behaviour_->call(member, arguments, result, &error);
                if (handled == E_FAIL && error != 0) {
                    return refuse(exception, error);
                }
                if (handled != S_FALSE) {
                    return handled;
                }
            }
            return S_OK;
        }
        return DISP_E_MEMBERNOTFOUND;
    }

private:
    HRESULT refuse(EXCEPINFO* exception, const long error) {
        const HRESULT result = detail::fail(exception, error);
        if (exception != nullptr) {
            behaviour_->describe(error, *exception);
        }
        return result;
    }

    // The dispatch id of WfcInput (outside the ids of the member tables).
    static constexpr DISPID kInputId = 0x7F000001;

    std::atomic<long> references_{1};
    const wfc::ui::ControlClass* control_;
    std::unique_ptr<Behaviour> behaviour_;
    std::map<DISPID, VARIANT> values_;
    std::map<DWORD, IDispatch*> sinks_;
    DWORD last_cookie_ = 0;
};

// The class factory of one class.
class Factory final : public IClassFactory {
public:
    Factory(const wfc::ui::ControlClass* control, BehaviourFactory behaviour)
        : control_(control), behaviour_(behaviour) {
        ++g_objects;
    }

    Factory(const Factory&) = delete;
    Factory& operator=(const Factory&) = delete;

    ~Factory() { --g_objects; }

    HRESULT __stdcall QueryInterface(REFIID iid, void** object) override {
        if (object == nullptr) {
            return E_POINTER;
        }
        if (IsEqualIID(iid, IID_IUnknown) ||
            IsEqualIID(iid, IID_IClassFactory)) {
            *object = static_cast<IClassFactory*>(this);
            AddRef();
            return S_OK;
        }
        *object = nullptr;
        return E_NOINTERFACE;
    }

    ULONG __stdcall AddRef() override {
        return static_cast<ULONG>(++references_);
    }

    ULONG __stdcall Release() override {
        const long left = --references_;
        if (left == 0) {
            delete this;
        }
        return static_cast<ULONG>(left);
    }

    HRESULT __stdcall CreateInstance(IUnknown* outer, REFIID iid,
                                     void** object) override {
        if (object == nullptr) {
            return E_POINTER;
        }
        *object = nullptr;
        if (outer != nullptr) {
            return CLASS_E_NOAGGREGATION;
        }
        Control* control = new (std::nothrow)
            Control(control_, behaviour_ != nullptr ? behaviour_(control_->name)
                                                    : nullptr);
        if (control == nullptr) {
            return E_OUTOFMEMORY;
        }
        const HRESULT result = control->QueryInterface(iid, object);
        control->Release();
        return result;
    }

    HRESULT __stdcall LockServer(BOOL lock) override {
        if (lock != FALSE) {
            ++g_locks;
        } else {
            --g_locks;
        }
        return S_OK;
    }

private:
    std::atomic<long> references_{1};
    const wfc::ui::ControlClass* control_;
    BehaviourFactory behaviour_;
};

// DllGetClassObject: the factory of the class whose WFC or Microsoft class id
// is `clsid`. `classes` is the registration table of the library and `tables`
// the member tables, which name the same classes.
inline HRESULT get_class_object(REFCLSID clsid, REFIID iid, void** object,
                                const wfc::registration::ComClass* classes,
                                std::size_t class_count,
                                const wfc::ui::ControlClass* tables,
                                std::size_t table_count,
                                BehaviourFactory behaviour = nullptr) {
    if (object == nullptr) {
        return E_POINTER;
    }
    *object = nullptr;
    for (std::size_t c = 0; c < class_count; ++c) {
        CLSID wfc_id{};
        CLSID ms_id{};
        const bool wfc_match =
            CLSIDFromString(classes[c].wfc_clsid, &wfc_id) == S_OK &&
            IsEqualCLSID(clsid, wfc_id);
        const bool ms_match =
            classes[c].ms_clsid != nullptr &&
            CLSIDFromString(classes[c].ms_clsid, &ms_id) == S_OK &&
            IsEqualCLSID(clsid, ms_id);
        if (!wfc_match && !ms_match) {
            continue;
        }
        const std::string name = detail::narrow(classes[c].name);
        for (std::size_t t = 0; t < table_count; ++t) {
            if (!detail::same_name(tables[t].name, name)) {
                continue;
            }
            Factory* factory =
                new (std::nothrow) Factory(&tables[t], behaviour);
            if (factory == nullptr) {
                return E_OUTOFMEMORY;
            }
            const HRESULT result = factory->QueryInterface(iid, object);
            factory->Release();
            return result;
        }
    }
    return CLASS_E_CLASSNOTAVAILABLE;
}

// DllCanUnloadNow.
inline HRESULT can_unload() {
    return g_objects.load() == 0 && g_locks.load() == 0 ? S_OK : S_FALSE;
}

}  // namespace wfc::com

#endif  // WFC_CLASS_FACTORY_HPP
