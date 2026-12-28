# REQ-0003 — MonthView control (`MSComCtl2.MonthView`)

**Content type:** Project requirement

**Status:** Proposed (the dates, errors, months, bold days, clicks and keys are
compared with Visual Basic 6: `control-probe-9` in WFC's `evidence/reference`;
the appearance is not)

## Statement

- **Class.** `Begin MSComCtl2.MonthView` forms (and `Dim m As
  MSComCtl2.MonthView`) resolve to a native control; no OCX is needed. Every
  member of the type library of the installed component exists. In a form file
  the date of the control is `CurrentDate` (a date serial).
- **Value.** `Value` (the default property) is the selected date; without a
  design value it is today. `Day`, `Month`, `Year`, `DayOfWeek` (1 is Sunday)
  and `Week` are the parts of `Value`. A part that gives no date raises 380
  ("Invalid property value"): `Day` 31 in April, and `Month` 4 on the 31st too.
  With `MultiSelect`, setting `Day` or `DayOfWeek` raises 35779, `Month` 35781
  and `Year` or `Week` 35783. `Value` keeps the time it is given; `Week`,
  `DayOfWeek` and a click drop it.
- **Week properties.** Standalone COM returns `DayOfWeek` and `StartOfWeek`
  as Long enumerations and `Week` as an Integer. Writing `DayOfWeek` moves
  `Value` to that day of its week. Writing `Week` moves it by the difference
  in weeks. Valid inputs are 1–7 for either weekday enumeration and 1–53
  for `Week`; another value raises 380 and leaves `Value` unchanged. So does a
  date outside the range: 35773 before `MinDate`; after `MaxDate` 380, for
  `Week` 35782.
- **Range.** `MinDate` (default 1 January 1753) and `MaxDate` (default 31
  December 9999): `Value` before them raises 35773 and after them 35778. A
  part of `Value` that leads before `MinDate` raises 35773 (`Year` 380), after
  `MaxDate` 380. `MinDate` before 1753 raises 35772, `MaxDate` below `MinDate`
  35774 and `MinDate` above `MaxDate` 35775. Moving a limit past `Value` moves
  `Value` to the limit.
- **Selection.** `SelStart` and `SelEnd` equal `Value` unless `MultiSelect` is
  True; setting them raises 35786 and 35785 until then. `MultiSelect` allows up
  to `MaxSelCount` days (default 7); a longer range, and one that leaves
  `MinDate` to `MaxDate`, raises 35770. `MaxSelCount` below 1 raises 380, below
  the days selected 35770, and any value 35784 while `MultiSelect` is False. A
  `SelStart` after the end, or a `SelEnd` before the start, leaves that one day
  selected. Setting `Value` selects that one day, and `MultiSelect` False keeps
  the first day.
- **Visible days.** `VisibleDays(1)` is the first day shown: `StartOfWeek`
  (1 Sunday to 7 Saturday; default 1) before the first of the month, always
  with at least one day of the month before. The last is the 42nd for one
  month; an index after it raises 380. A date that is not shown scrolls the
  calendar as little as possible. `DayBold(date)` reads and writes whether a
  day is bold; a day that is not shown raises 35773.
- **Events.** A click without `MultiSelect` raises `SelChange(StartDate,
  EndDate, Cancel)` when the button is let go, if the date changes, then
  `DateClick(DateClicked)`. With `MultiSelect`, `SelChange` comes with the press
  and with each day the mouse reaches, and `DateClick` with the first day when
  the button is let go. A double click raises `DateDblClick(DateDblClicked)`
  and then, at its release, `DateClick` again (without `MultiSelect`, also
  `SelChange`). `SelChange` runs with the new dates in place. Setting `Cancel`
  takes a click back without `MultiSelect`, after `DateClick`; it has no effect
  on a range or a key. Keys and title buttons raise `SelChange`
  alone; a title button moves the dates by `ScrollRate` months. The mouse also
  raises `Click` and `DblClick`. Nothing set from code raises an event.
- **Broken-off press.** A press that Windows breaks off, as when a window of
  another program comes to the front, raises no `MouseUp` and no `Click`, only
  the `DateClick` of a range. A release without a press raises nothing.
- **Win32 host.** The control is the system month calendar (`SysMonthCal32`)
  with the range, the selection, `ShowToday`, `ShowWeekNumbers`,
  `MaxSelCount` and `StartOfWeek` of the model; choosing a date runs the same
  handling as the scripted `ui <control> select`.
- **GetDayBold.** `GetDayBold(StartDate, Count, State())` is raised once for
  all the days shown when the calendar is made, when it shows other months or
  another number of them, and when `MultiSelect` changes: `State` is a Boolean
  array from 0 to `Count - 1`, and the days the handler sets True are bold (as
  with `DayBold`). The days lose their bold before it is asked.
- **HitTest, ComputeControlSize.** `HitTest(x, y, Date)` (in the units of the
  container, from the corner of the control) returns the area (`mvwCalendarBack` 0, `mvwCalendarDate` 1,
  `mvwCalendarDateNext` 2, `mvwCalendarDatePrev` 3, `mvwCalendarDay` 4,
  `mvwCalendarWeekNum` 5, `mvwNoWhere` 6, `mvwTitleBack` 7, `mvwTitleBtnNext` 8,
  `mvwTitleBtnPrev` 9, `mvwTitleMonth` 10, `mvwTitleYear` 11, `mvwTodayLink`
  12; the values of the installed type library) and sets `Date` to the day, or
  to 0 off the days. `ComputeControlSize(Rows, Columns, Width, Height)` sets the
  size in twips of that many months, by way of hundredths of a millimetre as
  the original does (2700.283). `HitTest` asks the system calendar; without a
  window (scripts) it is `mvwNoWhere`.
- **Several months.** `MonthRows` and `MonthColumns` (1 to 12, else error
  35776; more than 12 months together raise 35777 and change nothing) show
  that many months. They, `ShowWeekNumbers` and `BorderStyle` give the control
  the size of its months: 2700 by 2370 twips for one, 2730 more for each
  column and 2145 more for each row; each column is 375 wider with week
  numbers and 30 wider with a border (MS Sans Serif 8.25, measured). A larger
  font needs more: the window says how much. A new control has the size of one
  month. `VisibleDays` goes to the last day shown for the last month. The
  calendar starts with January when there are at least as many months as the
  number of the month of `Value`; otherwise it keeps its first month.
- **Scripts.** `ui <form>.<control> click|dblclick yyyy-mm-dd`, `select
  yyyy-mm-dd yyyy-mm-dd` and `getdaybold yyyy-mm-dd count`.

## Known limits

A title button that reaches `MaxDate` gives the original dates after it, and
`SelChange` again with every click; WFC selects `MaxDate` and raises `SelChange`
once. These are the two lines of 313 where WFC differs from `control-probe-9`. A
new `Font` gives the control its size only with the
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
- `TC-MP0010-control-probe-9-interpret` and `-native` of WFC: 313 answers of
  Visual Basic 6 about the dates, the errors, the months, `GetDayBold`,
  `HitTest`, clicks, drags, `Cancel`, the title buttons and the keys.
- [Year-boundary reference probe](../evidence/monthview-year-boundary/README.md):
  standalone COM matches the Microsoft OCX for week numbering, date
  movement and rejected writes with Sunday and Monday starts in the
  sampled date windows.
- Demonstration: `examples/monthview`.

## Relationships

Related: REQ-0004 (DTPicker, which shares the calendar helpers and the
calendar colours), REQ-0006 (the member table), REQ-0007 (the shared
library).
