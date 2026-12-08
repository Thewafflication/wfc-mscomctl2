# MonthView year-boundary probe

On 2026-12-05, the installed Microsoft MSCOMCT2.OCX 6.00.8177 ran in a
WinForms ActiveX host under 32-bit Windows PowerShell 5.1. Its SHA-256
was `8204B2913504C9C921B551D2B028C0171FE11C3EE38DB788517830987BA5B126`.
The machine ran Windows 11 build 26300.9974 with en-US regional settings.
The comparison used standalone WFC COM from the x64 Debug build of
`3f05324`, loaded directly through its class factory.

The script resets `Value` for each case to one of five dates around
January 1 in 2021 or 2024, with `StartOfWeek` set to Sunday (1) or Monday
(2). It records the initial `Week`, then the selected date, week number
and Automation error after each operation. A `Read` row has no write.
All 220 rows matched [the captured Microsoft results](microsoft.csv).
The 80 writes of out-of-range numbers returned error 380 and preserved
the selection in both controls.

- With a Monday start, January 1, 2021 reads as week 53. Writing
  `DayOfWeek = 1` selects December 27, 2020, which reads as week 52.
- December 31, 2023 reads as week 1 with a Sunday start and week 52 with
  a Monday start. With a Sunday start, writing `Week = 53` selects
  December 29, 2024, which reads back as week 1.

## Reproduce

Run from the library root. The Microsoft MonthView class must be
registered in the 32-bit registry, and the standalone x64 Debug shared
build must already exist.

```powershell
$probe = (Resolve-Path evidence/monthview-year-boundary/Measure-MonthView.ps1).Path
$ocx = (Resolve-Path out/build-shared/Debug/mscomct2.ocx).Path
$reference = & "$env:windir/SysWOW64/WindowsPowerShell/v1.0/powershell.exe" `
    -NoProfile -STA -Command "& '$probe' | ConvertTo-Csv -NoTypeInformation"
$standalone = & "$env:windir/System32/WindowsPowerShell/v1.0/powershell.exe" `
    -NoProfile -STA -Command "& '$probe' -WfcOcx '$ocx' | ConvertTo-Csv -NoTypeInformation"
$recorded = Get-Content evidence/monthview-year-boundary/microsoft.csv
if ($reference.Count -ne 221 -or $standalone.Count -ne 221) {
    throw 'Expected a CSV header and 220 results per run.'
}
Compare-Object $recorded $reference -SyncWindow 0
Compare-Object $recorded $standalone -SyncWindow 0
```

Both comparisons produce no output when the runs reproduce the archive.
