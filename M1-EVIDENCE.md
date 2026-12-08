# wfc-mscomctl2: M1 evidence inventory

**Status:** In progress; source and documentation review, 2026-12-03.

## Scope and evidence

The target is MSCOMCT2.OCX 6.00.8177. The captured MSComCtl2 2.0 library
has ID `{86CF1D34-0C5F-11D2-A9FC-0000F8754DA1}`. The installed x86
binary recorded in the capture has SHA-256
`8204B2913504C9C921B551D2B028C0171FE11C3EE38DB788517830987BA5B126`.
The generated table records the digest of the reference JSON.

Five classes, 214 members and 63
events are listed in [COMPATIBILITY.md](COMPATIBILITY.md). All five have WFC
evaluator behavior. The DLL factory provides COM models for UpDown,
FlatScrollBar, MonthView and DTPicker. Animation uses generic dispatch
storage. FlatScrollBar flat drawing, multiple MonthView months and
Microsoft runtime comparisons remain open.

TC-0006 checks that FlatScrollBar, MonthView and DTPicker share `Value`
with the captured default member (dispatch ID 0). The DLL test also
checks FlatScrollBar's `VT_I2` range properties and overflow behavior.

WFC's `evidence/reference/control-probe-2/vb6-reference.txt` provides
property results for the five classes. TC-0006 uses it for UpDown `Increment`
and MonthView `DayOfWeek`, `StartOfWeek` and `Week` types and validation.
A separate [MonthView year-boundary probe](evidence/monthview-year-boundary/README.md)
records 220 matching observations for the Microsoft control and standalone
COM. The broader comparison is tracked in M2.

## Requirement inventory

This list identifies existing records, not a claim of reference parity.
Test IDs are those named in each record; consult its verification section
for scope and the test index for actual execution paths.

| Requirement | Subject | Test IDs named in record |
| --- | --- | --- |
| [REQ-0001](requirements/req-0001-updown.md) | UpDown control (`MSComCtl2.UpDown`) | TC-0002, TC-0006, TC-0007, TC-0009, tc-0002, tc-0006, tc-0007, tc-0009 |
| [REQ-0002](requirements/req-0002-flatscrollbar.md) | FlatScrollBar control (`MSComCtl2.FlatScrollBar`) | TC-0003, TC-0006, TC-0008, tc-0003, tc-0006, tc-0008 |
| [REQ-0003](requirements/req-0003-monthview.md) | MonthView control (`MSComCtl2.MonthView`) | TC-0004, TC-0006, TC-0010, TC-0013, TC-0015, TC-0016, tc-0004, tc-0006, tc-0010, tc-0013, tc-0015, tc-0016 |
| [REQ-0004](requirements/req-0004-dtpicker.md) | DTPicker control (`MSComCtl2.DTPicker`) | TC-0005, TC-0006, TC-0011, TC-0014, TC-0016, tc-0005, tc-0006, tc-0011, tc-0014, tc-0016 |
| [REQ-0005](requirements/req-0005-animation.md) | Animation control (`MSComCtl2.Animation`) | TC-0012, tc-0012 |
| [REQ-0006](requirements/req-0006-member-table.md) | Member table of the type library | TC-0001, tc-0001 |
| [REQ-0007](requirements/req-0007-shared-library.md) | Shared library as a COM server | TC-0006, tc-0006 |

## Remaining M1 work

Complete the member-level and behavior-level matrix, identify reference
fixtures and environment details, and resolve scope decisions in the
[completion plan](COMPLETION-PLAN.md). A test ID in this inventory identifies
an existing test; it does not imply that all associated behavior is verified.
