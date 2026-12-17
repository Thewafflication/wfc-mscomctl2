// The behaviour of the MonthView control, apart from any window: the dates, the
// selection, the range and the days the calendar shows. Header only, with no
// dependency on the WFC evaluator or on Windows; the evaluator, the COM objects
// of the library and the tests all use it. Internal to the WFC libraries.
//
// Dates are whole date serials (days since 1899-12-30, as Visual Basic counts
// them). The behaviour was measured from the Microsoft control (WFC's
// control-probe-6 and control-probe-9).

#ifndef WFC_MSCOMCTL2_MONTHVIEW_HPP
#define WFC_MSCOMCTL2_MONTHVIEW_HPP

#include <wfc/mscomctl2/calendar.hpp>

#include <algorithm>
#include <cmath>
#include <set>
#include <utility>

namespace wfc::mscomctl2 {

// ----- The days shown in bold ------------------------------------------------

class DayBold final {
public:
    [[nodiscard]] bool is_bold(const long date) const {
        return days_.contains(date);
    }

    void set(const long date, const bool bold) {
        if (bold) {
            days_.insert(date);
        } else {
            days_.erase(date);
        }
    }

    void clear() { days_.clear(); }

    [[nodiscard]] const std::set<long>& days() const { return days_; }

    bool operator==(const DayBold& other) const = default;

private:
    std::set<long> days_;
};

// MinDate of a new control (measured; that of a DTPicker is 1601-01-01).
inline constexpr long kMonthViewFirst = -53688;  // 1753-01-01

// ----- The size
// ----------------------------------------------------------------

// The size of `rows` by `columns` months in twips (MS Sans Serif 8.25 at 96
// dots per inch, measured from MSCOMCT2.OCX).
struct MonthSize {
    double width{0.0};
    double height{0.0};
};

[[nodiscard]] inline MonthSize month_size(const long rows, const long columns,
                                          const bool week_numbers,
                                          const bool border) {
    const auto across = static_cast<double>(std::max(1L, columns));
    const auto down = static_cast<double>(std::max(1L, rows));
    const double month =
        2730.0 + (week_numbers ? 375.0 : 0.0) + (border ? 30.0 : 0.0);
    return {across * month - 30.0, down * 2145.0 + 225.0};
}

// Twips as ComputeControlSize gives them, by way of hundredths of a millimetre
// (with its rounding, measured: 9285 is 9285.166).
[[nodiscard]] inline float through_himetric(const double twips) {
    const auto himetric =
        static_cast<float>(std::floor(twips * 2540.0 / 1440.0 + 0.5));
    return himetric * static_cast<float>(1440.0 / 2540.0);
}

// ----- The model
// ---------------------------------------------------------------

class MonthViewModel final {
public:
    enum class Part { Day, Month, Year };

    // The error Visual Basic 6 raises (measured, WFC's control-probe-9), and
    // nothing changed; 0 when the value was taken.
    struct Outcome {
        long error = 0;
        [[nodiscard]] bool valid() const { return error == 0; }
    };

    // What the user's selection does (see select() and scroll()).
    struct Selection {
        bool accepted = false;  // inside the range and not too long
        bool changed = false;   // differs from the selection now
        long start = 0;
        long end = 0;
    };

    // A new control selects `value` (today unless the form says otherwise).
    // Value keeps its time of day; the selection is in whole days.
    explicit MonthViewModel(const double value)
        : MonthViewModel(value, day_of(value), day_of(value), kMonthViewFirst,
                         static_cast<double>(calendar::last_date())) {}

    // A control that holds these already (the caller keeps them in order).
    MonthViewModel(const double value, const long start, const long end,
                   const double minimum, const double maximum)
        : value_(value),
          start_(start),
          end_(end),
          min_(minimum),
          max_(maximum),
          shown_(month_of(day_of(value))) {}

    [[nodiscard]] long value() const { return day_of(value_); }
    [[nodiscard]] double value_serial() const { return value_; }
    [[nodiscard]] long sel_start() const { return start_; }
    [[nodiscard]] long sel_end() const { return end_; }
    [[nodiscard]] long min() const { return day_of(min_); }
    [[nodiscard]] long max() const { return day_of(max_); }
    [[nodiscard]] double min_serial() const { return min_; }
    [[nodiscard]] double max_serial() const { return max_; }
    [[nodiscard]] bool multi_select() const { return multi_; }
    [[nodiscard]] long max_sel_count() const { return most_; }
    [[nodiscard]] long first_day() const { return first_day_; }

    // Without MultiSelect the first day of the selection stays selected.
    void set_multi_select(const bool multi) {
        multi_ = multi;
        if (!multi && end_ != start_) {
            end_ = start_;
            show(start_, start_);
        }
    }

    // MaxSelCount = wanted by a program: 0, or the error Visual Basic 6 raises.
    [[nodiscard]] long max_sel_count_error(const long wanted) const {
        if (wanted < 1) {
            return 380;
        }
        if (!multi_) {
            return 35784;  // only with MultiSelect
        }
        return end_ - start_ + 1 > wanted ? 35770 : 0;
    }
    void set_max_sel_count(const long most) { most_ = std::max(1L, most); }

    // The first day of the week, 1 (Sunday) to 7; anything else is Sunday. A
    // form file stores the value with flag bits above the day.
    void set_first_day(const long day) {
        const long low = day & 0xFFFF;
        first_day_ = low >= 1 && low <= 7 ? low : 1;
    }

    [[nodiscard]] calendar::Parts parts() const {
        return calendar::parts(value());
    }

    [[nodiscard]] long week() const {
        return calendar::week_of_year(value(), first_day_);
    }

    // ----- The months shown

    // A month as a number: the months since January of year 0.
    [[nodiscard]] static long month_of(const long date) {
        const calendar::Parts of = calendar::parts(date);
        return of.year * 12 + of.month - 1;
    }
    [[nodiscard]] static long first_of(const long month) {
        return calendar::serial(month / 12, month % 12 + 1, 1);
    }

    [[nodiscard]] long shown() const { return shown_; }
    [[nodiscard]] long months() const { return months_; }

    // The view of a control that shows `months` months from `shown`.
    void restore_view(const long shown, const long months) {
        shown_ = shown;
        months_ = std::max(1L, months);
        if (month_of(end_) < shown_ ||
            month_of(start_) > shown_ + months_ - 1) {
            show(value(), value());
        }
    }

    // MonthRows times MonthColumns. The calendar starts with January when that
    // brings Value into view, and else keeps its place as far as Value allows.
    void set_months(const long months) {
        if (months == months_) {
            return;
        }
        months_ = std::max(1L, months);
        if (months_ >= parts().month) {
            shown_ = parts().year * 12;
        }
        show(value(), value());
    }

    // The first day shown. There is always one of the month before: a month
    // that starts with the first day of the week has a whole week above it.
    [[nodiscard]] long first_visible() const { return first_visible(shown_); }

    // Six weeks of the last month. After another month it starts with its
    // first week, also when that is a whole one.
    [[nodiscard]] long last_visible() const {
        if (months_ == 1) {
            return first_visible() + 41;
        }
        const long first = first_of(shown_ + months_ - 1);
        return first - days_before(first) + 41;
    }

    [[nodiscard]] long visible_count() const {
        return last_visible() - first_visible() + 1;
    }

    [[nodiscard]] bool is_visible(const long date) const {
        return date >= first_visible() && date <= last_visible();
    }

    // VisibleDays(index), from 1; false outside.
    [[nodiscard]] bool visible_day(const long index, long& date) const {
        const long day = first_visible() + index - 1;
        if (index < 1 || day > last_visible()) {
            return false;
        }
        date = day;
        return true;
    }

    // ----- Set by a program

    [[nodiscard]] Outcome set_value(const double date) {
        if (day_of(date) < min()) {
            return {35773};
        }
        if (day_of(date) > max()) {
            return {35778};
        }
        select_one(date);
        return {};
    }

    // SelStart and SelEnd need MultiSelect. A start after the end, and an end
    // before the start, leave that day alone selected.
    [[nodiscard]] Outcome set_sel_start(const double date) {
        const long day = day_of(date);
        if (!multi_) {
            return {35786};
        }
        if (!in_range(day) || end_ - day + 1 > most_) {
            return {35770};
        }
        value_ = date;
        start_ = day;
        end_ = std::max(end_, day);
        show(start_, end_);
        return {};
    }

    [[nodiscard]] Outcome set_sel_end(const double date) {
        const long day = day_of(date);
        if (!multi_) {
            return {35785};
        }
        if (!in_range(day) || day - start_ + 1 > most_) {
            return {35770};
        }
        if (day < start_) {
            select_one(static_cast<double>(day));
            return {};
        }
        end_ = day;
        show(start_, end_);
        return {};
    }

    // MinDate and MaxDate: the range stays ordered and Value is brought inside.
    [[nodiscard]] Outcome set_min(const double date) {
        if (day_of(date) < kMonthViewFirst) {
            return {35772};
        }
        if (day_of(date) > max()) {
            return {35775};
        }
        min_ = date;
        if (value() < min()) {
            select_one(min_);
        }
        return {};
    }

    [[nodiscard]] Outcome set_max(const double date) {
        if (day_of(date) < min()) {
            return {35774};
        }
        max_ = date;
        if (value() > max()) {
            select_one(max_);
        }
        return {};
    }

    // Day, Month or Year of Value, which keeps its time. The day must exist in
    // the month, and MultiSelect must be False.
    [[nodiscard]] Outcome set_part(const Part part, const long number) {
        const calendar::Parts of = parts();
        long year = of.year;
        long month = of.month;
        long day = of.day;
        if (part == Part::Year) {
            year = number;
        } else if (part == Part::Month) {
            month = number;
        } else {
            day = number;
        }
        if (year < calendar::parts(kMonthViewFirst).year ||
            year > calendar::kLastYear || month < 1 || month > 12 || day < 1 ||
            day > 31) {
            return {380};
        }
        if (multi_) {
            return {part == Part::Day     ? 35779
                    : part == Part::Month ? 35781
                                          : 35783};
        }
        if (day > calendar::days_in_month(year, month)) {
            return {380};
        }
        const long date = calendar::serial(year, month, day);
        if (!in_range(date)) {
            return {date < min() && part != Part::Year ? 35773 : 380};
        }
        select_one(static_cast<double>(date) + (value_ - std::floor(value_)));
        return {};
    }

    // DayOfWeek and Week move Value to that day of its week, or to that week,
    // and drop its time. (The numbers of the errors are those of the original,
    // though the text of 35782 speaks of MultiSelect.)
    [[nodiscard]] Outcome set_weekday(const long weekday) {
        if (weekday < 1 || weekday > 7) {
            return {380};
        }
        return multi_ ? Outcome{35779}
                      : move_days(weekday - parts().weekday, 380);
    }

    [[nodiscard]] Outcome set_week(const long number) {
        if (number < 1 || number > 53) {
            return {380};
        }
        return multi_ ? Outcome{35783}
                      : move_days((number - week()) * 7, 35782);
    }

    // ----- Worked by the user

    // The user selects `start` to `end` (one date without MultiSelect). Nothing
    // is changed here: the caller calls apply() and raises SelChange.
    [[nodiscard]] Selection select(long start, long end) const {
        Selection result;
        if (!in_range(start) || !in_range(end)) {
            return result;
        }
        if (!multi_) {
            end = start;
        }
        if (end < start) {
            std::swap(start, end);
        }
        if (end - start + 1 > most_) {
            return result;
        }
        result.accepted = true;
        result.changed = start != start_ || end != end_;
        result.start = start;
        result.end = end;
        return result;
    }

    // The user scrolls the calendar so that it starts with the month `first`:
    // Value keeps its day and moves to the nearest month shown, the days
    // selected after it move with it.
    [[nodiscard]] Selection scroll(const long first) {
        shown_ = first;
        const calendar::Parts of = parts();
        const long month =
            std::clamp(month_of(value()), shown_, shown_ + months_ - 1);
        const long start = std::clamp(
            first_of(month) - 1 +
                std::min(of.day,
                         calendar::days_in_month(month / 12, month % 12 + 1)),
            min(), max());
        Selection result;
        result.accepted = true;
        result.start = start;
        result.end = std::min(start + (end_ - start_), max());
        result.changed = result.start != start_ || result.end != end_;
        return result;
    }

    void apply(const Selection& selection) {
        if (selection.start != value()) {
            value_ = static_cast<double>(selection.start);
        }
        start_ = selection.start;
        end_ = selection.end;
        show(start_, end_);
    }

    [[nodiscard]] bool in_range(const long date) const {
        return date >= min() && date <= max();
    }

private:
    [[nodiscard]] static long day_of(const double serial) {
        return static_cast<long>(std::floor(serial));
    }

    [[nodiscard]] long first_visible(const long month) const {
        const long first = first_of(month);
        const long before = days_before(first);
        return first - (before == 0 ? 7 : before);
    }

    // The days of its week before `date`.
    [[nodiscard]] long days_before(const long date) const {
        return (calendar::parts(date).weekday - first_day_ + 7) % 7;
    }

    // Scrolls as little as brings these days into view.
    void show(const long start, const long end) {
        if (month_of(start) < shown_) {
            shown_ = month_of(start);
        } else if (month_of(end) > shown_ + months_ - 1) {
            shown_ = month_of(end) - months_ + 1;
        }
    }

    void select_one(const double date) {
        value_ = date;
        start_ = day_of(date);
        end_ = start_;
        show(start_, end_);
    }

    [[nodiscard]] Outcome move_days(const long days, const long above) {
        const long date = value() + days;
        if (date < min()) {
            return {35773};
        }
        if (date > max()) {
            return {above};
        }
        select_one(static_cast<double>(date));
        return {};
    }

    double value_;
    long start_;
    long end_;
    double min_;
    double max_;
    long shown_;
    long months_ = 1;
    bool multi_ = false;
    long most_ = 7;
    long first_day_ = 1;
};

// What Visual Basic 6 says with the errors of a MonthView.
[[nodiscard]] inline const char* month_error_text(const long error) {
    switch (error) {
        case 35770:
            return "An invalid date range was specified.";
        case 35772:
            return "An invalid date was specified for the MinDate property.";
        case 35773:
            return "A date was specified that does not fall within the MinDate "
                   "and MaxDate properties.";
        case 35774:
            return "A value was specified for the MaxDate property that is "
                   "lower than the current value of MinDate.";
        case 35775:
            return "A value was specified for the MinDate property that is "
                   "higher than the current value of MaxDate.";
        case 35778:
            return "An error occurred in a call to the Windows MonthView "
                   "control.";
        case 35779:
            return "Can't set Day property when MultiSelect = True.";
        case 35781:
            return "Can't set Month property when MultiSelect = True.";
        case 35782:
            return "Can't set Week property when MultiSelect = True.";
        case 35783:
            return "Can't set Year property when MultiSelect = True.";
        case 35784:
            return "Can't set MaxSelCount property when MultiSelect = False.";
        case 35785:
            return "Can't set SelEnd property when MultiSelect = False.";
        case 35786:
            return "Can't set SelStart property when MultiSelect = False.";
        default:
            return "Invalid property value";
    }
}

}  // namespace wfc::mscomctl2

#endif  // WFC_MSCOMCTL2_MONTHVIEW_HPP
