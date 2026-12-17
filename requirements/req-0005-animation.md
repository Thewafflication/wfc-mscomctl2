# REQ-0005 — Animation control (`MSComCtl2.Animation`)

**Content type:** Project requirement

**Status:** Proposed (playback, errors and mouse measured with Visual Basic 6:
`evidence/reference/control-probe-10` of WFC)

## Statement

- **Class.** `Begin MSComCtl2.Animation` forms (and `Dim a As
  MSComCtl2.Animation`) resolve to a native control; no OCX is needed. Every
  member of the type library of the installed component exists.
- **Open.** `Open(file)` loads an AVI clip and lets go of the one before, even
  when the new one does not open. No name raises 52 ("Bad file name or
  number"), a file that does not exist 53 ("File not found"), and a file the
  control cannot show 35752 ("Unable to open AVI file"). With `AutoPlay` True the
  clip starts at once.
- **Play.** `Play(RepeatCount, StartFrame, EndFrame)` starts the loaded clip
  (repeat -1, the default, repeats for ever; frames count from 0 and an end of
  -1 is the last). Without a clip it raises 35755 ("Must open AVI file first").
  A repeat or an end below -1 and a start below 0 raise 380; Null and text that
  is no number raise 13. An Empty argument is 0.
- **Stop and Close.** `Stop` halts the clip; while `AutoPlay` is True it raises
  35759 and the clip goes on. `Close` unloads the file. Without a clip both do
  nothing.
- **AutoPlay.** With a clip loaded, a change to True plays it from its first
  frame and a change to False goes back to that frame and stops. Writing the
  value it has does nothing.
- **Appearance.** Without `Center` the window takes the size of the clip, which
  `Width` and `Height` do not tell. `BackColor` shows around the clip from the
  next `Open` on. `Center` centres the clip in the control; `BackStyle` 0 draws
  it with a transparent background. They are set at design time: a write at run
  time raises 382. They default to False and 0, as in VB6.
- **Events.** Every mouse button raises `MouseDown`, `MouseUp` and `Click`. The
  second press of a double click raises `DblClick` alone.
- **Win32 host.** The control is the system animation control
  (`SysAnimate32`) with `ACS_CENTER` and `ACS_TRANSPARENT` from the properties
  and `ACS_TIMER`, so that stopping a clip never waits for a thread;
  `Open`, `Play`, `Stop` and `Close` send `ACM_OPEN`, `ACM_PLAY` and `ACM_STOP`.

## Known limits

The system animation control plays uncompressed and run-length-encoded clips
only, as in VB6; other compressions raise 35752.

The first time a clip is closed, the window of the original shrinks to nothing;
after later closes it keeps its size and shows `BackColor`. WFC always does the
latter (8 of the 131 answers of `control-probe-10`).

A COM object of `mscomct2.ocx` outside WFC has no window. It keeps the
properties, and plays nothing.

## Verification

Method: automated test, and demonstration through the example.

- [TC-0012](../tests/tc-0012-corpus-animation.tex): corpus
  `217-mscomctl2-animation` (defaults, `Open` errors, `Play`/`Stop`/`Close`,
  `AutoPlay`, `Click`, `DblClick`).
- WFC's `TC-MP0010-control-probe-10-interpret` and `-native`: 131 answers of
  Visual Basic 6 about files, arguments, `AutoPlay`, colors, sizes and clicks.
- Demonstration: `examples/animation`.

## Relationships

Related: REQ-0006 (the member table), REQ-0007 (the shared library).
