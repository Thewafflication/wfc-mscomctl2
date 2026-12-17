// The MSComCtl2 controls (mscomct2.ocx): Animation, UpDown, MonthView,
// DTPicker and FlatScrollBar, one at a time. Included once by forms.cpp after
// the other OCX libraries, inside namespace wfc::detail. Internal to the WFC
// evaluator; not part of the public API.
//
// Done so far: UpDown. The class tables are in mscomctl2_tables.cpp; the
// defaults and the shared range handling (Value, Min, Max and Change) are in
// mscomctl.inc, with ProgressBar and Slider.

// ----- UpDown ----------------------------------------------------------------
//
// A pair of arrows that steps Value by Increment between Min and Max. A click
// raises Change and then UpClick or DownClick. With Wrap the value goes round
// from Max to Min and back. Measured with Visual Basic 6 (control-probe-8 of
// the WFC repository).

// The properties of the control as the library's model of its behaviour
// (wfc/mscomctl2/updown.hpp).
[[nodiscard]] wfc::mscomctl2::UpDownModel updown_model(ControlObject& self) {
    return wfc::mscomctl2::UpDownModel{
        static_cast<long>(number_property(self, "min")),
        static_cast<long>(number_property(self, "max")),
        static_cast<long>(number_property(self, "value")),
        static_cast<long>(number_property(self, "increment")),
        control_flag(self, "wrap")};
}

// Shows the window what the program made of its own input.
void answer_host(Interpreter& in, ControlObject& self) {
    const bool echoed = self.comctl != nullptr && self.comctl->from_host;
    ComctlSupport::from_host(self, false);
    comctl_push(in, self);
    ComctlSupport::from_host(self, echoed);
}

// The user clicks an arrow (a scripted `ui <control> up|down`). The window
// tells `step up|down`, again and again while the arrow is held down, and
// `release up|down`: Value follows the first, the Click event the second.
[[nodiscard]] bool updown_input(Interpreter& in, ControlObject& self,
                                const std::string& action,
                                const std::string& rest) {
    const bool part = action == "step" || action == "release";
    const std::string& arrow = part ? rest : action;
    if (arrow != "up" && arrow != "down") {
        return true;
    }
    const bool up = arrow == "up";
    const char* const click = up ? "UpClick" : "DownClick";
    if (action == "release") {
        return raise_event(in, self, click, {});
    }
    updown_sync_in(in, self);
    wfc::mscomctl2::UpDownModel model = updown_model(self);
    if (model.click(up).changed) {
        self.values["value"] = Value{static_cast<Integer>(model.value())};
        updown_sync_out(in, self);
        answer_host(in, self);
        if (!raise_event(in, self, "Change", {})) {
            return false;
        }
    }
    return part || raise_event(in, self, click, {});
}

// ----- The buddy of an UpDown -----------------------------------------------
//
// BuddyControl is a control whose BuddyProperty follows Value while SyncBuddy
// is True: a new Value goes to the buddy, and an arrow starts from the number
// the buddy holds. With AutoBuddy the buddy is the control before the UpDown
// in the tab order, or the one after it when there is none. The UpDown sits at
// the edge of its buddy, which gives up the room for it. In a .frm file
// BuddyControl is the buddy's name and BuddyProperty a dispatch id, which
// stands for the buddy's default property; the places are those saved.

namespace {

// The width of the arrows beside a buddy, in twips.
constexpr double kUpDownWidth = 255.0;

struct UpDownState final : OcxState {
    bool placed{};    // beside its buddy
    bool left{};      // at its left edge
    double own[4]{};  // Left, Top, Width and Height without a buddy, in twips
};

[[nodiscard]] UpDownState& updown_state(ControlObject& self) {
    auto& slot = state_of(self).ocx;
    if (slot == nullptr) {
        slot = std::make_shared<UpDownState>();
    }
    return static_cast<UpDownState&>(*slot);
}

// The place of a control in the tab order: TabIndex, or without one (a form
// file written by hand) the order of the controls. -1: not in the tab order.
[[nodiscard]] double tab_place(const ControlObject& control) {
    const auto found = control.values.find("tabindex");
    if (found != control.values.end()) {
        return as_double(found->second);
    }
    return ui::find_member(*control.cls, "tabindex", 'l') != nullptr ||
                   control.class_key == "updown"
               ? static_cast<double>(control.order)
               : -1.0;
}

// The buddy AutoBuddy finds.
[[nodiscard]] ControlObject* updown_neighbour(ControlObject& self) {
    const auto form = self.form.lock();
    if (form == nullptr) {
        return nullptr;
    }
    const double own = tab_place(self);
    ControlObject* before = nullptr;
    ControlObject* after = nullptr;
    FormSupport::for_each_control(*form, [&](ControlObject& other) {
        const double place = tab_place(other);
        if (place < 0.0 || &other == &self || other.class_key == "updown") {
            return;
        }
        if (place < own) {
            if (before == nullptr || place > tab_place(*before)) {
                before = &other;
            }
        } else if (after == nullptr || place < tab_place(*after)) {
            after = &other;
        }
    });
    return before != nullptr ? before : after;
}

[[nodiscard]] ControlObject* updown_buddy(ControlObject& self) {
    const auto form = self.form.lock();
    if (form == nullptr) {
        return nullptr;
    }
    const auto found = self.values.find("buddycontrol");
    if (found == self.values.end()) {
        return nullptr;
    }
    if (ControlObject* object = control_of(found->second)) {
        return object;
    }
    const auto* name = std::get_if<std::string>(&found->second);
    if (name == nullptr || name->empty()) {
        return nullptr;
    }
    const std::string wanted = lower_text(*name);
    if (ControlObject* single = FormSupport::control_named(*form, wanted, -1)) {
        return single;
    }
    // BuddyIndex is the element of a control array.
    const auto element = self.values.find("buddyindex");
    return element == self.values.end()
               ? nullptr
               : FormSupport::control_named(
                     *form, wanted,
                     static_cast<long>(as_double(element->second)));
}

// The buddy's property as a lower-case name: BuddyProperty when it is a name,
// the default property of the buddy otherwise (also for a dispatch id).
[[nodiscard]] std::string updown_buddy_property(ControlObject& self,
                                                const ControlObject& buddy) {
    const auto found = self.values.find("buddyproperty");
    if (found != self.values.end()) {
        if (const auto* name = std::get_if<std::string>(&found->second);
            name != nullptr && !name->empty()) {
            char* end = nullptr;
            std::strtod(name->c_str(), &end);
            if (end == name->c_str() || *end != '\0') {
                return lower_text(*name);
            }
        }
    }
    return default_property_of(buddy.class_key);
}

// Moves a control to a place in twips.
void updown_move(Interpreter& in, ControlObject& control, const double left,
                 const double top, const double width, const double height) {
    double sx = 1.0;
    double sy = 1.0;
    double ox = 0.0;
    double oy = 0.0;
    static_cast<void>(FormSupport::geometry_scale(control, sx, sy, ox, oy));
    const std::pair<const char*, double> places[] = {{"left", left * sx + ox},
                                                     {"top", top * sy + oy},
                                                     {"width", width * sx},
                                                     {"height", height * sy}};
    for (const auto& [member, place] : places) {
        NativeFailure ignored;
        std::vector<CallArgument> none;
        static_cast<void>(control.put(
            in, member, none, Value{static_cast<float>(place)}, ignored));
    }
}

// The buddy gets its room back.
void updown_leave(Interpreter& in, ControlObject& self) {
    UpDownState& state = updown_state(self);
    ControlObject* buddy = updown_buddy(self);
    if (!std::exchange(state.placed, false) || buddy == nullptr) {
        return;
    }
    updown_move(
        in, *buddy,
        number_property(*buddy, "left") - (state.left ? kUpDownWidth : 0.0),
        number_property(*buddy, "top"),
        number_property(*buddy, "width") + kUpDownWidth,
        number_property(*buddy, "height"));
    updown_move(in, self, state.own[0], state.own[1], state.own[2],
                state.own[3]);
}

// The UpDown goes to the edge of its buddy that Alignment names.
void updown_join(Interpreter& in, ControlObject& self) {
    UpDownState& state = updown_state(self);
    ControlObject* buddy = updown_buddy(self);
    if (buddy == nullptr || state.placed) {
        return;
    }
    int at = 0;
    for (const char* member : {"left", "top", "width", "height"}) {
        state.own[at++] = number_property(self, member);
    }
    state.placed = true;
    state.left = number_property(self, "alignment") == 0.0;
    const double left = number_property(*buddy, "left");
    const double top = number_property(*buddy, "top");
    const double height = number_property(*buddy, "height");
    const double width =
        std::max(0.0, number_property(*buddy, "width") - kUpDownWidth);
    updown_move(in, *buddy, state.left ? left + kUpDownWidth : left, top, width,
                height);
    updown_move(in, self, state.left ? left : left + width, top, kUpDownWidth,
                height);
}

// Another buddy, or none: it is shown through its own default property.
void updown_take_buddy(Interpreter& in, ControlObject& self,
                       const ControlObject* buddy) {
    updown_leave(in, self);
    self.values["buddyproperty"] = Value{std::string{}};
    if (buddy == nullptr) {
        self.values["buddycontrol"] = Value{std::string{}};
        self.values["syncbuddy"] = Value{false};
        return;
    }
    if (const auto instance = buddy->self.lock()) {
        self.values["buddycontrol"] = Value{ObjectInstance{instance}};
        updown_join(in, self);
    }
}

}  // namespace

// Value has been set or stepped: the buddy follows.
void updown_sync_out(Interpreter& in, ControlObject& self) {
    ControlObject* buddy =
        control_flag(self, "syncbuddy") ? updown_buddy(self) : nullptr;
    if (buddy == nullptr) {
        return;
    }
    const std::string property = updown_buddy_property(self, *buddy);
    if (property.empty()) {
        return;
    }
    const long value = static_cast<long>(number_property(self, "value"));
    const Value wanted = property == "text" || property == "caption"
                             ? Value{std::to_string(value)}
                             : Value{static_cast<Integer>(value)};
    NativeFailure ignored;
    std::vector<CallArgument> none;
    static_cast<void>(buddy->put(in, property, none, wanted, ignored));
}

// An arrow starts from the number the buddy holds; what is no number is 0.
void updown_sync_in(Interpreter& in, ControlObject& self) {
    ControlObject* buddy =
        control_flag(self, "syncbuddy") ? updown_buddy(self) : nullptr;
    if (buddy == nullptr) {
        return;
    }
    const std::string property = updown_buddy_property(self, *buddy);
    NativeFailure ignored;
    std::vector<CallArgument> none;
    Value held;
    if (property.empty() || !buddy->get(in, property, none, held, ignored) ||
        ignored.number != 0) {
        return;
    }
    if (!coerce_property(in, held, "Long", ignored)) {
        held = Value{Integer{0}};
    }
    auto model = updown_model(self);
    model.take(static_cast<long>(as_double(held)));
    self.values["value"] = Value{static_cast<Integer>(model.value())};
}

// Reading gives the name of the buddy, and nothing for BuddyProperty.
[[nodiscard]] bool updown_get(ControlObject& self, const std::string& member,
                              Value& result) {
    if (member == "buddyproperty") {
        result = Value{std::string{}};
        return true;
    }
    if (member == "buddycontrol") {
        const ControlObject* buddy = updown_buddy(self);
        result = Value{buddy != nullptr ? buddy->display_name : std::string{}};
        return true;
    }
    return false;
}

[[nodiscard]] bool updown_put(Interpreter& in, ControlObject& self,
                              const std::string& member, const Value& value,
                              NativeFailure& failure) {
    const NativeFailure invalid{380, "Invalid property value"};
    const NativeFailure no_buddy{35754, "No buddy control"};
    if (member == "value" || member == "min" || member == "max") {
        Value converted = value;
        if (!coerce_row(in, self, member, converted, failure)) {
            return true;
        }
        auto model = updown_model(self);
        const long number = static_cast<long>(as_double(converted));
        const auto outcome = member == "min"   ? model.set_min(number)
                             : member == "max" ? model.set_max(number)
                                               : model.set_value(number);
        if (!outcome.valid) {
            failure = invalid;
            return true;
        }
        self.values[member] = converted;
        self.values["value"] = Value{static_cast<Integer>(model.value())};
        if (outcome.changed) {
            updown_sync_out(in, self);
            if (!raise_event(in, self, "Change", {})) {
                failure = FormSupport::reported();
            }
        }
        return true;
    }
    if (member == "buddycontrol") {
        ControlObject* buddy = control_of(value);
        const auto* name = std::get_if<std::string>(&value);
        const bool none = std::holds_alternative<Nothing>(value) ||
                          (name != nullptr && name->empty());
        if (name != nullptr && !none) {
            const auto form = self.form.lock();
            buddy = form == nullptr ? nullptr
                                    : FormSupport::control_named(
                                          *form, lower_text(*name), -1);
        }
        if (!none && (buddy == nullptr || buddy->is_form ||
                      buddy->class_key == "updown")) {
            failure = invalid;
            return true;
        }
        self.values["autobuddy"] = Value{false};
        updown_take_buddy(in, self, none ? nullptr : buddy);
        return true;
    }
    if (member == "buddyproperty") {
        const ControlObject* buddy = updown_buddy(self);
        if (buddy == nullptr) {
            failure = no_buddy;
            return true;
        }
        const auto* name = std::get_if<std::string>(&value);
        const std::string wanted =
            name != nullptr ? lower_text(*name) : std::string{};
        if (wanted.empty() ||
            (wanted != "tag" &&
             ui::find_member(*buddy->cls, wanted, 'l') == nullptr)) {
            failure = invalid;
            return true;
        }
        self.values["buddyproperty"] = Value{wanted};
        return true;
    }
    if (member == "autobuddy" || member == "syncbuddy") {
        Value converted = value;
        if (!coerce_row(in, self, member, converted, failure)) {
            return true;
        }
        const bool on = converted == Value{true};
        if (member == "syncbuddy") {
            if (on && updown_buddy(self) == nullptr) {
                failure = no_buddy;
                return true;
            }
        } else if (on != control_flag(self, "autobuddy")) {
            ControlObject* buddy = on ? updown_neighbour(self) : nullptr;
            if (on && buddy == nullptr) {
                failure = NativeFailure{35756, "No buddy control"};
                return true;
            }
            updown_take_buddy(in, self, buddy);
        }
        self.values[member] = Value{on};
        return true;
    }
    if (member == "alignment") {
        Value converted = value;
        if (!coerce_row(in, self, member, converted, failure)) {
            return true;
        }
        const double wanted = as_double(converted);
        if (wanted != 0.0 && wanted != 1.0) {
            failure = invalid;
            return true;
        }
        const bool beside = updown_state(self).placed;
        if (beside) {
            updown_leave(in, self);
        }
        self.values["alignment"] = converted;
        if (beside) {
            updown_join(in, self);
        }
        return true;
    }
    return false;
}

// The form has loaded: a synchronized buddy shows its UpDown's value.
void comctl_form_loaded(Interpreter& in, InstanceData& form) {
    // A form file names the ImageList of a control and the buddy of an UpDown;
    // their properties give the control.
    FormSupport::for_each_control(form, [&](ControlObject& control) {
        if (control.comctl == nullptr) {
            return;
        }
        for (const char* member :
             {"imagelist", "hotimagelist", "disabledimagelist", "icons",
              "smallicons", "columnheadericons", "buddycontrol"}) {
            const auto found = control.values.find(member);
            if (found == control.values.end()) {
                continue;
            }
            const auto* name = std::get_if<std::string>(&found->second);
            ControlObject* linked =
                name == nullptr || name->empty()
                    ? nullptr
                    : FormSupport::control_named(form, lower_text(*name), -1);
            if (linked == nullptr) {
                continue;
            }
            if (const auto instance = linked->self.lock()) {
                found->second = Value{ObjectInstance{instance}};
                if (linked->class_key == "imagelist") {
                    linked->values["_bound"] = Value{true};
                }
            }
        }
    });
    FormSupport::for_each_control(form, [&](ControlObject& control) {
        if (control.class_key != "updown") {
            return;
        }
        if (updown_buddy(control) == nullptr &&
            control_flag(control, "autobuddy")) {
            if (const ControlObject* buddy = updown_neighbour(control)) {
                if (const auto instance = buddy->self.lock()) {
                    control.values["buddycontrol"] =
                        Value{ObjectInstance{instance}};
                }
            }
        }
        if (updown_buddy(control) != nullptr) {
            // The file has both where the designer left them.
            UpDownState& state = updown_state(control);
            state.placed = true;
            state.left = number_property(control, "alignment") == 0.0;
            int at = 0;
            for (const char* member : {"left", "top", "width", "height"}) {
                state.own[at++] = number_property(control, member);
            }
        }
        updown_sync_out(in, control);
    });
}

// ----- MonthView
// ---------------------------------------------------------------
//
// A calendar. Value is the selected date (SelStart and SelEnd with
// MultiSelect, up to MaxSelCount days); Day, Month, Year, DayOfWeek and Week
// are the parts of Value; MinDate and MaxDate keep it in range (380 outside).
// VisibleDays(1 to 42) are the days the calendar shows, DayBold(date) marks one
// of them. The user selecting a date raises SelChange(StartDate, EndDate,
// Cancel) and then DateClick(date); a double click adds DateDblClick. Dates in
// scripts are `yyyy-mm-dd`. Measured with WFC's control-probe-9.

namespace {

struct MonthViewState final : OcxState {
    wfc::mscomctl2::DayBold bold;
    long shown = 0;  // the first month shown (month_of), 0 not yet known
    // The selection before the one whose SelChange was cancelled.
    std::optional<wfc::mscomctl2::MonthViewModel> cancelled;
};

[[nodiscard]] MonthViewState& month_state(ControlObject& self) {
    auto& slot = state_of(self).ocx;
    if (slot == nullptr) {
        slot = std::make_shared<MonthViewState>();
    }
    return static_cast<MonthViewState&>(*slot);
}

[[nodiscard]] double month_first_date() {
    return static_cast<double>(wfc::mscomctl2::calendar::first_date());
}

[[nodiscard]] double month_last_date() {
    return static_cast<double>(wfc::mscomctl2::calendar::last_date());
}

[[nodiscard]] double month_date_of(ControlObject& self, const char* name,
                                   const double fallback) {
    const auto found = self.values.find(name);
    if (found != self.values.end()) {
        if (const auto* date = std::get_if<DateValue>(&found->second)) {
            return date->serial;
        }
    }
    return fallback;
}

// A form file keeps the date of the control as CurrentDate (a serial).
[[nodiscard]] double month_design_date(ControlObject& self) {
    const auto found = self.values.find("currentdate");
    if (found != self.values.end() &&
        !std::holds_alternative<std::string>(found->second)) {
        return std::floor(as_double(found->second));
    }
    return static_cast<double>(wfc::mscomctl2::calendar::today());
}

[[nodiscard]] double month_value(ControlObject& self) {
    return month_date_of(self, "value", month_design_date(self));
}

[[nodiscard]] double month_min(ControlObject& self) {
    return month_date_of(self, "mindate",
                         static_cast<double>(wfc::mscomctl2::kMonthViewFirst));
}

[[nodiscard]] double month_max(ControlObject& self) {
    return month_date_of(self, "maxdate", month_last_date());
}

[[nodiscard]] double month_sel_start(ControlObject& self) {
    return month_date_of(self, "selstart", std::floor(month_value(self)));
}

[[nodiscard]] double month_sel_end(ControlObject& self) {
    return month_date_of(self, "selend", month_sel_start(self));
}

[[nodiscard]] Value month_date_value(const double serial) {
    return Value{DateValue{serial}};
}

// `yyyy-mm-dd` to a date serial; false for anything else.
[[nodiscard]] bool month_parse(const std::string& text, double& serial) {
    long date = 0;
    if (!wfc::mscomctl2::calendar::parse_date(text, date)) {
        return false;
    }
    serial = static_cast<double>(date);
    return true;
}

// A numeric or Boolean property (1 for True), the default when it is not set.
[[nodiscard]] long property_or_default(ControlObject& self, const char* name) {
    const auto found = self.values.find(name);
    const auto value = found != self.values.end()
                           ? std::optional<Value>{found->second}
                           : comctl_default(self.class_key, name);
    if (!value.has_value()) {
        return 0;
    }
    const auto* flag = std::get_if<bool>(&*value);
    return flag != nullptr ? static_cast<long>(*flag)
                           : static_cast<long>(as_double(*value));
}

// The properties of the control as the library's model of its behaviour
// (wfc/mscomctl2/monthview.hpp).
[[nodiscard]] wfc::mscomctl2::MonthViewModel month_model(ControlObject& self) {
    wfc::mscomctl2::MonthViewModel model{
        month_value(self), static_cast<long>(month_sel_start(self)),
        static_cast<long>(month_sel_end(self)), month_min(self),
        month_max(self)};
    model.set_multi_select(property_flag(self, "multiselect"));
    model.set_max_sel_count(property_whole(self, "maxselcount"));
    model.set_first_day(property_whole(self, "startofweek"));
    const long months = property_or_default(self, "monthrows") *
                        property_or_default(self, "monthcolumns");
    if (const long shown = month_state(self).shown; shown != 0) {
        model.restore_view(shown, months);
    } else {
        model.set_months(months);
    }
    return model;
}

// Keeps what changing `member` did to the model: the member itself, the
// selection when it moved or `member` is one of its dates, and the months
// shown. With other months the days lose their bold (GetDayBold is asked
// again).
void month_store(ControlObject& self,
                 const wfc::mscomctl2::MonthViewModel& before,
                 const wfc::mscomctl2::MonthViewModel& after,
                 const std::string& member) {
    if (member == "mindate" || member == "maxdate") {
        self.values[member] = month_date_value(
            member == "mindate" ? after.min_serial() : after.max_serial());
    }
    const bool selection = member == "value" || member == "selstart" ||
                           member == "selend" || member == "day" ||
                           member == "month" || member == "year";
    if (selection || after.value_serial() != before.value_serial() ||
        after.sel_start() != before.sel_start() ||
        after.sel_end() != before.sel_end()) {
        self.values["value"] = month_date_value(after.value_serial());
        self.values["selstart"] =
            month_date_value(static_cast<double>(after.sel_start()));
        self.values["selend"] =
            month_date_value(static_cast<double>(after.sel_end()));
    }
    auto& state = month_state(self);
    state.shown = after.shown();
    if (after.shown() != before.shown() || after.months() != before.months() ||
        after.multi_select() != before.multi_select()) {
        state.bold.clear();
    }
}

[[nodiscard]] NativeFailure month_failure(const long error) {
    return NativeFailure{static_cast<int>(error),
                         wfc::mscomctl2::month_error_text(error)};
}

// The first day of the week, 1 (Sunday) to 7.
[[nodiscard]] long month_first_day(ControlObject& self) {
    return month_model(self).first_day();
}

// The size of that many months: the measured one, or what the calendar of the
// window needs for its font when that is more.
[[nodiscard]] wfc::mscomctl2::MonthSize month_control_size(Interpreter& in,
                                                           ControlObject& self,
                                                           const long rows,
                                                           const long columns) {
    auto size = wfc::mscomctl2::month_size(
        rows, columns, property_flag(self, "showweeknumbers"),
        property_whole(self, "borderstyle") == 1);
    double width = 0.0;
    double height = 0.0;
    if (self.window != ui::kNoWindow &&
        FormSupport::runtime(in).host->month_size(self.window, rows, columns,
                                                  width, height)) {
        size.width = std::max(size.width, width);
        size.height = std::max(size.height, height);
    }
    return size;
}

// A date argument as a whole serial (a Date, or a number).
[[nodiscard]] double month_argument(const Value& value) {
    if (const auto* date = std::get_if<DateValue>(&value)) {
        return std::floor(date->serial);
    }
    return std::floor(as_double(value));
}

[[nodiscard]] bool month_truthy(const Value& value) {
    if (const auto* flag = std::get_if<bool>(&value)) {
        return *flag;
    }
    return whole_value(value).value_or(0) != 0;
}

}  // namespace

[[nodiscard]] bool monthview_get(Interpreter& in, ControlObject& self,
                                 const std::string& member,
                                 std::vector<CallArgument>& arguments,
                                 Value& result, NativeFailure& failure) {
    const double value = month_value(self);
    const auto model = month_model(self);
    const auto parts = model.parts();
    if (member == "hittest" || member == "computecontrolsize") {
        // HitTest(x, y, Date) in the units of the form gives the area
        // (MonthViewHitTestAreas) and sets Date, to 0 off the days;
        // ComputeControlSize(Rows, Columns, Width, Height) sets Width and
        // Height (twips) from the system calendar.
        const auto number = [&](const std::size_t at) {
            return at < arguments.size() ? as_double(arguments[at].value) : 0.0;
        };
        const auto give = [&](const std::size_t at, Value output) {
            if (at < arguments.size() &&
                arguments[at].byref_target != nullptr) {
                *arguments[at].byref_target = std::move(output);
            }
        };
        auto* host = self.window != ui::kNoWindow
                         ? FormSupport::runtime(in).host.get()
                         : nullptr;
        if (member == "hittest") {
            long area = 6;  // mvwNoWhere
            double date = 0.0;
            double x = number(0);
            double y = number(1);
            FormSupport::container_twips(self, x, y);
            if (host == nullptr ||
                !host->month_hit(self.window, x, y, area, date) || area < 1 ||
                area > 5) {
                date = 0.0;
            }
            give(2, month_date_value(date));
            result = Value{static_cast<Int16>(area)};
        } else {
            const auto size =
                month_control_size(in, self, static_cast<long>(number(0)),
                                   static_cast<long>(number(1)));
            give(2, Value{wfc::mscomctl2::through_himetric(size.width)});
            give(3, Value{wfc::mscomctl2::through_himetric(size.height)});
            result = Value{Empty{}};
        }
        return true;
    }
    if (member == "value") {
        result = month_date_value(value);
    } else if (member == "selstart") {
        result = month_date_value(month_sel_start(self));
    } else if (member == "selend") {
        result = month_date_value(month_sel_end(self));
    } else if (member == "mindate") {
        result = month_date_value(month_min(self));
    } else if (member == "maxdate") {
        result = month_date_value(month_max(self));
    } else if (member == "day") {
        result = Value{static_cast<Int16>(parts.day)};
    } else if (member == "month") {
        result = Value{static_cast<Integer>(parts.month)};  // MonthConstants
    } else if (member == "year") {
        result = Value{static_cast<Int16>(parts.year)};
    } else if (member == "dayofweek") {
        result = Value{static_cast<Integer>(parts.weekday)};  // DayConstants
    } else if (member == "week") {
        result = Value{static_cast<Int16>(model.week())};
    } else if (member == "visibledays") {
        const long index =
            arguments.empty()
                ? 0
                : static_cast<long>(as_double(arguments[0].value));
        long date = 0;
        if (!model.visible_day(index, date)) {
            failure = NativeFailure{380, "Invalid property value"};
            return true;
        }
        // VB6 answers these dates with the time of day of now.
        result = month_date_value(static_cast<double>(date) +
                                  wfc::mscomctl2::calendar::time_of_day());
    } else if (member == "startofweek") {
        // A form file stores the value with flag bits above the day.
        result = Value{static_cast<Integer>(model.first_day())};
    } else if (member == "daybold") {
        const double day =
            arguments.empty() ? 0.0 : month_argument(arguments[0].value);
        if (!model.is_visible(static_cast<long>(day))) {
            failure = month_failure(35773);
            return true;
        }
        result = Value{month_state(self).bold.is_bold(static_cast<long>(day))};
    } else {
        return false;
    }
    return true;
}

// Gives the control the size of the months it shows.
void month_fit(Interpreter& in, ControlObject& self) {
    const auto size =
        month_control_size(in, self, property_or_default(self, "monthrows"),
                           property_or_default(self, "monthcolumns"));
    self.values["width"] = Value{static_cast<float>(size.width)};
    self.values["height"] = Value{static_cast<float>(size.height)};
    if (self.window != ui::kNoWindow) {
        FormSupport::runtime(in).host->set_bounds(
            self.window,
            ui::Rect{number_property(self, "left"),
                     number_property(self, "top"), size.width, size.height});
        comctl_push(in, self);  // there is room for the months now
    }
}

[[nodiscard]] bool monthview_put(Interpreter& in, ControlObject& self,
                                 const std::string& member,
                                 std::vector<CallArgument>& arguments,
                                 const Value& value, NativeFailure& failure) {
    const auto invalid = [&] {
        failure = NativeFailure{380, "Invalid property value"};
        return true;
    };
    if (member == "daybold") {
        if (arguments.empty()) {
            return invalid();
        }
        const long day = static_cast<long>(month_argument(arguments[0].value));
        if (!month_model(self).is_visible(day)) {
            failure = month_failure(35773);
            return true;
        }
        month_state(self).bold.set(day, month_truthy(value));
        return true;
    }
    if (member == "value" || member == "selstart" || member == "selend" ||
        member == "mindate" || member == "maxdate") {
        Value converted = value;
        if (!coerce_row(in, self, member, converted, failure)) {
            return true;
        }
        const auto* date = std::get_if<DateValue>(&converted);
        if (date == nullptr) {
            return invalid();
        }
        const double wanted = date->serial;
        auto model = month_model(self);
        const auto before = model;
        const auto outcome = member == "mindate"   ? model.set_min(wanted)
                             : member == "maxdate" ? model.set_max(wanted)
                             : member == "value"   ? model.set_value(wanted)
                             : member == "selstart"
                                 ? model.set_sel_start(wanted)
                                 : model.set_sel_end(wanted);
        if (!outcome.valid()) {
            failure = month_failure(outcome.error);
            return true;
        }
        month_store(self, before, model, member);
        return true;
    }
    if (member == "maxselcount") {
        Value converted = value;
        if (!coerce_row(in, self, member, converted, failure)) {
            return true;
        }
        if (const long refused = month_model(self).max_sel_count_error(
                static_cast<long>(as_double(converted)));
            refused != 0) {
            failure = month_failure(refused);
            return true;
        }
        self.values[member] = std::move(converted);
        return true;
    }
    if (member == "multiselect") {
        Value converted = value;
        if (!coerce_row(in, self, member, converted, failure)) {
            return true;
        }
        auto model = month_model(self);
        const auto before = model;
        model.set_multi_select(month_truthy(converted));
        self.values[member] = std::move(converted);
        month_store(self, before, model, member);
        return true;
    }
    if (member == "monthrows" || member == "monthcolumns" ||
        member == "showweeknumbers" || member == "borderstyle") {
        Value converted = value;
        if (!coerce_row(in, self, member, converted, failure)) {
            return true;
        }
        if (member.rfind("month", 0) == 0 &&
            as_double(converted) * number_property(self, member == "monthrows"
                                                             ? "monthcolumns"
                                                             : "monthrows") >
                12.0) {
            failure = NativeFailure{
                35777,
                "A value was specified for MonthRows or MonthColumns that "
                "would cause the total number of months (i.e. MonthRows * "
                "MonthCols) to be greater than 12."};
            return true;
        }
        auto model = month_model(self);
        const auto before = model;
        self.values[member] = std::move(converted);
        model.set_months(property_or_default(self, "monthrows") *
                         property_or_default(self, "monthcolumns"));
        month_store(self, before, model, member);
        comctl_push(in, self);  // the window has its week numbers
        month_fit(in, self);
        return true;
    }
    if (member == "week" || member == "dayofweek") {
        // Moves Value to that week of its year, or to that day of its week.
        Value converted = value;
        if (!coerce_row(in, self, member, converted, failure)) {
            return true;
        }
        const long number = static_cast<long>(as_double(converted));
        auto model = month_model(self);
        const auto before = model;
        const auto outcome = member == "week" ? model.set_week(number)
                                              : model.set_weekday(number);
        if (!outcome.valid()) {
            failure = month_failure(outcome.error);
            return true;
        }
        month_store(self, before, model, member);
        return true;
    }
    if (member == "day" || member == "month" || member == "year") {
        Value converted = value;
        if (!coerce_row(in, self, member, converted, failure)) {
            return true;
        }
        const long number = static_cast<long>(as_double(converted));
        auto model = month_model(self);
        const auto before = model;
        const auto outcome = model.set_part(
            member == "year"    ? wfc::mscomctl2::MonthViewModel::Part::Year
            : member == "month" ? wfc::mscomctl2::MonthViewModel::Part::Month
                                : wfc::mscomctl2::MonthViewModel::Part::Day,
            number);
        if (!outcome.valid()) {
            failure = month_failure(outcome.error);
            return true;
        }
        month_store(self, before, model, member);
        return true;
    }
    return false;
}

namespace {

// The user selected other dates: the control has them when SelChange runs. Its
// Cancel gives the old ones back after the DateClick that follows, so only for
// a click, and only without MultiSelect (measured).
[[nodiscard]] bool month_select(
    Interpreter& in, ControlObject& self,
    const wfc::mscomctl2::MonthViewModel& before,
    wfc::mscomctl2::MonthViewModel model,
    const wfc::mscomctl2::MonthViewModel::Selection& selection,
    const bool click) {
    model.apply(selection);
    month_store(self, before, model, "value");
    auto& cancelled = month_state(self).cancelled;
    cancelled.reset();
    std::vector<Value> arguments{
        month_date_value(static_cast<double>(selection.start)),
        month_date_value(static_cast<double>(selection.end)), Value{false}};
    const auto form = self.form.lock();
    if (form != nullptr &&
        !FormSupport::raise(in, *form, self.name, self.index, "selchange",
                            arguments, FormSupport::offset_of(in))) {
        return false;
    }
    if (click && !before.multi_select() && month_truthy(arguments[2])) {
        cancelled = before;
    }
    return true;
}

// DateClick, and the end of a cancelled selection.
[[nodiscard]] bool month_click(Interpreter& in, ControlObject& self,
                               const double date) {
    if (!raise_event(in, self, "DateClick", {month_date_value(date)})) {
        return false;
    }
    auto& cancelled = month_state(self).cancelled;
    if (cancelled.has_value()) {
        const auto old = *cancelled;
        cancelled.reset();
        month_store(self, month_model(self), old, "value");
        answer_host(in, self);
        return true;
    }
    // The clicked date has no time, also where it was selected before.
    const auto before = month_model(self);
    if (!before.multi_select() && static_cast<double>(before.value()) == date &&
        before.value_serial() != date) {
        auto model = before;
        static_cast<void>(model.set_value(date));
        month_store(self, before, model, "value");
    }
    return true;
}

// The user selects `start` to `end` (one date unless MultiSelect) with one
// click or drag.
[[nodiscard]] bool month_user_select(Interpreter& in, ControlObject& self,
                                     const double start, const double end,
                                     const bool double_click) {
    const auto model = month_model(self);
    const auto selection =
        model.select(static_cast<long>(start), static_cast<long>(end));
    if (!selection.accepted) {
        return true;
    }
    if (selection.changed &&
        !month_select(in, self, model, model, selection, true)) {
        return false;
    }
    const auto first = static_cast<double>(selection.start);
    return month_click(in, self, first) &&
           (!double_click ||
            raise_event(in, self, "DateDblClick", {month_date_value(first)}));
}

// The calendar shows `count` days from `start`: GetDayBold(StartDate, Count,
// State()) runs with State a Boolean array (0 to Count - 1) and the days it
// sets are bold from then on.
[[nodiscard]] bool month_get_day_bold(Interpreter& in, ControlObject& self,
                                      const double start, const long count) {
    if (count < 1 || count > 400) {
        return true;
    }
    ArrayValue state;
    state.lower_bound = 0;
    state.elements.assign(static_cast<std::size_t>(count), Value{false});
    state.element_type_index = Value{false}.index();
    std::vector<Value> arguments{month_date_value(start),
                                 Value{static_cast<Int16>(count)},
                                 Value{std::move(state)}};
    const auto form = self.form.lock();
    if (form == nullptr ||
        !FormSupport::raise(in, *form, self.name, self.index, "getdaybold",
                            arguments, FormSupport::offset_of(in))) {
        return false;
    }
    const auto* result = std::get_if<ArrayValue>(&arguments[2]);
    if (result == nullptr) {
        return true;
    }
    auto& bold = month_state(self).bold;
    const wfc::mscomctl2::DayBold before = bold;
    for (long at = 0; at < count; ++at) {
        const long day = static_cast<long>(start) + at;
        if (static_cast<std::size_t>(at) < result->elements.size() &&
            month_truthy(result->elements[static_cast<std::size_t>(at)])) {
            bold.set(day, true);
        }
    }
    if (bold != before) {
        // The request came from the host, which still has the old days.
        answer_host(in, self);
    }
    return true;
}

}  // namespace

// Scripted input: `click|dblclick yyyy-mm-dd`, `select yyyy-mm-dd yyyy-mm-dd`,
// `scroll yyyy-mm-01`, `getdaybold yyyy-mm-dd count`. The window tells the
// parts of a click: `selchange start end [click]`, `dateclick start`,
// `datedblclick start`, and `scroll`.
[[nodiscard]] bool monthview_input(Interpreter& in, ControlObject& self,
                                   const std::string& action,
                                   const std::string& rest) {
    std::istringstream words(rest);
    std::string first;
    std::string second;
    words >> first >> second;
    double start = 0;
    double end = 0;
    if (!month_parse(first, start)) {
        return true;
    }
    if (action == "getdaybold") {
        return month_get_day_bold(
            in, self, start, second.empty() ? 0 : std::atol(second.c_str()));
    }
    if (action == "selchange") {
        std::string how;
        words >> how;
        if (!month_parse(second, end)) {
            return true;
        }
        const auto model = month_model(self);
        const auto selection =
            model.select(static_cast<long>(start), static_cast<long>(end));
        return !selection.accepted ||
               month_select(in, self, model, model, selection, how == "click");
    }
    if (action == "dateclick") {
        return month_click(in, self, start);
    }
    if (action == "datedblclick") {
        return raise_event(in, self, "DateDblClick", {month_date_value(start)});
    }
    if (action == "scroll") {
        // To the month of this date: Value follows.
        const auto before = month_model(self);
        auto model = before;
        const auto selection = model.scroll(
            wfc::mscomctl2::MonthViewModel::month_of(static_cast<long>(start)));
        if (selection.changed) {
            if (!month_select(in, self, before, model, selection, false)) {
                return false;
            }
        } else {
            month_store(self, before, model, action);
        }
        answer_host(in, self);
        return true;
    }
    if (action == "click" || action == "dblclick") {
        return month_user_select(in, self, start, start, action == "dblclick");
    }
    if (action == "select" && month_parse(second, end)) {
        return month_user_select(in, self, start, end, false);
    }
    return true;
}

// What the host draws: the dates, the range and how the calendar is shown.
// The colours of a calendar set in the form or by code: the property names of
// the control with the MCSC_* index of each (background 0, text 1, title
// background 2, title text 3, month background 4, trailing text 5).
void calendar_colors(ControlObject& self,
                     std::initializer_list<std::pair<const char*, int>> names,
                     ui::CommonSnapshot& snapshot) {
    for (const auto& [name, index] : names) {
        const auto found = self.values.find(name);
        if (found != self.values.end() &&
            !std::holds_alternative<std::string>(found->second)) {
            snapshot.calendar_colors.emplace_back(
                index, static_cast<long>(as_double(found->second)));
        } else if (const auto fallback = comctl_default(self.class_key, name)) {
            // Not set: VB6's own colours (system colours), not the theme's.
            snapshot.calendar_colors.emplace_back(
                index, static_cast<long>(as_double(*fallback)));
        }
    }
}

void monthview_snapshot(ControlObject& self, ui::CommonSnapshot& snapshot) {
    const auto model = month_model(self);
    month_state(self).shown = model.shown();
    snapshot.date_value = month_value(self);
    snapshot.date_first = static_cast<double>(
        wfc::mscomctl2::MonthViewModel::first_of(model.shown()));
    snapshot.date_shown = static_cast<double>(model.first_visible());
    snapshot.days_shown = model.visible_count();
    snapshot.months = model.months();
    snapshot.scroll_rate = property_or_default(self, "scrollrate");
    snapshot.date_start = month_sel_start(self);
    snapshot.date_end = month_sel_end(self);
    snapshot.date_min = month_min(self);
    snapshot.date_max = month_max(self);
    snapshot.show_today = property_or_default(self, "showtoday") != 0;
    snapshot.sunken = property_or_default(self, "appearance") == 1;
    snapshot.border = property_or_default(self, "borderstyle") == 1;
    snapshot.week_numbers = property_flag(self, "showweeknumbers");
    snapshot.multi_select = property_flag(self, "multiselect");
    snapshot.first_day = month_first_day(self);
    snapshot.max_select = property_or_default(self, "maxselcount");
    calendar_colors(self,
                    {{"backcolor", 0},
                     {"forecolor", 1},
                     {"titlebackcolor", 2},
                     {"titleforecolor", 3},
                     {"monthbackcolor", 4},
                     {"trailingforecolor", 5}},
                    snapshot);
    for (const long day : month_state(self).bold.days()) {
        snapshot.bold_days.push_back(static_cast<double>(day));
    }
}

// ----- DTPicker
// ------------------------------------------------------------------
//
// A date and time picker. Value is a Date (a Null Variant while CheckBox is
// True and the box is cleared); Format (0 long date, 1 short date, 2 time, 3
// CustomFormat) says how it is shown; UpDown replaces the drop-down calendar
// with spin arrows. Day, Month, Year, Hour, Minute, Second and DayOfWeek are
// the parts of Value (Null when it is Null). MinDate and MaxDate keep it in
// range (380 outside). Change is raised when Value changes, by code or by the
// user; DropDown and CloseUp bracket the calendar. In scripts: `ui <control>
// value yyyy-mm-dd[ hh:mm:ss]`, `ui <control> check on|off`, `ui <control>
// dropdown` and `ui <control> closeup`. The behaviour follows the documented
// control; there is no reference probe.

namespace {

// Now, as a date serial with the time of day.
[[nodiscard]] double picker_now() {
    return wfc::mscomctl2::calendar::now();
}

// The date of a form file (CurrentDate, with the time as the fraction), or now.
[[nodiscard]] double picker_design_date(ControlObject& self) {
    const auto found = self.values.find("currentdate");
    if (found != self.values.end() &&
        !std::holds_alternative<std::string>(found->second)) {
        return as_double(found->second);
    }
    return picker_now();
}

[[nodiscard]] bool picker_is_null(ControlObject& self) {
    const auto found = self.values.find("value");
    return found != self.values.end() &&
           std::holds_alternative<Null>(found->second);
}

[[nodiscard]] double picker_value(ControlObject& self) {
    const auto found = self.values.find("value");
    if (found != self.values.end()) {
        if (const auto* date = std::get_if<DateValue>(&found->second)) {
            return date->serial;
        }
    }
    return picker_design_date(self);
}

// The Format property: a form file keeps flag bits above the number.
[[nodiscard]] long picker_format(ControlObject& self) {
    const long format = property_whole(self, "format") & 0xFFFF;
    return format >= 0 && format <= 3 ? format : 0;
}

// The properties of the control as the library's model of its behaviour
// (wfc/mscomctl2/dtpicker.hpp).
[[nodiscard]] wfc::mscomctl2::DateTimePickerModel picker_model(
    ControlObject& self) {
    wfc::mscomctl2::DateTimePickerModel::State state;
    state.initial = picker_design_date(self);
    state.value = picker_value(self);
    state.null = picker_is_null(self);
    state.min =
        static_cast<long>(month_date_of(self, "mindate", month_first_date()));
    state.max =
        static_cast<long>(month_date_of(self, "maxdate", month_last_date()));
    state.checkbox = property_flag(self, "checkbox");
    const auto last = self.values.find("lastvalue");
    if (last != self.values.end()) {
        if (const auto* date = std::get_if<DateValue>(&last->second)) {
            state.has_last = true;
            state.last = date->serial;
        }
    }
    return wfc::mscomctl2::DateTimePickerModel{state};
}

// Keeps what changing `member` did to the model.
void picker_store(ControlObject& self,
                  const wfc::mscomctl2::DateTimePickerModel& before,
                  const wfc::mscomctl2::DateTimePickerModel& after,
                  const std::string& member) {
    if (member == "mindate" || member == "maxdate") {
        self.values[member] = month_date_value(static_cast<double>(
            member == "mindate" ? after.min() : after.max()));
        if (after.is_null() || after.value() == before.value()) {
            return;  // the value stays as it is
        }
    }
    self.values["value"] =
        after.is_null() ? Value{Null{}} : month_date_value(after.value());
    if (after.state().has_last) {
        self.values["lastvalue"] = month_date_value(after.state().last);
    }
}

}  // namespace

[[nodiscard]] bool dtpicker_get(Interpreter& in, ControlObject& self,
                                const std::string& member, Value& result) {
    static_cast<void>(in);
    if (member == "value") {
        result = picker_is_null(self) ? Value{Null{}}
                                      : month_date_value(picker_value(self));
        return true;
    }
    if (member == "format") {
        result = Value{static_cast<Integer>(picker_format(self))};
        return true;
    }
    if (member == "mindate" || member == "maxdate") {
        result = month_date_value(
            member == "mindate"
                ? month_date_of(self, "mindate", month_first_date())
                : month_date_of(self, "maxdate", month_last_date()));
        return true;
    }
    if (member == "day" || member == "month" || member == "year" ||
        member == "hour" || member == "minute" || member == "second" ||
        member == "dayofweek") {
        if (picker_is_null(self)) {
            result = Value{Null{}};
            return true;
        }
        const auto parts = picker_model(self).parts();
        const long number = member == "day"      ? parts.day
                            : member == "month"  ? parts.month
                            : member == "year"   ? parts.year
                            : member == "hour"   ? parts.hour
                            : member == "minute" ? parts.minute
                            : member == "second" ? parts.second
                                                 : parts.weekday;
        result = Value{static_cast<Int16>(number)};
        return true;
    }
    return false;
}

[[nodiscard]] bool dtpicker_put(Interpreter& in, ControlObject& self,
                                const std::string& member, const Value& value,
                                NativeFailure& failure) {
    const auto invalid = [&] {
        failure = NativeFailure{380, "Invalid property value"};
        return true;
    };
    if (member == "value") {
        auto model = picker_model(self);
        const auto before = model;
        if (std::holds_alternative<Null>(value)) {
            const auto outcome = model.set_null();
            if (!outcome.valid) {
                return invalid();
            }
            picker_store(self, before, model, member);
            return true;  // only the user's changes raise Change
        }
        Value converted = value;
        if (!coerce_property(in, converted, "Date", failure)) {
            return true;
        }
        const auto* date = std::get_if<DateValue>(&converted);
        if (date == nullptr) {
            return invalid();
        }
        const auto outcome = model.set_value(date->serial);
        if (!outcome.valid) {
            return invalid();
        }
        picker_store(self, before, model, member);
        return true;
    }
    if (member == "mindate" || member == "maxdate") {
        Value converted = value;
        if (!coerce_property(in, converted, "Date", failure)) {
            return true;
        }
        const auto* date = std::get_if<DateValue>(&converted);
        if (date == nullptr) {
            return invalid();
        }
        auto model = picker_model(self);
        const auto before = model;
        const long wanted = static_cast<long>(std::floor(date->serial));
        const auto outcome =
            member == "mindate" ? model.set_min(wanted) : model.set_max(wanted);
        if (!outcome.valid) {
            return invalid();
        }
        picker_store(self, before, model, member);
        return true;
    }
    if (member == "day" || member == "month" || member == "year" ||
        member == "hour" || member == "minute" || member == "second") {
        if (picker_is_null(self)) {
            return invalid();
        }
        Value converted = value;
        if (!coerce_property(in, converted, "Long", failure)) {
            return true;
        }
        using Part = wfc::mscomctl2::DateTimePickerModel::Part;
        auto model = picker_model(self);
        const auto before = model;
        const auto outcome =
            model.set_part(member == "year"     ? Part::Year
                           : member == "month"  ? Part::Month
                           : member == "day"    ? Part::Day
                           : member == "hour"   ? Part::Hour
                           : member == "minute" ? Part::Minute
                                                : Part::Second,
                           static_cast<long>(as_double(converted)));
        if (!outcome.valid) {
            return invalid();
        }
        picker_store(self, before, model, member);
        return true;
    }
    return false;
}

namespace {

// What the program's callback events gave for each callback field: the text
// (Format) and the width (FormatSize).
struct PickerState final : OcxState {
    std::map<std::string, std::pair<std::string, long>> fields;
};

[[nodiscard]] PickerState& picker_state(ControlObject& self) {
    auto& slot = state_of(self).ocx;
    if (slot == nullptr) {
        slot = std::make_shared<PickerState>();
    }
    return static_cast<PickerState&>(*slot);
}

// Format(CallbackField, FormattedString), FormatSize(CallbackField, Size) and
// CallbackKeyDown(KeyCode, Shift, CallbackField, CallbackDate): the program
// answers through the By-Ref arguments.
[[nodiscard]] bool picker_callback(Interpreter& in, ControlObject& self,
                                   const std::string& event,
                                   std::vector<Value>& arguments) {
    const auto form = self.form.lock();
    return form == nullptr ||
           FormSupport::raise(in, *form, self.name, self.index, event,
                              arguments, FormSupport::offset_of(in));
}

}  // namespace

// Scripted input: the user picks a value, ticks the box, opens the calendar.
// The host also sends `format <field> <date> <time>`, `formatsize <field>` and
// `keydown <field> <key> <shift> <date> <time>` for the callback fields.
[[nodiscard]] bool dtpicker_input(Interpreter& in, ControlObject& self,
                                  const std::string& action,
                                  const std::string& rest) {
    std::istringstream words(rest);
    std::string first;
    std::string second;
    words >> first >> second;
    if (action == "dropdown") {
        return raise_event(in, self, "DropDown", {});
    }
    if (action == "format") {
        std::vector<Value> arguments{Value{first}, Value{std::string{}}};
        if (!picker_callback(in, self, "format", arguments)) {
            return false;
        }
        auto& slot = picker_state(self).fields[first];
        const std::string text = FormSupport::text_of(arguments[1]);
        if (text != slot.first) {
            slot.first = text;
            answer_host(in, self);
        }
        return true;
    }
    if (action == "formatsize") {
        std::vector<Value> arguments{Value{first},
                                     Value{static_cast<Int16>(0)}};
        if (!picker_callback(in, self, "formatsize", arguments)) {
            return false;
        }
        auto& slot = picker_state(self).fields[first];
        const long size = static_cast<long>(as_double(arguments[1]));
        if (size != slot.second) {
            slot.second = size;
            answer_host(in, self);
        }
        return true;
    }
    if (action == "keydown") {
        std::string key;
        std::string shift;
        std::string time;
        words.clear();
        words.str(rest);
        words >> first >> key >> shift >> second >> time;
        double serial = 0;
        if (!wfc::mscomctl2::calendar::parse_datetime(second, time, serial)) {
            return true;
        }
        std::vector<Value> arguments{
            Value{static_cast<Int16>(std::atol(key.c_str()))},
            Value{static_cast<Int16>(std::atol(shift.c_str()))}, Value{first},
            month_date_value(serial)};
        if (!picker_callback(in, self, "callbackkeydown", arguments)) {
            return false;
        }
        const auto* date = std::get_if<DateValue>(&arguments[3]);
        auto model = picker_model(self);
        const auto before = model;
        if (date != nullptr && date->serial != serial &&
            model.set_value(date->serial).valid) {
            picker_store(self, before, model, "value");
            answer_host(in, self);
            return raise_event(in, self, "Change", {});
        }
        return true;
    }
    if (action == "closeup") {
        return raise_event(in, self, "CloseUp", {});
    }
    if (action == "check") {
        const bool on = first == "on" || first == "1" || first == "true";
        auto model = picker_model(self);
        const auto before = model;
        if (!model.check(on).valid) {
            return true;
        }
        picker_store(self, before, model, "value");
        return raise_event(in, self, "Change", {});
    }
    if (action == "value") {
        double serial = 0;
        if (!wfc::mscomctl2::calendar::parse_datetime(first, second, serial)) {
            return true;
        }
        auto model = picker_model(self);
        const auto before = model;
        const auto outcome = model.set_value(serial);
        if (!outcome.valid) {
            return true;
        }
        picker_store(self, before, model, "value");
        return !outcome.changed || raise_event(in, self, "Change", {});
    }
    return true;
}

// What the host draws.
void dtpicker_snapshot(ControlObject& self, ui::CommonSnapshot& snapshot) {
    calendar_colors(self,
                    {{"calendarforecolor", 1},
                     {"calendartitlebackcolor", 2},
                     {"calendartitleforecolor", 3},
                     {"calendarbackcolor", 4},
                     {"calendartrailingforecolor", 5}},
                    snapshot);
    snapshot.date_value = picker_is_null(self) ? 0.0 : picker_value(self);
    snapshot.date_min = month_date_of(self, "mindate", month_first_date());
    snapshot.date_max = month_date_of(self, "maxdate", month_last_date());
    snapshot.style = picker_format(self);
    snapshot.text = property_text(self, "customformat");
    snapshot.checkboxes = property_flag(self, "checkbox");
    snapshot.select_range = picker_is_null(self);  // the box is cleared
    for (const auto& [field, answer] : picker_state(self).fields) {
        ui::CommonItem item;
        item.text = field;
        item.key = answer.first;
        item.width = answer.second;
        snapshot.items.push_back(item);
    }
}

// ----- Animation
// -----------------------------------------------------------------
//
// Plays a silent AVI clip. Open(file) loads it and with AutoPlay starts it at
// once. Play(RepeatCount, StartFrame, EndFrame) starts it (RepeatCount -1, the
// default, repeats for ever; frames count from 0 and EndFrame -1 is the last),
// Stop halts it and Close unloads the file. Click and DblClick are the
// ordinary mouse events. Measured with VB6: evidence/reference/
// control-probe-10 of WFC.

namespace {

constexpr Integer kVideoNotOpened = 35752;  // cc2ErrorOpeningVideo
constexpr Integer kNoVideo = 35755;         // cc2VideoNotOpen
constexpr Integer kStopWithAutoPlay = 35759;

[[nodiscard]] NativeFailure animation_failure(const Integer number) {
    switch (number) {
        case 13:
            return {13, "Type mismatch"};
        case 52:
            return {52, "Bad file name or number"};
        case 53:
            return {53, "File not found"};
        case 380:
            return {380, "Invalid property value"};
        case kVideoNotOpened:
            return {kVideoNotOpened, "Unable to open AVI file"};
        case kNoVideo:
            return {kNoVideo, "Must open AVI file first"};
        default:
            return {kStopWithAutoPlay,
                    "Stop method does not effect AutoPlay property"};
    }
}

// 0 when `path` is an AVI file with pictures the control can show (plain or
// run-length encoded ones), else the error to raise.
[[nodiscard]] Integer animation_check(const std::string& path) {
    if (path.empty()) {
        return 52;
    }
    std::ifstream file(path, std::ios::binary);
    if (!file.good()) {
        return 53;
    }
    // The headers stand before the frames, which the list "movi" starts.
    std::string head(std::size_t{1} << 16U, '\0');
    file.read(head.data(), static_cast<std::streamsize>(head.size()));
    head.resize(static_cast<std::size_t>(file.gcount()));
    if (head.size() < 12 || head.rfind("RIFF", 0) != 0 || head.compare(8, 4, "AVI ") != 0 ||
        head.find("movi") == std::string::npos) {
        return kVideoNotOpened;
    }
    // The format of the pictures follows the header of their stream: the
    // compression is the fifth number of the BITMAPINFOHEADER.
    const std::size_t stream = head.find("vids");
    const std::size_t format = stream == std::string::npos
                                   ? std::string::npos
                                   : head.find("strf", stream);
    if (format == std::string::npos || format + 28 > head.size()) {
        return kVideoNotOpened;
    }
    const std::string compression = head.substr(format + 24, 4);
    return compression == std::string(4, '\0') ||
                   compression == std::string("\1\0\0\0", 4) ||
                   compression == "RLE " || compression == "mrle"
               ? 0
               : kVideoNotOpened;
}

// False when the control refused to open the file.
bool animation_host(Interpreter& in, ControlObject& self,
                    const std::string& action, const std::string& path,
                    const long repeat, const long first, const long last) {
    return self.window == ui::kNoWindow ||
           FormSupport::runtime(in).host->animate(self.window, action, path,
                                                  repeat, first, last);
}

void animation_unload(Interpreter& in, ControlObject& self) {
    self.values["_playing"] = Value{false};
    if (self.values.erase("_file") != 0) {
        animation_host(in, self, "close", "", 0, 0, 0);
    }
}

void animation_start(Interpreter& in, ControlObject& self, const long repeat,
                     const long first, const long last) {
    self.values["_playing"] = Value{true};
    animation_host(in, self, "play", "", repeat, first, last);
}

// An argument of Play as a whole number that is not below `least`.
[[nodiscard]] bool animation_number(Interpreter& in,
                                    const std::vector<CallArgument>& arguments,
                                    const std::size_t at, const long least,
                                    long& number, NativeFailure& failure) {
    if (at >= arguments.size() || arguments[at].omitted) {
        return true;
    }
    Value converted = arguments[at].value;
    if (std::holds_alternative<Null>(converted)) {
        failure = animation_failure(13);
        return false;
    }
    if (std::holds_alternative<Empty>(converted)) {
        converted = Value{Integer{0}};  // an Empty variant is not left out
    }
    if (!coerce_property(in, converted, "Long", failure)) {
        return false;
    }
    number = static_cast<long>(as_double(converted));
    if (number < least) {
        failure = animation_failure(380);
        return false;
    }
    return true;
}

void animation_open(Interpreter& in, ControlObject& self,
                    const std::string& path, NativeFailure& failure) {
    // The clip it had is gone even when the new one does not open.
    animation_unload(in, self);
    if (const Integer problem = animation_check(path); problem != 0) {
        failure = animation_failure(problem);
        return;
    }
    if (!animation_host(in, self, "open", path, 0, 0, 0)) {
        failure = animation_failure(kVideoNotOpened);
        return;
    }
    self.values["_file"] = Value{path};
    if (property_flag(self, "autoplay")) {
        animation_start(in, self, -1, 0, -1);
    }
}

}  // namespace

// The methods of the control (called like read members).
[[nodiscard]] bool animation_get(Interpreter& in, ControlObject& self,
                                 const std::string& member,
                                 std::vector<CallArgument>& arguments,
                                 Value& result, NativeFailure& failure) {
    if (member != "open" && member != "play" && member != "stop" &&
        member != "close") {
        return false;
    }
    result = Value{Empty{}};
    const bool loaded = self.values.contains("_file");
    if (member == "open") {
        animation_open(in, self,
                       arguments.empty()
                           ? std::string{}
                           : FormSupport::text_of(arguments[0].value),
                       failure);
    } else if (member == "close") {
        animation_unload(in, self);
    } else if (member == "play") {
        if (!loaded) {
            failure = animation_failure(kNoVideo);
            return true;
        }
        long repeat = -1;
        long first = 0;
        long last = -1;
        if (animation_number(in, arguments, 0, -1, repeat, failure) &&
            animation_number(in, arguments, 1, 0, first, failure) &&
            animation_number(in, arguments, 2, -1, last, failure)) {
            animation_start(in, self, repeat, first, last);
        }
    } else if (loaded) {
        if (property_flag(self, "autoplay")) {
            failure = animation_failure(kStopWithAutoPlay);
            return true;
        }
        self.values["_playing"] = Value{false};
        animation_host(in, self, "stop", "", 0, 0, 0);
    }
    return true;
}

// Another value of AutoPlay starts the clip from its first frame or goes back
// to that frame. False: the ordinary Property Let still stores the value.
[[nodiscard]] bool animation_put(Interpreter& in, ControlObject& self,
                                 const std::string& member, const Value& value,
                                 NativeFailure& failure) {
    if (member != "autoplay") {
        return false;
    }
    Value converted = value;
    if (!coerce_property(in, converted, "Boolean", failure)) {
        return true;
    }
    const bool play = std::get<bool>(converted);
    if (play != property_flag(self, "autoplay") &&
        self.values.contains("_file")) {
        if (play) {
            animation_start(in, self, -1, 0, -1);
        } else {
            self.values["_playing"] = Value{false};
            animation_host(in, self, "play", "", 1, 0, 0);
        }
    }
    return false;
}
