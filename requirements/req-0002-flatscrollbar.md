# REQ-0002 — FlatScrollBar control (`MSComCtl2.FlatScrollBar`)

**Content type:** Project requirement

**Status:** Proposed (no VB6 reference probe; behavior follows the documented
control and the intrinsic scroll bars)

## Statement

- **Class.** `Begin MSComCtl2.FlatScrollBar` forms (and `Dim f As
  MSComCtl2.FlatScrollBar`) resolve to a native control; no OCX is needed. Every
  member of the type library of the installed component exists.
- **Scroll bar behaviour.** The control behaves as the intrinsic `HScrollBar`
  and `VScrollBar` (WFC REQ-0154 and the form-scroll-bar tests): `Value` is the
  default property and must lie between `Min` and `Max` (error 380 "Invalid
  property value" otherwise; `Min` may be above `Max`); `Change` is raised when
  `Value` changes; the user dragging the thumb raises `Scroll` and `Change`, a
  click on an arrow or in the track changes `Value` by `SmallChange` or
  `LargeChange` and raises `Change`.
- **COM dispatch.** `Value` and `_Value` (dispatch ID 0) share the same
  value. The range and step properties use 16-bit `Integer` values.
  A numeric input outside that type raises overflow (error 6).
- **Defaults.** `Min` 0, `Max` 32767, `Value` 0, `LargeChange` 1,
  `SmallChange` 1, `Orientation` 1 (`cc2OrientationHorizontal`), `Appearance` 1
  (`fsbFlat`), `Arrows` 0 (both), measured from MSCOMCT2.OCX.
- **Orientation.** 1 gives a horizontal bar, 0 a vertical one. The text host
  keeps the direction the control was created with.
- **Win32 host.** The bar fills the control and is drawn as MSCOMCT2.OCX draws
  it (compared by picture): square arrows of the system's size, a dotted track
  and a thumb of track * `LargeChange` / (range + 1). `Appearance` 0 draws
  it in relief, 1 flat and 2 flat with the part under the pointer raised;
  `Arrows` 1 enables only the left or upper arrow, 2 only the right or lower
  one, and other values raise error 380. The arrow and page keys move it.
- **Scripts.** `scroll <control> <value>` (the thumb is dragged to the value)
  and `scrollby <control> <amount>` stand for the user.

## Verification

Method: automated test, and demonstration through the example.

- [TC-0003](../tests/tc-0003-scrollbar-model.tex): the model of the scroll
  bar (defaults, range, steps, a reversed range).
- [TC-0008](../tests/tc-0008-corpus-flatscrollbar.tex): corpus
  `212-mscomctl2-flatscrollbar`.
- [TC-0006](../tests/tc-0006-dll.tex): a FlatScrollBar made through COM in
  the shared build.
- Demonstration: `examples/flatscrollbar`.

## Relationships

Related: REQ-0006 (the member table), REQ-0007 (the shared library). The
intrinsic scroll bars are specified in the WFC repository (WFC REQ-0154).
