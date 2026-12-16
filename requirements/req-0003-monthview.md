# REQ-0003 — MonthView control (`MSComCtl2.MonthView`)

**Content type:** Project requirement

**Status:** Proposed (archived VB6 property evidence is available; selection
events and rendering still need comparison)

## Statement

- **Class.** `Begin MSComCtl2.MonthView` forms (and `Dim m As
  MSComCtl2.MonthView`) resolve to a native control; no OCX is needed. Every
  member of the type library of the installed component exists. In a form file
  the date of the control is `CurrentDate` (a date serial).
- **Value.** `Value` (the default property) is the selected date; without a
  design value it is today. `Day`, `Month`, `Year`, `DayOfWeek` (1 is Sunday)
  and `Week` are the parts of `Value`; setting `Month` or `Year` keeps the day
  as far as the month allows, setting `Day` beyond the month's length raises
  380 ("Invalid property value").
- **Week properties.** Standalone COM returns `DayOfWeek` and `StartOfWeek`
  as Long enumerations and `Week` as an Integer. Writing `DayOfWeek` moves
  `Value` to that day of its week. Writing `Week` moves it by the difference
  in weeks. Valid inputs are 1–7 for either weekday enumeration and 1–53
  for `Week`. An unsupported value or a date outside the selection range
  raises 380 and leaves `Value` unchanged.
- **Range.** `MinDate` (default 1 January 1753) and `MaxDate` (default 31
  December 9999): a date outside them, and a `MinDate` above `MaxDate`, raise
  380; moving a limit past `Value` moves `Value` to the limit.
- **Selection.** `SelStart` and `SelEnd` equal `Value` unless `MultiSelect` is
  True, which allows up to `MaxSelCount` days (default 7; a longer range
  raises 380). `MaxSelCount` below 1 raises 380; another value raises 35784
  while `MultiSelect` is False. Setting `SelStart` leaves a one-day selection; setting `SelEnd`
  before `SelStart` moves `SelStart`.
- **Visible days.** `VisibleDays(1)` to `VisibleDays(42)` are the days shown for
  the month of `Value`, starting on `StartOfWeek` (1 Sunday to 7 Saturday;
  default 1) on or before the first of the month; another index raises 380.
  `DayBold(date)` reads and writes whether a day is bold.
- **Events.** A date chosen by the user raises `SelChange(StartDate, EndDate,
  Cancel)` when the selection changes (setting `Cancel` keeps the old
  selection), then `DateClick(DateClicked)`; a double click adds
  `DateDblClick(DateDblClicked)`. Setting `Value` from code raises no event.
- **Win32 host.** The control is the system month calendar (`SysMonthCal32`)
  with the range, the selection, `ShowToday`, `ShowWeekNumbers`,
  `MaxSelCount` and `StartOfWeek` of the model; choosing a date runs the same
  handling as the scripted `ui <control> select`.
- **GetDayBold.** `GetDayBold(StartDate, Count, State())` is raised for each
  stretch of days the calendar shows: `State` is a Boolean array from 0 to
  `Count - 1`, and the days the handler sets True are bold (as with `DayBold`)
  and the others of the stretch are not. The Win32 host asks when it shows or
  moves the calendar (`MCS_DAYSTATE`).
- **HitTest, ComputeControlSize.** `HitTest(x, y, Date)` (pixels, in the
  control) returns the area (`mvwCalendarBack` 0, `mvwCalendarDate` 1,
  `mvwCalendarDateNext` 2, `mvwCalendarDatePrev` 3, `mvwCalendarDay` 4,
  `mvwCalendarWeekNum` 5, `mvwNoWhere` 6, `mvwTitleBack` 7, `mvwTitleBtnNext` 8,
  `mvwTitleBtnPrev` 9, `mvwTitleMonth` 10, `mvwTitleYear` 11, `mvwTodayLink`
  12; the values of the installed type library) and sets `Date` when it is on a
  date. `ComputeControlSize(Rows, Columns, Width, Height)` sets the size in
  twips of that many months. `HitTest` asks the system calendar; without a
  window (scripts) it is `mvwNoWhere`.
- **Several months.** `MonthRows` and `MonthColumns` (1 to 12, else error
  35776; more than 12 months together raise 35777 and change nothing) show
  that many months. They, `ShowWeekNumbers` and `BorderStyle` give the control
  the size of its months: 2700 by 2370 twips for one, 2730 more for each
  column and 2145 more for each row; each column is 375 wider with week
  numbers and 30 wider with a border (MS Sans Serif 8.25, measured). A larger
  font needs more: the window says how much. A new control has the size of one
  month. `VisibleDays` goes to the last day shown for the last month.
- **Scripts.** `ui <form>.<control> click|dblclick yyyy-mm-dd`, `select
  yyyy-mm-dd yyyy-mm-dd` and `getdaybold yyyy-mm-dd count`.

## Known limits

`DateDblClick` comes only from scripts in the Win32 host; scrolling the
calendar is not reported; a new `Font` gives the control its size only with the
next property that does.

## Verification

Method: automated test, and demonstration through the example.

- [TC-0004](../tests/tc-0004-monthview-model.tex): the model of the
  MonthView (calendar arithmetic, parts of `Value`, range, selection, visible
  days).
- [TC-0010](../tests/tc-0010-corpus-monthview.tex): corpus
  `214-mscomctl2-monthview` (parts of the date, ranges, selection, visible
  days, bold days, `SelChange` with `Cancel`, `DateClick`, `DateDblClick`).
- [TC-0013](../tests/tc-0013-corpus-getdaybold.tex): corpus
  `218-mscomctl2-getdaybold` (`GetDayBold`).
- [TC-0015](../tests/tc-0015-corpus-monthview-hittest.tex): corpus
  `220-mscomctl2-monthview-hittest` (`HitTest`, `ComputeControlSize`).
- [TC-0016](../tests/tc-0016-corpus-calendar-colors.tex): corpus
  `221-mscomctl2-calendar-colors` (the calendar colours).
- [TC-0006](../tests/tc-0006-dll.tex): a MonthView made through COM in the
  shared build. The week property types and rejected writes use the archived
  WFC `evidence/reference/control-probe-2/vb6-reference.txt`.
- [Year-boundary reference probe](../evidence/monthview-year-boundary/README.md):
  standalone COM matches the Microsoft OCX for week numbering, date
  movement and rejected writes with Sunday and Monday starts in the
  sampled date windows.
- Demonstration: `examples/monthview`.

## Relationships

Related: REQ-0004 (DTPicker, which shares the calendar helpers and the
calendar colours), REQ-0006 (the member table), REQ-0007 (the shared
library).
