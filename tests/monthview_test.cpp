// Checks the behaviour of the MonthView model (wfc/mscomctl2/monthview.hpp):
// the calendar arithmetic, the selection rules, the range, the parts of Value
// and the days the calendar shows.

#include <wfc/mscomctl2/monthview.hpp>

#include <cstdio>

namespace {

int failures = 0;

void expect(const bool condition, const char* what) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}

}  // namespace

int main() {
    using wfc::mscomctl2::DayBold;
    using wfc::mscomctl2::MonthViewModel;
    namespace calendar = wfc::mscomctl2::calendar;

    // 2000-01-01 is serial 36526, a Saturday; 1899-12-30 is serial 0.
    expect(calendar::serial(2000, 1, 1) == 36526, "the serial of 2000-01-01");
    expect(calendar::parts(36526).weekday == 7, "2000-01-01 is a Saturday");
    expect(calendar::serial(1899, 12, 30) == 0, "serial 0");
    const calendar::Parts leap = calendar::parts(calendar::serial(2024, 2, 29));
    expect(leap.year == 2024 && leap.month == 2 && leap.day == 29,
           "a leap day round trips");
    expect(calendar::days_in_month(1900, 2) == 28 &&
               calendar::days_in_month(2000, 2) == 29,
           "century leap years");
    // Week 1 is the first week of four days (as VB6 numbers them): 2000-01-01
    // is in the last week of 1999, and with weeks from Sunday 2000-01-02
    // starts week 1.
    expect(calendar::week_of_year(calendar::serial(2000, 1, 1), 1) == 52,
           "the last week of the year before");
    expect(calendar::week_of_year(calendar::serial(2000, 1, 2), 1) == 1,
           "week 1");
    expect(calendar::week_of_year(calendar::serial(2000, 1, 3), 2) == 1,
           "week 1 from Monday");
    expect(calendar::week_of_year(calendar::serial(2026, 11, 7), 1) == 44,
           "7 November 2026, as VB6 numbers it");

    const auto date = [](const long year, const long month, const long day) {
        return static_cast<double>(calendar::serial(year, month, day));
    };
    const auto selects = [](const MonthViewModel& model, const double start,
                            const double end) {
        return model.sel_start() == static_cast<long>(start) &&
               model.sel_end() == static_cast<long>(end);
    };
    using Part = MonthViewModel::Part;
    const double day = date(2026, 3, 14);  // a Saturday
    const long whole = calendar::serial(2026, 3, 14);

    MonthViewModel model{day};
    expect(model.value() == whole && selects(model, day, day),
           "a new control selects its date");

    // The days shown: six weeks, and a whole week of February above a March
    // that starts with the first day of the week.
    long shown = 0;
    expect(model.visible_day(1, shown) &&
               shown == calendar::serial(2026, 2, 22) &&
               model.visible_day(42, shown) &&
               shown == calendar::serial(2026, 4, 4),
           "March 2026 from Sunday");
    expect(!model.visible_day(0, shown) && !model.visible_day(43, shown),
           "VisibleDays outside 1 to 42");
    model.set_first_day(2);
    expect(model.first_visible() == calendar::serial(2026, 2, 23),
           "March 2026 from Monday");
    model.set_first_day(0x10002);
    expect(model.first_day() == 2, "flag bits above the day are dropped");
    model.set_first_day(9);
    expect(model.first_day() == 1, "a bad first day is Sunday");

    // Several months: the view stays while Value is in it, and scrolls as far
    // as Value needs.
    model = MonthViewModel{date(2026, 6, 10)};
    model.set_months(2);
    expect(model.first_visible() == calendar::serial(2026, 5, 31) &&
               model.visible_count() == 70,
           "June and July");
    expect(model.set_value(date(2026, 7, 10)).valid() &&
               model.first_visible() == calendar::serial(2026, 5, 31),
           "a Value in view moves nothing");
    expect(model.set_value(date(2026, 8, 10)).valid() &&
               model.first_visible() == calendar::serial(2026, 6, 28),
           "a later Value comes into the last month");
    expect(model.set_value(day).valid() &&
               model.first_visible() == calendar::serial(2026, 2, 22) &&
               model.visible_count() == 77,
           "an earlier Value comes into the first month");
    // More months start with January once that shows Value.
    model.set_months(4);
    expect(model.first_visible() == calendar::serial(2025, 12, 28) &&
               model.visible_count() == 133,
           "four months with March start with January");
    model.set_months(1);
    expect(model.first_visible() == calendar::serial(2026, 2, 22),
           "one month again");
    expect(
        wfc::mscomctl2::month_size(1, 1, false, false).width == 2700.0 &&
            wfc::mscomctl2::month_size(2, 3, false, false).width == 8160.0 &&
            wfc::mscomctl2::month_size(2, 3, false, false).height == 4515.0 &&
            wfc::mscomctl2::month_size(1, 2, true, false).width == 6180.0 &&
            wfc::mscomctl2::month_size(1, 1, true, true).width == 3105.0 &&
            wfc::mscomctl2::month_size(2, 3, true, true).width == 9375.0,
        "the size of several months");
    expect(wfc::mscomctl2::through_himetric(9285.0) == 9285.166F &&
               wfc::mscomctl2::through_himetric(4515.0) == 4515.024F,
           "the sizes ComputeControlSize gives");

    // Parts of Value: no day is brought back to the end of a month.
    model = MonthViewModel{day + 0.5};
    expect(model.set_part(Part::Day, 15).valid() &&
               model.value_serial() == day + 1.5,
           "Day keeps the time");
    expect(model.set_week(12).valid() && model.value_serial() == day + 8.0,
           "Week drops the time");
    model = MonthViewModel{date(2026, 1, 31)};
    expect(model.set_part(Part::Month, 2).error == 380 &&
               model.set_part(Part::Month, 13).error == 380 &&
               model.set_part(Part::Day, 0).error == 380 &&
               model.set_part(Part::Year, 1752).error == 380 &&
               model.set_part(Part::Year, 1753).valid(),
           "parts that make no date are error 380");

    // The range.
    model = MonthViewModel{day};
    expect(model.set_min(date(2026, 3, 16) + 0.25).valid() &&
               model.value_serial() == date(2026, 3, 16) + 0.25,
           "MinDate brings Value up");
    expect(model.set_value(date(2026, 3, 16)).valid(), "the day of MinDate");
    expect(model.set_max(date(2026, 3, 15)).error == 35774 &&
               model.set_max(date(2026, 3, 22)).valid() &&
               model.set_min(date(2026, 4, 1)).error == 35775 &&
               model.set_min(date(1700, 1, 1)).error == 35772,
           "the errors of MinDate and MaxDate");
    expect(model.set_value(date(2026, 3, 10)).error == 35773 &&
               model.set_value(date(2026, 3, 30)).error == 35778 &&
               model.set_part(Part::Day, 10).error == 35773 &&
               model.set_part(Part::Day, 30).error == 380 &&
               model.set_part(Part::Month, 2).error == 35773 &&
               model.set_part(Part::Year, 2020).error == 380 &&
               model.set_week(1).error == 35773 &&
               model.set_week(20).error == 35782 &&
               model.set_weekday(1).error == 35773,
           "the errors of a Value out of the range");

    // The selection without MultiSelect is Value alone.
    model = MonthViewModel{day};
    expect(model.set_sel_start(day).error == 35786 &&
               model.set_sel_end(day).error == 35785 &&
               model.max_sel_count_error(3) == 35784 &&
               model.max_sel_count_error(0) == 380,
           "SelStart, SelEnd and MaxSelCount need MultiSelect");

    // MultiSelect with MaxSelCount 7.
    model.set_multi_select(true);
    expect(model.set_sel_end(day + 2).valid() && selects(model, day, day + 2),
           "a selection of three days");
    expect(model.set_sel_start(day - 4).valid() &&
               selects(model, day - 4, day + 2),
           "seven days");
    expect(model.set_sel_start(day - 5).error == 35770 &&
               model.set_sel_end(day + 3).error == 35770 &&
               model.max_sel_count_error(3) == 35770 &&
               model.max_sel_count_error(7) == 0,
           "eight days are too many");
    expect(model.set_sel_start(day + 4).valid() &&
               selects(model, day + 4, day + 4),
           "a start after the end leaves one day");
    expect(
        model.set_sel_end(day - 3).valid() && selects(model, day - 3, day - 3),
        "an end before the start too");
    expect(model.set_part(Part::Day, 3).error == 35779 &&
               model.set_part(Part::Month, 3).error == 35781 &&
               model.set_part(Part::Year, 2025).error == 35783 &&
               model.set_weekday(2).error == 35779 &&
               model.set_week(9).error == 35783 &&
               model.set_part(Part::Day, 0).error == 380,
           "the parts need MultiSelect to be False");
    expect(model.set_sel_end(day).valid(), "a range again");
    model.set_multi_select(false);
    expect(selects(model, day - 3, day - 3),
           "without MultiSelect the first day stays");

    // The user's selection.
    model = MonthViewModel{day};
    auto picked = model.select(whole + 2, whole + 4);
    expect(picked.accepted && picked.start == whole + 2 &&
               picked.end == whole + 2 && picked.changed,
           "without MultiSelect the user selects one date");
    picked = model.select(whole, whole);
    expect(picked.accepted && !picked.changed, "the same date is no change");
    model.set_multi_select(true);
    picked = model.select(whole + 4, whole + 2);
    expect(picked.start == whole + 2 && picked.end == whole + 4,
           "a backwards selection is turned round");
    expect(!model.select(whole, whole + 7).accepted,
           "more than MaxSelCount days is refused");
    expect(!model.select(model.max() + 1, model.max() + 1).accepted,
           "a date outside the range is refused");
    model.apply(picked);
    expect(model.value() == whole + 2 && selects(model, day + 2, day + 4),
           "apply keeps the selection");
    // A title button: the same day of the nearest month shown.
    model = MonthViewModel{date(2027, 7, 5)};
    model.set_months(3);
    model.restore_view(MonthViewModel::month_of(model.value()), 3);
    model.apply(model.scroll(2027 * 12 + 3));
    expect(model.value() == calendar::serial(2027, 6, 5) &&
               model.first_visible() == calendar::serial(2027, 3, 28),
           "three months back, to the last of them");
    model = MonthViewModel{date(2026, 1, 31)};
    model.apply(model.scroll(2026 * 12 + 1));
    expect(model.value() == calendar::serial(2026, 2, 28),
           "no 31 February when the user scrolls");

    // Bold days.
    DayBold bold;
    bold.set(whole, true);
    expect(bold.is_bold(whole) && !bold.is_bold(whole + 1), "a bold day");
    const DayBold before = bold;
    bold.set(whole, false);
    expect(!bold.is_bold(whole) && !(bold == before), "a day made plain");

    if (failures == 0) {
        std::printf("monthview: the model behaves\n");
    }
    return failures == 0 ? 0 : 1;
}
