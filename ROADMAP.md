# wfc-mscomctl2 roadmap

**Planning update (2026-12-03):** The proposed
[completion plan](COMPLETION-PLAN.md) controls the next milestones and
increments. The older tracks and checklists below are historical context;
verify their version and status claims against current evidence.


Library: **Windows Common Controls-2** (`mscomct2.ocx`), the WFC
replacement for `mscomct2.ocx`. Current version **0.6.6**, targeting
**MSCOMCT2.OCX 6.00.8177 (Microsoft Common Controls-2, Visual Basic 6.0)**.

The version stays `0.<target major>.<target minor>` until the library matches
the Microsoft one functionally. A checked item is present, tested and passing;
an unchecked one is planned.

## 0.6.x: where it is

- [x] The member tables of the five controls, generated from the installed
      component's type library.
- [x] Version and target stamped into the DLL; `DllRegisterServer` and
      `DllUnregisterServer` (WFC ProgIDs and class ids; the Microsoft ones on
      request).
- [x] A C program tests the DLL; a table test checks the classes.
- [x] Standalone build; CI workflow for Windows, Winelib and WebAssembly.
- [x] The library has a repository of its own (`wfc-mscomctl2`) and is a
      submodule of WFC.

## 0.7: the controls in the evaluator

One control at a time, each with a corpus program, a GUI example and a
requirement:

- [x] UpDown (Value, Min, Max, Increment, Wrap, Orientation, `Change`,
      `UpClick`, `DownClick`; REQ-0001, corpus 211, `examples/updown`).
- [x] UpDown buddy: `BuddyControl`, `BuddyProperty`, `SyncBuddy`, `AutoBuddy`,
      `Alignment` (corpus 213; WFC's `control-probe-8`).
- [x] FlatScrollBar (Min, Max, Value, LargeChange, SmallChange, Orientation,
      `Change`, `Scroll`; REQ-0002, corpus 212, `examples/flatscrollbar`).
- [x] FlatScrollBar drawn in the flat style (`Appearance`, `Arrows`).
- [x] MonthView (Value, the date range, selections, `DateClick`, `DateDblClick`,
      `SelChange`; REQ-0003, corpus 214, `examples/monthview`).
- [x] MonthView `GetDayBold` (corpus 218).
- [x] MonthView `HitTest`, `ComputeControlSize` (corpus 220).
- [x] MonthView several months (`MonthRows`, `MonthColumns`).
- [x] MonthView as measured with Visual Basic 6 (WFC's `control-probe-9`): the
      errors of dates and ranges, the days shown, when `GetDayBold` is asked,
      and the events of clicks, drags, keys and the title buttons.
- [x] The errors measured with Visual Basic 6: `MaxSelCount` (380, and 35784
      without `MultiSelect`), `Orientation` of UpDown and `Center` and
      `BackStyle` of Animation (382).
- [x] DTPicker (Value, Format, CustomFormat, CheckBox, UpDown, `Change`,
      `CloseUp`, `DropDown`; REQ-0004, corpus 215, `examples/dtpicker`).
- [x] DTPicker callback fields (`Format`, `FormatSize`, `CallbackKeyDown`; corpus
      219; WFC's `control-probe-8`).
- [x] Calendar colours of MonthView and DTPicker (corpus 221).
- [x] Animation (Open, Play, Stop, Close, AutoPlay, Center; AVI files; REQ-0005,
      corpus 217, `examples/animation`).
- [x] Animation as measured with Visual Basic 6 (WFC's `control-probe-10`): the
      errors, the frames `Play` shows, `AutoPlay`, `BackColor` and the clicks.
- [x] `DllGetClassObject` returns a class factory; its objects are late-bound
      (IDispatch) controls built from the member table, without the WFC
      evaluator (`include/wfc/ocx/class_factory.hpp`, tested by
      `wfc_check_create`). Their rules are listed below.
- [x] Behaviour moves into the library: UpDown first. `updown.hpp` holds the
      rules (steps, Wrap, the position of the arrows, Min, Max and Value,
      error 380); the evaluator and the COM object both use it
      (`class_factory.hpp` takes a `Behaviour` per class). Tested by
      `updown_test` and, through COM, by `mscomctl2_dll_test`.
- [x] Events through COM: a control offers a connection point
      (`IConnectionPointContainer`); an UpDown raises `Change` to an advised
      sink when Value is set (tested with a C sink).
- [ ] UpDown `UpClick`/`DownClick` (they come from the window, which a COM
      object does not have yet) and the buddy through COM.
- [x] MonthView behaviour in the library (`monthview.hpp`: calendar
      arithmetic, the range, selection and MultiSelect rules, the parts of
      Value, VisibleDays, Week, bold days). The evaluator and the COM object
      use it; `class_factory.hpp` passes the index of a parameterized
      property (`DayBold(date)`). Tested by `monthview_test` and through COM.
- [ ] MonthView events and the user's selection through COM (they come from
      the window).
- [x] DTPicker behaviour in the library (`dtpicker.hpp`: the date and time,
      the range, Null with CheckBox, the parts of Value; the calendar
      arithmetic moved to `calendar.hpp`, shared with MonthView). The
      evaluator and the COM object use it; as in Visual Basic 6 setting the
      date raises no `Change`. Tested by `dtpicker_test` and through COM.
- [ ] DTPicker callback fields, the drop-down calendar and the check box
      click through COM (they come from the window).
- [x] FlatScrollBar behaviour in the library (`scrollbar.hpp`: Min may be
      above Max, Value inside the range or error 380, the position the user
      moves to, SmallChange and LargeChange steps). The evaluator uses it for
      the intrinsic HScrollBar and VScrollBar as well; the COM object keeps
      the properties and raises `Change`. Tested by `scrollbar_test` and
      through COM.
- [ ] Animation behaviour (a COM object has no window to play in; its errors
      could move), then wfc-mscomctl, wfc-comdlg32 and wfc-mswinsck.

## 0.8: Microsoft ids verified

- [x] The class ids and ProgIDs come from the installed component's type
      library.
- [x] The class ids, ProgIDs and server of every class match the registration
      of the installed component (`scripts/Test-MicrosoftIds.ps1`).
- [ ] Registration over the Microsoft ids tested against the real component
      (the round trip is tested in the current user's registry only).
- [ ] A program built against the Microsoft type library loads this library.

## 0.9: behaviour parity, 1.0: Microsoft parity

- [ ] Every member of [COMPATIBILITY.md](COMPATIBILITY.md) done or not
      applicable, each with a test; differences documented.
- [ ] Version takes the Microsoft version number; signed release and package.

## Platform track

- [x] Windows x86, x64, ARM64 (MSVC) passing in CI.
- [ ] Linux x86, x64 and ARM through Winelib (`cmake/winelib.cmake`).
- [ ] WebAssembly with Emscripten: the member table and its page
      (`web/index.html`).

## Toolchain track

- [ ] Built with WFC's own C++ compiler and C++ library (neither exists yet).

## WSP track

- [x] WSP baseline (see [docs/WSP-ADOPTION.md](docs/WSP-ADOPTION.md)).
- [x] The `wsp` submodule (pinned like the other libraries).
- [x] 80-column source style, clang-format and gersemi, checked by
      `scripts/Invoke-Lint.ps1` and a blocking CI job.
- [x] Requirements `REQ-NNNN`, test cases `TC-NNNN` and the traceability check
      (`requirements/`, `tests/`, `docs/id-map.md`).
