# wfc-mscomctl2: compatibility completion plan

**Status:** Proposed; baseline 2026-12-03. **Version:** 0.6.6.

**Reference target:** MSCOMCT2.OCX 6.00.8177.

## Baseline and scope

The library has type tables for five controls with 214 members and 63 events.
All five have evaluator implementations. The archived VB6 property probe
provides comparison data for M2.1.

This plan defines proposed work, not a claim that compatibility has been
measured. Scope changes and variances require the relevant owner decision.
The library version and release schedule are not changed by this plan.

## Milestones and increments

Complete increments in order within a milestone; milestones may overlap when
their dependencies and files permit. Each increment produces a reviewable
change with requirements, tests and evidence updated together.

### M1: Surface and baseline

- [x] **M1.1** Reconcile the README and factory claims against implementation,
  corpus and DLL tests.
- [ ] **M1.2** Inventory each control member, event, persistence and hosting
  path with evidence.
- [x] **M1.3** Record versioned reference component and classify unknown or
  partial behavior.

**Progress:** See the [M1 evidence inventory](M1-EVIDENCE.md). The remaining
unchecked work and scope decisions are open.

**Exit:** All increments have linked evidence or an explicitly approved
variance; the milestone status and remaining work are recorded.

### M2: Reference probes

- [ ] **M2.1** Compare defaults, error paths, event ordering and appearance
  for all five controls.
- [x] **M2.2** Probe UpDown buddies, DTPicker callbacks and Animation playback
  with repeatable fixtures (WFC's `control-probe-8` for buddies and callbacks,
  `control-probe-10` for Animation).
- [ ] **M2.3** Publish differences and add a regression test for every
  confirmed defect.

**Progress:** Standalone UpDown checks `Increment` against the archived
property probe (REQ-0001 and TC-0006). The click model covers numeric limits
in TC-0002. Standalone MonthView checks three week properties (REQ-0003
and TC-0006). DTPicker's initial date and Format range are measured and
verified through TC-0006. The
[year-boundary probe](evidence/monthview-year-boundary/README.md) matched
Microsoft and standalone COM for all 220 observations. The broader
property, event and appearance comparison is open.

**Exit:** All increments have linked evidence or an explicitly approved
variance; the milestone status and remaining work are recorded.

### M3: Control completion

- [x] **M3.1** Implement flat FlatScrollBar drawing and several MonthView
  months.
- [x] **M3.2** Close remaining buddy, callback, animation and input gaps
  established by probes. The buddy and callback gaps are closed, and so are
  MonthView's selection errors, the range of `GetDayBold` and its events (WFC's
  `control-probe-9`) and the errors, playback and clicks of Animation
  (`control-probe-10`). What still differs is listed under the known limits of
  the requirements.
- [ ] **M3.3** Validate each increment through its requirement, WFC corpus and
  GUI fixtures.

**Exit:** All increments have linked evidence or an explicitly approved
variance; the milestone status and remaining work are recorded.

### M4: COM interoperability

- [ ] **M4.1** Verify activation, identifiers and registration restoration.
- [ ] **M4.2** Test a Microsoft-typelib client and event delivery in supported
  hosts.
- [ ] **M4.3** Record foreign-container and platform boundaries as explicit
  decisions.

**Exit:** All increments have linked evidence or an explicitly approved
variance; the milestone status and remaining work are recorded.

### M5: Release readiness

- [ ] **M5.1** Disposition each in-scope matrix row and reconcile
  compatibility documentation.
- [ ] **M5.2** Collect x64 local and x86/ARM64 CI results and package
  evidence.
- [ ] **M5.3** Publish traceability and release readiness for the approved
  scope.

**Exit:** All increments have linked evidence or an explicitly approved
variance; the milestone status and remaining work are recorded.

## Verification and completion gate

- Every in-scope requirement has a status and linked test or reference
  evidence; unknowns and unsupported behavior are not counted as passing.
- Record reference component, environment, expected and actual behavior,
  and a disposition for each difference. Update compatibility documentation
  in the same increment as behavior or evidence changes.
- Run the library commit gate and x64 verification locally; use CI for x86
  and ARM64. Validate standalone and WFC integration when each is claimed.
- Record approved exclusions, platform results, package verification and
  release readiness before declaring the agreed scope complete.

## Dependencies and decisions

Reference systems, test fixtures, provider availability and any foreign
client or host support must be identified before their corresponding
increments can close. Existing approved WFC deferrals remain in force.
Library changes that require WFC integration are coordinated separately;
this plan does not authorize changes to the parent WFC repository.
