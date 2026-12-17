# wfc-mscomctl2


## Current compatibility status

Version 0.6.5. In standalone COM, the default property shares `Value` for
FlatScrollBar, MonthView, and DTPicker. FlatScrollBar returns its numeric
range and step properties as VB `Integer` values.
UpDown COM accepts a zero `Increment`, rejects negative values and
reports the reference errors for runtime `Orientation` writes and
buddy properties without a control container.
On a form the arrows, the buddy and the callback fields of DTPicker follow
Visual Basic 6 in 193 of 194 measured answers (`control-probe-8` of WFC).
MonthView does so in 289 of 291 (`control-probe-9`): the error numbers of its
dates and ranges, the months it shows, `GetDayBold`, `HitTest` in the units of
the form, and the order of `SelChange`, `DateClick` and `DateDblClick` for
clicks, drags, keys and the title buttons. Through COM it has the same errors.
Animation does so in 123 of 131 (`control-probe-10`): the errors of `Open`,
`Play` and `Stop`, the frames it plays, `AutoPlay`, `BackColor` and the clicks of
every mouse button. The other eight are how the control looks after its first
`Close`.
The year-boundary fixture matched all 220 recorded Microsoft observations.
See the [reference comparison](evidence/monthview-year-boundary/README.md).

The library has type tables and evaluator implementations for five controls,
with 214 members and 63 events. An archived VB6 probe covers selected
properties. Standalone DTPicker starts at local midnight in short date
format and validates `Format` without changing the selected date or
custom text. `MaxSelCount` of MonthView, `Orientation` of UpDown and `Center` and
`BackStyle` of Animation raise the errors measured with Visual Basic 6.
MonthView shows several months, and FlatScrollBar is drawn in its three styles
(`Appearance`, `Arrows`) by the window host of WFC.

See the [completion plan](COMPLETION-PLAN.md) for milestones, increments,
evidence and exit criteria; the [M1 evidence inventory](M1-EVIDENCE.md)
records current requirements, tests and open baseline questions. The plan is
proposed; unchecked work and reference behavior are not yet verified.

Windows Common Controls-2 for WFC: the native replacement for `mscomct2.ocx`
(library MSComCtl2): **Animation**, **UpDown**, **MonthView**, **DTPicker** and
**FlatScrollBar**.

Part of [WFC](https://github.com/Thewafflication/wfc), where it is mounted at
`lib/wfc-mscomctl2` (a submodule, like the other libraries). Licence:
GPL-3.0-or-later (see the WFC `LICENSE`).

What is here:

- `src/mscomctl2_tables.cpp` the member table of the five controls
  (214 members and 63 events), generated from the type library of
  the installed `MSCOMCT2.OCX` (`evidence/reference/mscomct2-2.0-type-library.json`
  in WFC) by `scripts/New-UiControlTables.ps1`.
- `include/wfc/mscomctl2/mscomctl2.hpp` the accessor
  `wfc::ui::mscomctl2_classes()`.
- `include/wfc/mscomctl2/mscomctl2.inc` the behaviour of the controls for the
  WFC evaluator: all five controls have implementations; see
  [COMPATIBILITY.md](COMPATIBILITY.md) for their scope and known gaps.
- `include/wfc/ocx/control_class.hpp` and `registration.hpp`, identical in every
  WFC control library (a WFC test checks the copies).
- `VERSION` and `TARGET`: the version, stamped into `mscomct2.ocx`, and the
  Microsoft component it stands in for.

Target: `wfc_mscomctl2` (static library, or `mscomct2.ocx` with
`WFC_MSCOMCTL2_SHARED=ON`; the parent default is `WFC_OCX_SHARED`).

## Screenshots

The examples in `examples/` are small Visual Basic programs, run with
`wfc run examples/<name>/<name>.vbp --gui`. They share the look of the WFC
games (`examples/modTheme.bas`): a navy window, a raised panel with a thin edge
and a soft shadow, a teal heading and amber readouts. The controls inside are
the system's own. `scripts/New-Screenshots.ps1` regenerates the pictures.

![The UpDown example: a vertical and a horizontal UpDown with their values](docs/images/updown.png)

**UpDown** (`examples/updown`): a vertical UpDown from 1 to 20 and a
horizontal one that wraps from 100 to 0.

![The FlatScrollBar example: a horizontal and a vertical scroll bar with their values](docs/images/flatscrollbar.png)

**FlatScrollBar** (`examples/flatscrollbar`): both orientations, each with its
value.

![The MonthView example: a calendar with week numbers and a bold day, and the selected date](docs/images/monthview.png)

**MonthView** (`examples/monthview`): week numbers, a bold day (15 October) and
the selected date.

![The DTPicker example: long date, short date with a check box, time with spin arrows, custom format](docs/images/dtpicker.png)

**DTPicker** (`examples/dtpicker`): long date, short date with a check box,
time with spin arrows and a custom format.

![The Animation example: a spinner playing in the control](docs/images/animation.png)

**Animation** (`examples/animation`): a spinner clip (`clip.avi`, made by
`scripts/make_example_clip.py`); a click stops and starts it.

## Roadmap, compatibility and platforms

- [ROADMAP.md](ROADMAP.md): the controls to implement, in order, and the
  platform and toolchain tracks.
- [COMPATIBILITY.md](COMPATIBILITY.md): the surface of the type library and how
  far the library goes.
- [docs/WSP-ADOPTION.md](docs/WSP-ADOPTION.md): the WSP baseline.

## Version and target

The version is in `VERSION` and the Microsoft component it stands in for in
`TARGET`: **MSCOMCT2.OCX 6.00.8177 (Microsoft Common Controls-2, Visual Basic 6.0)**. The version stays `0.<target major>.<target minor>` until
the library matches the Microsoft one functionally. Both are stamped into the
DLL's version resource (`FileVersion`, `Comments`).

## Registration with Windows

`regsvr32 mscomct2.ocx` (`/u` to remove) writes
`Software\WFC\Libraries\mscomctl2` (version, target, path) and, for every
control, a class under WFC's own ProgID and class id
(`WFC.MSComCtl2.<Class>`, the class id is a UUID derived from the ProgID) with
the DLL as in-process server. `WFC_REGISTER_SCOPE=user|machine` picks the
registry. With `WFC_REGISTER_MICROSOFT_IDS=1` the controls are also served under
the Microsoft ProgIDs and class ids (`MSComCtl2.DTPicker.2` and so on; they
come from the type library of the installed component, so they are checked);
what was registered there before is saved and restored by `regsvr32 /u`.

`DllGetClassObject` returns a class factory whose objects are late-bound
(IDispatch) controls built from the member table. They need no WFC evaluator:
the rules of the five controls come from the same headers the evaluator uses
(`src/com_behaviour.hpp`). The objects draw no window, so the events of the
user's input need the WFC host.
