# wfc-mscomctl2: compatibility with mscomct2.ocx

Target: **MSCOMCT2.OCX 6.00.8177 (Microsoft Common Controls-2, Visual Basic 6.0)**. Library version: **0.6.5** and the changes since.

Generated from the type library of the installed `MSCOMCT2.OCX` (file version
6.00.8177), retained in WFC as `evidence/reference/mscomct2-2.0-type-library.json`.

## Surface

| Class | Members | Events | ProgID | Class id |
| --- | ---: | ---: | --- | --- |
| Animation | 19 | 11 | `MSComCtl2.Animation.2` | `{B09DE715-87C1-11D1-8BE3-0000F8754DA1}` |
| UpDown | 32 | 12 | `MSComCtl2.UpDown.2` | `{603C7E80-87C2-11D1-8BE3-0000F8754DA1}` |
| MonthView | 77 | 18 | `MSComCtl2.MonthView.2` | `{232E456A-87C3-11D1-8BE3-0000F8754DA1}` |
| DTPicker | 57 | 20 | `MSComCtl2.DTPicker.2` | `{20DD1B9E-87C4-11D1-8BE3-0000F8754DA1}` |
| FlatScrollBar | 29 | 2 | `MSComCtl2.FlatScrollBar.2` | `{FE38753A-44A3-11D1-B5B7-0000C09000C4}` |

5 classes, 214 members and 63 events are in the table.
*Members* means the member exists with the Microsoft name, kind, type and
dispatch id.

## Behaviour

| Control | Status |
| --- | --- |
| UpDown | Implemented ([REQ-0001](requirements/req-0001-updown.md)): defaults, range and `Change`, `UpClick`/`DownClick`, `Increment`, `Wrap`, both orientations (`Orientation` is set at design time; a write raises 382), the Win32 up-down control. The buddy (`BuddyControl`, `BuddyProperty`, `SyncBuddy`, `AutoBuddy`) follows `Value`, gives up the room for the arrows and is read before a step. |
| FlatScrollBar | Implemented ([REQ-0002](requirements/req-0002-flatscrollbar.md)): behaves as the intrinsic scroll bars (range, `Change`, `Scroll`, both orientations); `Appearance` (in relief, flat, flat with the part under the pointer raised) and `Arrows` are drawn by the window host of WFC as MSCOMCT2.OCX draws them. |
| MonthView | Implemented ([REQ-0003](requirements/req-0003-monthview.md)): `Value` and its parts, `MinDate`/`MaxDate`, `MultiSelect` with `MaxSelCount`, the error numbers of the original (35770 to 35786), `MonthRows` and `MonthColumns`, `ScrollRate`, `VisibleDays`, `DayBold`, `GetDayBold`, `HitTest`, `ComputeControlSize`, the calendar colours, `SelChange` (with `Cancel`), `DateClick`, `DateDblClick`, the system month calendar. `HitTest` and `ComputeControlSize` ask the system calendar (corpus 220). |
| DTPicker | Implemented ([REQ-0004](requirements/req-0004-dtpicker.md)): `Value` (a Date or Null) and its parts, `MinDate`/`MaxDate`, `Format`, `CustomFormat`, `CheckBox`, `UpDown`, `Change`, `DropDown`, `CloseUp`, the system date-time picker. The callback events (`Format`, `FormatSize`, `CallbackKeyDown`) come in the order of Visual Basic 6, and only the user raises `Change`; the calendar colours apply to the drop-down calendar. |
| Animation | Implemented ([REQ-0005](requirements/req-0005-animation.md)): `Open`, `Play`, `Stop` and `Close` with the error numbers of the original (52, 53, 380, 35752, 35755, 35759), `AutoPlay`, `BackColor`, `Center` and `BackStyle` (set at design time; a write raises 382), `Click`, `DblClick` and the mouse events, the system animation control. A COM object outside WFC has no window and plays nothing. |

WFC's archived property probe in
`evidence/reference/control-probe-2/vb6-reference.txt` records UpDown accepting
zero and rejecting negative `Increment` with error 380. Standalone COM now
follows these rules (TC-0006). TC-0002 also checks that the arrow model stops
or wraps at the numeric limits. `control-probe-8` in the same folder compares
194 answers about clicks, buddies and the callback fields of DTPicker; one
differs (REQ-0004, known limits). `control-probe-9` compares 291 answers of
MonthView about dates, errors, months, bold days, clicks, drags and keys; two
differ, both about a title button that reaches `MaxDate` (REQ-0003, known
limits). `control-probe-10` compares 131 answers of Animation about files,
arguments, frames, colors and clicks; eight differ, all about the window after
the first `Close` (REQ-0005, known limits). The appearance is not compared. See [ROADMAP.md](ROADMAP.md).

For MonthView, the same archive supplies the property types and invalid
values for `DayOfWeek`, `StartOfWeek`, and `Week`. TC-0006 checks standalone
COM, including the date selected by ordinary day and week writes.
The [year-boundary probe](evidence/monthview-year-boundary/README.md)
matched all 220 observations in standalone COM, including date movement
and invalid writes with Sunday and Monday starts.

Standalone COM uses a shared `Value` for the named and default properties
of FlatScrollBar, MonthView, and DTPicker. FlatScrollBar range and step
properties use the captured 16-bit `Integer` type. TC-0006 covers cross
reads and writes, range errors, and Integer overflow.

WFC compares the scalar properties of the five controls with the answers of
MSCOMCT2.OCX under Visual Basic 6 (`control-probe-2` and `control-probe-6` in
its `evidence/reference`). No known difference remains but the date of the day.

## Registration

| Item | WFC | Microsoft |
| --- | --- | --- |
| ProgID and class id | `WFC.MSComCtl2.<Class>`, a UUID derived from the ProgID | `MSComCtl2.<Class>.2`, the class id above |
| Selected by | the default | `WFC_REGISTER_MICROSOFT_IDS=1` (the previous server is saved and restored on unregister) |
| COM creation | `DllGetClassObject` returns a class factory for listed classes; objects are `IDispatch` controls with the rules of `src/com_behaviour.hpp` | n/a |

## How it is checked

Every test case is `TC-NNNN` with a specification in `tests/tc-NNNN-*.tex`,
and each requirement in `requirements/` lists its cases; the check is
`wsp/tools/Test-Traceability.ps1` (run by `scripts/Invoke-Lint.ps1`).

- TC-0001: the member table (`tests/mscomctl2_tables_test.cpp`) checks the five
  classes and their member kinds.
- TC-0002 to TC-0005: the models of UpDown, the scroll bar, MonthView and
  DTPicker (`tests/updown_test.cpp`, `scrollbar_test.cpp`, `monthview_test.cpp`,
  `dtpicker_test.cpp`).
- TC-0006: a C program (`tests/mscomctl2_dll_test.c`, shared build) loads the
  DLL, checks its COM entry points and version resource, registers and
  unregisters it, and makes the controls through COM.
- TC-0007 to TC-0016: the corpus programs `211` to `221` in `tests/corpus`,
  run by the `wfc` executable (`-DWFC_EXE=<path to wfc>`; WFC itself runs them
  when it mounts the library).
- WFC compares the table with the evidence
  (`TC-MP0010-mscomctl2-tables-current`, a test of the WFC repository).

The identifiers the controls had in WFC are in [docs/id-map.md](docs/id-map.md).

## UpDown runtime orientation and buddy errors

The [hosted UpDown reference capture](evidence/updown-no-buddy.txt)
records the defaults and HRESULTs from Microsoft MSCOMCT2.OCX
6.00.8177 in a Windows Forms host with no potential buddy.
The standalone control reproduces the numeric Automation errors.
A buddy needs a form, so a COM object outside one has none.

## DTPicker initial date and format

The [hosted capture](evidence/dtpicker-format.txt) shows that a new
control starts at midnight on the current local day in short date format
(1). Setting Format to 0 through 3 changes the selection of format
without moving Value or clearing CustomFormat. An invalid Format raises
error 380 and keeps the prior setting. TC-0006 tests both class IDs.
