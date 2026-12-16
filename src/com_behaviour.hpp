// The behaviour of the controls of the library when a COM client creates them
// (see wfc/ocx/class_factory.hpp). The rules themselves are the library's
// models, which the WFC evaluator uses too. Windows only; internal to the WFC
// libraries.

#ifndef WFC_MSCOMCTL2_COM_BEHAVIOUR_HPP
#define WFC_MSCOMCTL2_COM_BEHAVIOUR_HPP

#include <wfc/mscomctl2/dtpicker.hpp>
#include <wfc/mscomctl2/monthview.hpp>
#include <wfc/mscomctl2/scrollbar.hpp>
#include <wfc/mscomctl2/updown.hpp>
#include <wfc/ocx/class_factory.hpp>

#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace wfc::mscomctl2 {

// These controls expose Value by name and _Value as DISPID_VALUE.
inline bool is_value_member(const std::string& member) {
    return member == "value" || member == "_value";
}

// An UpDown keeps Min, Max, Value, Increment and Wrap in its model: Value is
// kept inside the range and a value outside it is error 380; a change of
// Value raises Change. The standalone control also enforces runtime
// orientation and buddy assignment rules without a container.
class UpDownBehaviour final : public wfc::com::Behaviour {
public:
    HRESULT put(const std::string& member, const Index&, const VARIANT& value,
                long* error, std::vector<std::string>* events) override {
        if (member == "wrap") {
            VARIANT flag;
            VariantInit(&flag);
            if (VariantChangeType(&flag, const_cast<VARIANT*>(&value), 0,
                                  VT_BOOL) != S_OK) {
                *error = 13;
                return E_FAIL;
            }
            model_.set_wrap(flag.boolVal != VARIANT_FALSE);
            return S_OK;
        }
        if (member == "orientation") {
            *error = 382;  // set only at design time
            return E_FAIL;
        }
        if (member == "buddycontrol") {
            if (value.vt == VT_BSTR && SysStringLen(value.bstrVal) == 0) {
                return S_OK;
            }
            *error = 380;  // standalone objects have no control container
            return E_FAIL;
        }
        if (member == "buddyproperty") {
            *error = 35754;  // BuddyControl must be set first
            return E_FAIL;
        }
        if (member == "autobuddy" || member == "syncbuddy") {
            VARIANT flag{};
            if (FAILED(VariantChangeType(&flag, &value, 0, VT_BOOL))) {
                *error = 13;
                return E_FAIL;
            }
            if (flag.boolVal == VARIANT_FALSE) {
                return S_OK;
            }
            *error = member == "autobuddy" ? 35756 : 35754;
            return E_FAIL;
        }
        if (member != "min" && member != "max" && member != "value" &&
            member != "increment") {
            return S_FALSE;
        }
        VARIANT number;
        VariantInit(&number);
        const HRESULT converted = VariantChangeType(&number, &value, 0, VT_I4);
        if (converted != S_OK) {
            *error = converted == DISP_E_OVERFLOW ? 6 : 13;
            return E_FAIL;
        }
        const long wanted = number.lVal;
        if (member == "increment") {
            if (wanted < 0) {
                *error = 380;
                return E_FAIL;
            }
            model_.set_increment(wanted);
            return S_OK;
        }
        const auto outcome = member == "min"   ? model_.set_min(wanted)
                             : member == "max" ? model_.set_max(wanted)
                                               : model_.set_value(wanted);
        if (!outcome.valid) {
            *error = 380;  // invalid property value
            return E_FAIL;
        }
        if (outcome.changed) {
            events->push_back("Change");
        }
        return S_OK;
    }

    HRESULT get(const std::string& member, const Index&, VARIANT* result,
                long*) override {
        if (member == "wrap") {
            result->vt = VT_BOOL;
            result->boolVal = model_.wrap() ? VARIANT_TRUE : VARIANT_FALSE;
            return S_OK;
        }
        if (member == "autobuddy" || member == "syncbuddy") {
            result->vt = VT_BOOL;
            result->boolVal = VARIANT_FALSE;
            return S_OK;
        }
        long number = 0;
        if (member == "min") {
            number = model_.min();
        } else if (member == "max") {
            number = model_.max();
        } else if (member == "value") {
            number = model_.value();
        } else if (member == "increment") {
            number = model_.increment();
        } else if (member != "orientation") {
            return S_FALSE;
        }
        result->vt = VT_I4;
        result->lVal = number;
        return S_OK;
    }

private:
    UpDownModel model_;
};

// A MonthView keeps its dates, range, selection and bold days in its model:
// Value, SelStart, SelEnd, MinDate and MaxDate are dates kept in order and in
// range, Day, Month and Year are the parts of Value, and a date outside the
// range is error 380. DayBold(date) and VisibleDays(index) take an index. The
// other properties are stored by the control as for any member.
class MonthViewBehaviour final : public wfc::com::Behaviour {
public:
    HRESULT put(const std::string& member, const Index& index,
                const VARIANT& value, long* error,
                std::vector<std::string>*) override {
        if (member == "daybold") {
            long date = 0;
            VARIANT flag;
            VariantInit(&flag);
            if (index.count < 1 || !to_date(index.arguments[0], date) ||
                VariantChangeType(&flag, const_cast<VARIANT*>(&value), 0,
                                  VT_BOOL) != S_OK) {
                *error = 13;
                return E_FAIL;
            }
            bold_.set(date, flag.boolVal != VARIANT_FALSE);
            return S_OK;
        }
        if (member == "multiselect") {
            VARIANT flag;
            VariantInit(&flag);
            if (VariantChangeType(&flag, const_cast<VARIANT*>(&value), 0,
                                  VT_BOOL) != S_OK) {
                *error = 13;
                return E_FAIL;
            }
            model_.set_multi_select(flag.boolVal != VARIANT_FALSE);
            return S_OK;
        }
        if (member == "maxselcount" || member == "startofweek" ||
            member == "day" || member == "month" || member == "year" ||
            member == "dayofweek" || member == "week") {
            VARIANT number;
            VariantInit(&number);
            const auto type =
                static_cast<VARTYPE>(member == "week" ? VT_I2 : VT_I4);
            const HRESULT converted =
                VariantChangeType(&number, &value, 0, type);
            if (converted != S_OK) {
                *error =
                    member == "week" && converted == DISP_E_OVERFLOW ? 6 : 13;
                return E_FAIL;
            }
            if (member == "week") {
                return model_.set_week(number.iVal).valid ? S_OK
                                                          : refuse(error);
            }
            if (member == "dayofweek") {
                return model_.set_weekday(number.lVal).valid ? S_OK
                                                             : refuse(error);
            }
            if (member == "maxselcount") {
                if (const long refused = MonthViewModel::max_sel_count_error(
                        number.lVal, model_.multi_select());
                    refused != 0) {
                    *error = refused;
                    return E_FAIL;
                }
                model_.set_max_sel_count(number.lVal);
                return S_OK;
            }
            if (member == "startofweek") {
                if (number.lVal < 1 || number.lVal > 7) {
                    return refuse(error);
                }
                model_.set_first_day(number.lVal);
                return S_OK;
            }
            const auto outcome = model_.set_part(
                member == "year"    ? MonthViewModel::Part::Year
                : member == "month" ? MonthViewModel::Part::Month
                                    : MonthViewModel::Part::Day,
                number.lVal);
            return outcome.valid ? S_OK : refuse(error);
        }
        if (is_value_member(member) || member == "selstart" ||
            member == "selend" || member == "mindate" || member == "maxdate") {
            long date = 0;
            if (!to_date(value, date)) {
                *error = 13;
                return E_FAIL;
            }
            const auto outcome =
                member == "mindate"       ? model_.set_min(date)
                : member == "maxdate"     ? model_.set_max(date)
                : is_value_member(member) ? model_.set_value(date)
                : member == "selstart"    ? model_.set_sel_start(date)
                                          : model_.set_sel_end(date);
            return outcome.valid ? S_OK : refuse(error);
        }
        return S_FALSE;
    }

    HRESULT get(const std::string& member, const Index& index, VARIANT* result,
                long* error) override {
        if (member == "daybold" || member == "visibledays") {
            long date = 0;
            if (index.count < 1) {
                *error = 13;
                return E_FAIL;
            }
            if (member == "visibledays") {
                VARIANT number;
                VariantInit(&number);
                if (VariantChangeType(&number,
                                      const_cast<VARIANT*>(&index.arguments[0]),
                                      0, VT_I4) != S_OK) {
                    *error = 13;
                    return E_FAIL;
                }
                return model_.visible_day(number.lVal, date)
                           ? give_date(result, date)
                           : refuse(error);
            }
            if (!to_date(index.arguments[0], date)) {
                *error = 13;
                return E_FAIL;
            }
            result->vt = VT_BOOL;
            result->boolVal =
                bold_.is_bold(date) ? VARIANT_TRUE : VARIANT_FALSE;
            return S_OK;
        }
        if (is_value_member(member)) {
            return give_date(result, model_.value());
        }
        if (member == "selstart") {
            return give_date(result, model_.sel_start());
        }
        if (member == "selend") {
            return give_date(result, model_.sel_end());
        }
        if (member == "mindate") {
            return give_date(result, model_.min());
        }
        if (member == "maxdate") {
            return give_date(result, model_.max());
        }
        if (member == "multiselect") {
            result->vt = VT_BOOL;
            result->boolVal =
                model_.multi_select() ? VARIANT_TRUE : VARIANT_FALSE;
            return S_OK;
        }
        long number = 0;
        if (member == "day") {
            number = model_.parts().day;
        } else if (member == "month") {
            number = model_.parts().month;
        } else if (member == "year") {
            number = model_.parts().year;
        } else if (member == "dayofweek") {
            number = model_.parts().weekday;
        } else if (member == "week") {
            number = model_.week();
        } else if (member == "maxselcount") {
            number = model_.max_sel_count();
        } else if (member == "startofweek") {
            number = model_.first_day();
        } else {
            return S_FALSE;
        }
        if (member == "dayofweek" || member == "startofweek") {
            result->vt = VT_I4;
            result->lVal = number;
        } else {
            result->vt = VT_I2;
            result->iVal = static_cast<SHORT>(number);
        }
        return S_OK;
    }

private:
    // A Variant as a whole date serial.
    static bool to_date(const VARIANT& value, long& date) {
        VARIANT converted;
        VariantInit(&converted);
        if (VariantChangeType(&converted, const_cast<VARIANT*>(&value), 0,
                              VT_DATE) != S_OK) {
            return false;
        }
        date = static_cast<long>(std::floor(converted.date));
        return true;
    }

    static HRESULT give_date(VARIANT* result, const long date) {
        result->vt = VT_DATE;
        result->date = static_cast<DATE>(date);
        return S_OK;
    }

    static HRESULT refuse(long* error) {
        *error = 380;  // invalid property value
        return E_FAIL;
    }

    MonthViewModel model_{calendar::today()};
    DayBold bold_;
};

// A DTPicker keeps its date and time in its model: Value is a Date, or Null
// while CheckBox is True and the box is cleared; MinDate and MaxDate keep it in
// range; Day, Month, Year, Hour, Minute, Second and DayOfWeek are its parts
// (Null when it is Null). A value outside the range is error 380, and a change
// of Value raises Change. Format is a Long enumeration and does not change
// the date or the saved CustomFormat text.
class DateTimePickerBehaviour final : public wfc::com::Behaviour {
public:
    HRESULT put(const std::string& member, const Index&, const VARIANT& value,
                long* error, std::vector<std::string>* events) override {
        using Part = DateTimePickerModel::Part;
        if (member == "format") {
            VARIANT number;
            VariantInit(&number);
            const HRESULT converted = VariantChangeType(
                &number, const_cast<VARIANT*>(&value), 0, VT_I4);
            if (FAILED(converted)) {
                *error = converted == DISP_E_OVERFLOW ? 6 : 13;
                return E_FAIL;
            }
            if (number.lVal < 0 || number.lVal > 3) {
                return refuse(error);
            }
            format_ = number.lVal;
            return S_OK;
        }
        if (member == "checkbox") {
            VARIANT flag;
            VariantInit(&flag);
            if (VariantChangeType(&flag, const_cast<VARIANT*>(&value), 0,
                                  VT_BOOL) != S_OK) {
                *error = 13;
                return E_FAIL;
            }
            model_.set_checkbox(flag.boolVal != VARIANT_FALSE);
            return S_OK;
        }
        if (is_value_member(member)) {
            if (value.vt == VT_NULL) {
                const auto outcome = model_.set_null();
                return finish(outcome, error, events);
            }
            double date = 0;
            if (!to_date(value, date)) {
                *error = 13;
                return E_FAIL;
            }
            return finish(model_.set_value(date), error, events);
        }
        if (member == "mindate" || member == "maxdate") {
            double date = 0;
            if (!to_date(value, date)) {
                *error = 13;
                return E_FAIL;
            }
            const long day = static_cast<long>(std::floor(date));
            const auto outcome =
                member == "mindate" ? model_.set_min(day) : model_.set_max(day);
            return outcome.valid ? S_OK : refuse(error);
        }
        if (member == "day" || member == "month" || member == "year" ||
            member == "hour" || member == "minute" || member == "second") {
            VARIANT number;
            VariantInit(&number);
            if (model_.is_null()) {
                return refuse(error);
            }
            if (VariantChangeType(&number, const_cast<VARIANT*>(&value), 0,
                                  VT_I4) != S_OK) {
                *error = 13;
                return E_FAIL;
            }
            return finish(model_.set_part(member == "year"     ? Part::Year
                                          : member == "month"  ? Part::Month
                                          : member == "day"    ? Part::Day
                                          : member == "hour"   ? Part::Hour
                                          : member == "minute" ? Part::Minute
                                                               : Part::Second,
                                          number.lVal),
                          error, events);
        }
        return S_FALSE;
    }

    HRESULT get(const std::string& member, const Index&, VARIANT* result,
                long*) override {
        if (member == "format") {
            result->vt = VT_I4;
            result->lVal = format_;
            return S_OK;
        }
        if (is_value_member(member)) {
            if (model_.is_null()) {
                result->vt = VT_NULL;
                return S_OK;
            }
            result->vt = VT_DATE;
            result->date = model_.value();
            return S_OK;
        }
        if (member == "mindate" || member == "maxdate") {
            result->vt = VT_DATE;
            result->date = static_cast<DATE>(
                member == "mindate" ? model_.min() : model_.max());
            return S_OK;
        }
        if (member == "checkbox") {
            result->vt = VT_BOOL;
            result->boolVal = model_.checkbox() ? VARIANT_TRUE : VARIANT_FALSE;
            return S_OK;
        }
        if (member == "day" || member == "month" || member == "year" ||
            member == "hour" || member == "minute" || member == "second" ||
            member == "dayofweek") {
            if (model_.is_null()) {
                result->vt = VT_NULL;
                return S_OK;
            }
            const auto parts = model_.parts();
            result->vt = VT_I2;
            result->iVal =
                static_cast<SHORT>(member == "day"      ? parts.day
                                   : member == "month"  ? parts.month
                                   : member == "year"   ? parts.year
                                   : member == "hour"   ? parts.hour
                                   : member == "minute" ? parts.minute
                                   : member == "second" ? parts.second
                                                        : parts.weekday);
            return S_OK;
        }
        return S_FALSE;
    }

private:
    static bool to_date(const VARIANT& value, double& date) {
        VARIANT converted;
        VariantInit(&converted);
        if (VariantChangeType(&converted, const_cast<VARIANT*>(&value), 0,
                              VT_DATE) != S_OK) {
            return false;
        }
        date = converted.date;
        return true;
    }

    static HRESULT refuse(long* error) {
        *error = 380;  // invalid property value
        return E_FAIL;
    }

    static HRESULT finish(const DateTimePickerModel::Outcome& outcome,
                          long* error, std::vector<std::string>* events) {
        if (!outcome.valid) {
            return refuse(error);
        }
        if (outcome.changed) {
            events->push_back("Change");
        }
        return S_OK;
    }

    DateTimePickerModel model_{static_cast<double>(calendar::today())};
    LONG format_ = 1;
};

// A FlatScrollBar keeps Min, Max, Value, SmallChange and LargeChange in its
// model as the intrinsic scroll bars do: Min may be above Max, a Value outside
// the range is error 380, and a change of Value raises Change. The other
// properties are stored by the control as for any member.
class FlatScrollBarBehaviour final : public wfc::com::Behaviour {
public:
    HRESULT put(const std::string& member, const Index&, const VARIANT& value,
                long* error, std::vector<std::string>* events) override {
        if (member != "min" && member != "max" && !is_value_member(member) &&
            member != "smallchange" && member != "largechange") {
            return S_FALSE;
        }
        VARIANT number;
        VariantInit(&number);
        const HRESULT converted =
            VariantChangeType(&number, const_cast<VARIANT*>(&value), 0, VT_I2);
        if (converted != S_OK) {
            *error = converted == DISP_E_OVERFLOW ? 6 : 13;
            return E_FAIL;
        }
        const long wanted = number.iVal;
        if (member == "min") {
            model_.set_min(wanted);
        } else if (member == "max") {
            model_.set_max(wanted);
        } else if (member == "smallchange") {
            model_.set_small_change(wanted);
        } else if (member == "largechange") {
            model_.set_large_change(wanted);
        } else {
            const auto outcome = model_.set_value(wanted);
            if (!outcome.valid) {
                *error = 380;  // invalid property value
                return E_FAIL;
            }
            if (outcome.changed) {
                events->push_back("Change");
            }
        }
        return S_OK;
    }

    HRESULT get(const std::string& member, const Index&, VARIANT* result,
                long*) override {
        long number = 0;
        if (member == "min") {
            number = model_.min();
        } else if (member == "max") {
            number = model_.max();
        } else if (is_value_member(member)) {
            number = model_.value();
        } else if (member == "smallchange") {
            number = model_.small_change();
        } else if (member == "largechange") {
            number = model_.large_change();
        } else {
            return S_FALSE;
        }
        result->vt = VT_I2;
        result->iVal = static_cast<short>(number);
        return S_OK;
    }

private:
    ScrollBarModel model_;
};

// Center and BackStyle of an Animation are set at design time only.
class AnimationBehaviour final : public wfc::com::Behaviour {
public:
    HRESULT put(const std::string& member, const Index&, const VARIANT&,
                long* error, std::vector<std::string>*) override {
        if (member == "center" || member == "backstyle") {
            *error = 382;
            return E_FAIL;
        }
        return S_FALSE;
    }

    HRESULT get(const std::string&, const Index&, VARIANT*, long*) override {
        return S_FALSE;
    }
};

// The behaviour of the class called `class_name`.
inline std::unique_ptr<wfc::com::Behaviour> make_behaviour(
    const char* class_name) {
    if (_stricmp(class_name, "Animation") == 0) {
        return std::make_unique<AnimationBehaviour>();
    }
    if (_stricmp(class_name, "UpDown") == 0) {
        return std::make_unique<UpDownBehaviour>();
    }
    if (_stricmp(class_name, "MonthView") == 0) {
        return std::make_unique<MonthViewBehaviour>();
    }
    if (_stricmp(class_name, "DTPicker") == 0) {
        return std::make_unique<DateTimePickerBehaviour>();
    }
    if (_stricmp(class_name, "FlatScrollBar") == 0) {
        return std::make_unique<FlatScrollBarBehaviour>();
    }
    return nullptr;
}

}  // namespace wfc::mscomctl2

#endif  // WFC_MSCOMCTL2_COM_BEHAVIOUR_HPP
