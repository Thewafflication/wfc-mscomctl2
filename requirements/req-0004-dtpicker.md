# REQ-0004 — DTPicker control (`MSComCtl2.DTPicker`)

**Content type:** Project requirement

**Status:** Proposed. Standalone initialization and format settings have
[reference evidence](../evidence/dtpicker-format.txt); the callback fields and
the events are compared with Visual Basic 6 (`control-probe-8` in WFC's
`evidence/reference`).

## Statement

- **Class.** `Begin MSComCtl2.DTPicker` forms (and `Dim d As
  MSComCtl2.DTPicker`) resolve to a native control; no OCX is needed. Every
  member of the type library of the installed component exists. In a form file
  the date and time of the control are `CurrentDate` (a date serial with the
  time as its fraction), and `Format` carries flag bits above its number, which
  are ignored.
- **Value.** `Value` (the default property) is a Date, or Null while `CheckBox`
  is True and the box is cleared. A new standalone COM control starts at
  midnight on the current local day. `Day`,
  `Month`, `Year`, `Hour`, `Minute`, `Second` and `DayOfWeek` (1 is Sunday) are
  the parts of `Value`, and are Null when it is Null. Setting a part keeps the
  others as far as the month allows (`Month` 2 on the 31st gives the 28th or
  29th); a part out of its range (a day beyond the month's length, `Hour` 24)
  raises 380 ("Invalid property value"), as does setting a part while `Value` is
  Null.
- **Null.** Setting `Value` to Null with `CheckBox` False raises 380; with
  `CheckBox` True it clears the box.
- **Range.** `MinDate` (default 1 January 1601) and `MaxDate` (default 31
  December 9999): a `Value` outside them, and a `MinDate` above `MaxDate`, raise
  380; moving a limit past `Value` moves `Value` to the limit, keeping the time.
- **Format.** `Format` is 0 (long date), 1 (short date), 2 (time) or 3
  (`CustomFormat`, with the codes `yyyy`, `MM`, `dd`, `HH`, `mm`, `ss`, `tt` and
  the others of the system date-time picker). `UpDown` True gives spin arrows in
  place of the drop-down calendar. `CheckBox` and `UpDown` are read when the
  window is made. Standalone COM defaults to short date, rejects values
  outside 0 through 3 with error 380, and preserves the value and custom
  format string when the format changes.
- **Events.** `Change` is raised when the user changes `Value` (and ticks or
  clears the box), not when code does; `DropDown` and `CloseUp` bracket the
  calendar.
- **Callback fields.** A run of `X` outside quotes in a custom format is a
  callback field.
  `Format(CallbackField, FormattedString)` gives its text,
  `FormatSize(CallbackField, Size)` its width in pixels and
  `CallbackKeyDown(KeyCode, Shift, CallbackField, CallbackDate)` runs when a key
  is pressed in it (setting `CallbackDate` changes `Value`, with `Change`).
  `CallbackField` is the whole run (`XX`). A new custom format asks
  `FormatSize` of every field and then `Format` of every field; a new date and
  `Refresh` ask `Format` again. The events run after the notification of the
  system control, which is drawn again with the answers; the field the user is
  in stays selected.
- **Colours.** `CalendarBackColor` (the month), `CalendarForeColor`,
  `CalendarTitleBackColor`, `CalendarTitleForeColor` and
  `CalendarTrailingForeColor` colour the drop-down calendar when they are set
  (`DTM_SETMCCOLOR`); the MonthView has `BackColor`, `ForeColor`,
  `MonthBackColor`, `TitleBackColor`, `TitleForeColor` and `TrailingForeColor`
  (`MCM_SETCOLOR`). Colours are OLE colours (system colours have the high bit).
- **Win32 host.** The control is the system date and time picker
  (`SysDateTimePick32`) with the value, the range, the format and the check
  box of the model; its notifications run the same handling as the scripted
  `ui` actions.
- **Scripts.** `ui <form>.<control> value yyyy-mm-dd[ hh:mm:ss]`,
  `check on|off`, `dropdown`, `closeup`, `format <field> <date> <time>`,
  `formatsize <field>` and `keydown <field> <key> <shift> <date> <time>`.

## Known limits

The original also asks for `Format` when the selection moves to another field.
A new width of a field moves the selection to the first field.

## Verification

Method: automated test, and demonstration through the example.

- [TC-0005](../tests/tc-0005-dtpicker-model.tex): the model of the
  DTPicker (value and range, Null with `CheckBox`, parts of the value, the
  text of the test scripts).
- [TC-0011](../tests/tc-0011-corpus-dtpicker.tex): corpus
  `215-mscomctl2-dtpicker` (parts of the value, ranges, Null and the check
  box, `Change`, `DropDown`, `CloseUp`).
- [TC-0014](../tests/tc-0014-corpus-dtpicker-callback.tex): corpus
  `219-mscomctl2-dtpicker-callback` (callback fields).
- [TC-0016](../tests/tc-0016-corpus-calendar-colors.tex): corpus
  `221-mscomctl2-calendar-colors` (the calendar colours).
- [TC-0006](../tests/tc-0006-dll.tex): a DTPicker made through COM in the
  shared build.
- Demonstration: `examples/dtpicker`.

## Relationships

Related: REQ-0003 (MonthView), REQ-0006 (the member table), REQ-0007 (the
shared library).
