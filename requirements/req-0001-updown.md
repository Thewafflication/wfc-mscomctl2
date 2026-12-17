# REQ-0001 — UpDown control (`MSComCtl2.UpDown`)

**Content type:** Project requirement

**Status:** Proposed. Clicks, the buddy and the properties are compared with
Visual Basic 6 (`control-probe-2` and `control-probe-8` in WFC's
`evidence/reference`).

## Statement

- **Class.** `Begin MSComCtl2.UpDown` forms (and `Dim u As MSComCtl2.UpDown`)
  resolve to a native control; no OCX is needed. The `Object=` line of
  `mscomct2.ocx` is accepted. Every member of the type library of the
  installed component exists (`src/mscomctl2_tables.cpp`).
- **Defaults.** `Min` 0, `Max` 10, `Value` 0, `Increment` 1, `Wrap` False,
  `Orientation` 0 (`cc2OrientationVertical`), `Acceleration` 0, `AutoBuddy` and
  `SyncBuddy` False. `Value` is the default property.
- **Range.** `Value` outside `Min` to `Max` raises 380 ("Invalid property
  value"). Bound writes accept `Min` above `Max`. Narrowing an ordered
  range brings `Value` inside it. Standalone COM accepts `Increment` zero
  and raises 380 for a negative `Increment`, preserving the previous value.
- **Change.** `Change` is raised by every write of `Value`, also of the same
  value, by a write of `Min` or `Max` that moves `Value`, and by an arrow.
- **Clicks.** An arrow steps when it is pressed, with `Change`, and raises
  `UpClick` or `DownClick` when it is let go. While it is held down it steps
  again and again. The up arrow goes towards `Max`, the down arrow towards
  `Min`, also when `Max` is below `Min`. From a multiple of `Increment` the step
  is `Increment`; from another `Value` it is larger by `Increment` less the
  remainder of `Value` (counting up), or by the remainder (counting down). A
  step past the end stops there. From the end itself `Wrap` goes round to the
  other end; without it `Value` stays, and `Change` is raised all the same.
  With an `Increment` of 0 or an empty range there is the Click event only.
- **Buddy.** `BuddyControl` is set to a control or to its name and reads as its
  name (an empty string without one). An unknown name or another value is 380;
  Nothing detaches the buddy. `BuddyProperty` is set to the name of a property
  the buddy has (else 380) and reads as an empty string; without it, and for a
  dispatch id in a form file, the buddy's default property is used. Without a
  buddy `SyncBuddy` True and `BuddyProperty` are error 35754.
- **AutoBuddy.** True takes the control before the UpDown in the tab order as
  the buddy, or the one after it when there is none (35756 when there is no
  other control). Setting `BuddyControl` makes `AutoBuddy` False; `AutoBuddy`
  False detaches the buddy.
- **Synchronizing.** While `SyncBuddy` is True the buddy's property is set to
  every new `Value`. Reading `Value` never reads the buddy. An arrow starts
  from the buddy's value as a Long, kept inside the range; 0 when it is no
  number.
- **Place.** A buddy attached at run time gives 17 pixels of its width to the
  UpDown, which takes its height, at the right (`Alignment` 1) or the left (0)
  side. `Alignment` may be changed at run time; another value is 380. When they
  part, both get their sizes back. Moving the buddy does not move the UpDown.
- **Win32 host.** The control is a system up-down control
  (`msctls_updown32`), vertical or horizontal (`Orientation` 1,
  set at design time: a write at run time raises 382), with the range,
  the position, `Wrap` and `Increment` of the model; an arrow runs the same
  handling as the scripted `ui <control> up|down`.
- **Scripts.** `ui <form>.<control> up` and `ui <form>.<control> down` stand for
  a click on an arrow.

## Known limits

`Acceleration` is stored and not used. A form file has both controls where the
designer left them; that they stay there, and that a synchronized buddy gets
`Value` when the form loads, is assumed. A COM object outside a form has no
buddy and no Click events.

## Verification

Method: automated test, and demonstration through the example.

- [TC-0002](../tests/tc-0002-updown-model.tex): the model of the UpDown
  (arrow steps, `Wrap`, `Increment`, range rules).
- [TC-0007](../tests/tc-0007-corpus-updown.tex): corpus
  `211-mscomctl2-updown` (properties, range errors, clicks, wrap and the
  event order).
- [TC-0009](../tests/tc-0009-corpus-updown-buddy.tex): corpus
  `213-mscomctl2-updown-buddy` (the buddy).
- [TC-0006](../tests/tc-0006-dll.tex): an UpDown made through COM in the
  shared build. The `Increment` and range checks use WFC's archived
  `evidence/reference/control-probe-2/vb6-reference.txt`.
- Demonstration: `examples/updown` shows both orientations.

## Relationships

Related: REQ-0006 (the member table), REQ-0007 (the shared library).
