# DEV-01.7 · Execution and acceptance plan

**Only active implementation scope · 2026-12-07 · REQUIRES FIXES**

The [master roadmap](../architecture/roadmap-pre-dotnet.md) controls priorities.
This plan applies proposal v0.1 to the [010 evidence](../sdk/artestdev-dev01-7.md)
and the [original delivery requirements](artestdev-roadmap.md). It covers the
authoring-only Windows x64 SDK, installer and first use through Integrate to
ARTestCLI. The owner decides acceptance. A successful integration does not
run a Test plan.

### Current execution record

The [candidate record](../sdk/artestdev-dev01-7.md) identifies 014 as the
current evaluation package. Retain 010 through 013 as historical evidence.
**Residual MSBuild processes: closed in ARTestDev for candidate 014.** Fix
`44f3c7de3e716b8486577538e7dd2a398b636812` passed the native integration
cases with Insiders x86 and the Stable x64 control, including the auxiliary
driver. The [candidate record](../sdk/artestdev-dev01-7.md#current-candidate-014)
records the paired evaluations, process audit and regression test. Bind the
pending installer and first-use checks to the 014 MSI digest.

**Python timeout on D: investigation complete, historical failure not reproduced.**
On 2026-12-09 at `9cf133d`, the offline Community Stable comparison ran
`C01PythonCommandWrapsNativeLostAcknowledgement` six times per volume. All
12 XML results passed. Debug case durations were 5.772–6.933 s on D: and
6.224–7.377 s on C: across existing, freshly prepared and reused environments.
The single Release controls took 1.741 s and 2.063 s respectively. Separate
Debug CLI traces measured 4.434 s (D:) and 4.961 s (C:) for the two environment
validations combined, using the Engine's phase clocks. Each trace recorded one
attempt, the expected lost acknowledgement and completed cleanup.

Local evidence: `artifacts/acceptance/dev017-python-dac695/pye40b3bb/`
(`resultados.csv`, individual XMLs, `inputs.csv`, `fases-D.log`, `fases-C.log`).
Retain the original 013 timeout and the separate 27.333 s passing Debug run
on D:. Exclude the four setup permission failures in `pybb3ba50` from timing
comparisons. The diagnostic now regenerates the test packages under the
executing account and verifies their hashes against the environment receipts.
Preserve eager activation, integrity checks and `Wait(30000)`. Revisit if a
session trace shows the host wait expiring again. The historical cause remains
undetermined.

On 2026-12-08 the owner authorized the bounded simplification of generated
paths and names. Verify the shorter native schema paths against the original
long roots, old packages and SDK reassociation. Keep full IDs and the Engine
unchanged. The original baseline below records
the starting point, including failed runs. Its observation form must never
be used unchanged for a later MSI.

**Windows catalog paths — boundary reproduced on 2026-12-09.** The official
Community Stable x64 Debug and Release CLIs from `artifacts/of0ff25/` each
ran `extensions validate` on the same 12 native catalogs retained from the
013 comparison. The schema and DLL hashes matched the baseline in every case.
Each build accepted all six paths tested at 245–259 characters and rejected
all six tested at 260–274 with exit 6 and `EXTENSION_CATALOG_EXCEPTION` in
`weakly_canonical`. Length here counts the absolute path to the schema file.
On identical roots, shortening the driver filename moved one case from 273 to
259 (accepted) and another from 274 to 260 (still rejected).

The existing external 014 run passed all three C++ and three Python variants.
Its committed registration journals put the longest candidate schema path in
each case at 230–238 characters. These measurements cover the temporary
catalog used during registration, which can be deeper than the final catalog.
The external run used the ZIP and descriptor hashes recorded for 014. Local
evidence is in `artifacts/acceptance/paths-014-bf933f3/` (individual CLI
reports, `matrix.csv`, `binaries.csv`, `kit.csv` and `journeys.csv`).

The shortened names cover the tested 014 layouts. General long-path support
in the Engine catalog remains open. Proceed with the pending 014 installer
and first-use checks. If integration fails at a required location, record
the full failing schema path and diagnostic and keep that case open.

### Starting point

- Base `91b69e5` plus recorded local changes. Candidate 010 is the investigation
  baseline, not a release. Keep 008 installed and retain the 009/010 attempts.
  The existing 010 index describes its original snapshot, including documentation.
  Keep it immutable when documentation or code changes.
- 010 matched 64 files across SDK, ZIP and MSI. That was static inspection.
  The guard refused maintenance on 008. The isolated profile had no preference
  key. These results do not establish installation or preservation of populated settings.
- The initial C++ test passed driver-only and driver-command. Command-only failed
  while building its supporting driver. A separate control passed once. The
  local test directory did not satisfy the external checkout isolation gate.
- Standalone ARTestDev builds passed. Both root builds were blocked. 263 tests
  passed with 31 disabled per configuration on earlier executables. The frozen
  consumer passed 8/8 per cell. Neither run certifies a fresh build. CPython
  3.13 x64 was inaccessible and human first use has not been observed.

### Execution order

The maintainer runs steps 1–5 with existing tooling. A separate participant and
observer perform step 6. The owner decides step 7. Keep failed attempts and
advance only on evidence for the same candidate. A blocked prerequisite can be
investigated independently without starting another feature.

| Step | Work and risk control | Deliverable and pass condition |
| --- | --- | --- |
| 1. Isolate and identify | Verify the 010 bindings. Record compiler, MSBuild host, x64 target, Qt, Python, writable temporary directories and prepared dependency cache. Keep existing installations and profiles untouched. | Environment record and hashes. Identify a disposable Windows x64 machine with two local drives for MSI tests. Flag inaccessible prerequisites individually. |
| 2. Resolve the native failure | Reproduce the failing auxiliary driver build. Trace root exit, job membership, images and exit timing. Compare hosts under controlled conditions. Fix only a demonstrated cause. No blanket allowlist, blind retry, hidden child or disabled project tracking. | Reproducer, before/after logs and regression. Run all three C++ variants and repeat the previously failing path under the same conditions. Require zero active processes at completion, rejection of unknown tails and preserved outputs on failure. Record any unresolved recurrence as a failure. |
| 3. Build and verify | Run the root commands below sequentially. Build ARTestDev separately. Run association, GUI, publication, cancellation, recovery and integration checks. Run the supported prepared Python path explicitly. | Fresh logs for both configurations, ABI, Core and thin-host checks, Google Test with matching XML/HTML, disabled cases disclosed, SDK boundaries and unchanged frozen 0.2.1 Release consumer against both Engines. Retain Python worker and integration evidence separately. No substitutions with previous outputs. |
| 4. Bind the candidate | If delivered inputs change, generate a new **separate** candidate using the existing SDK and installer packaging scripts. Never overwrite earlier packages. Record source revision and local changes, tools, binaries, descriptor, ZIP and MSI. | One SHA-256 index linking the exact tested payload and reports. Match full inventories including required tools and notices. Exclude CLI/Engine, interpreter, prepared environments and unrelated outputs. Revalidate affected checks after any change. |
| 5. Prove distribution | Use the external and lifecycle procedures below. Record install UI separately from silent tests. Stop on unknown files, uncertain ownership, profile drift or a registered product. | External C++ and Python matrix plus two-drive lifecycle logs, visual observations and verified preservation. No failures, untested required cells or data loss. |
| 6. Observe first use | An engineer unfamiliar with internals uses the exact installer, FIRST_USE.md and IDE after disclosed manual setup. Observe installation, Generate → Edit → Integrate to ARTestCLI for both languages. Build C++ in Visual Studio. Python prepares during Integrate. | Record MSI digest, environment, steps, times, identifiable source edit, selected target, confirmed revision and all assistance in each language. Required intervention, shell use or internal JSON edits block acceptance until corrected and observed again. |
| 7. Decide | Review the [separate preference decision](dev01-7-preferences.md), present-state checks, exact candidate and all failures. | Dated verdict with evidence links, exclusions and limitations. No unresolved blocker in scope. Only explicit owner acceptance closes DEV-01.7. Stop there. |

### Reproduction and test matrix

Run from the repository root with the documented prerequisites in [TESTING.md](../../TESTING.md).

```powershell
.\scripts\build.ps1 -Configuration Debug -Platform x64
.\scripts\build.ps1 -Configuration Release -Platform x64
```

- Use `scripts/test-python-runtime.ps1` with a prepared Python root per
  configuration. A helper interpreter or disabled cases cannot certify this path.
  Keep the frozen consumer unmodified. Record unrelated phase-wide C-02, C-05
  through C-07 and D4.4 evidence separately from the DEV-01.7 verdict.
- Run `scripts/test-authoring-sdk-external.ps1` outside the checkout with
  the extracted ZIP, a read-only SDK, another working directory, spaces and
  external projects. Test driver-only, command-only and both in each language.
  Prove C++ without Python and Python 3.13 x64 without MSBuild. Exercise missing
  prerequisites, wrong target, stale outputs, repeat, update, failure and multiple
  projects sharing one CLI. Create/open/edit must work without an installed CLI.
  No PowerShell descendants in the user journey, automatic Test plan, downloads
  or dependency installation.
- Run `scripts/test-authoring-installer.ps1` only on a clean disposable host.
  Use C: and another drive with spaces. Establish known test settings outside
  the harness. Check occupied destination rejection, installation, repeat and
  removal of the test-owned installation only. Verify projects, unknown files
  and settings before/after. Preserve MSI logs, `preferences.json` and successful
  `results.json` only after the final checks. A refusal is not a lifecycle pass.
- Store new evidence under a distinct ignored acceptance directory. Keep the
  [existing candidate record](../sdk/artestdev-dev01-7.md) and the original
  010 evidence at `artifacts/acceptance/dev017-consolidation-91b69e5/final/`.
  Use a copy of its observation form with the actual candidate ID and MSI hash.
  Never commit generated artifacts or completed manual evidence.

### Decision rule

A failing supported path requires correction. A missing test, environment,
participant or owner decision leaves the corresponding item pending. Report
technical readiness separately from acceptance. Even after acceptance, C-03
requires a new handoff. No new features, Engine changes, public contracts,
physical instruments, .NET, Studio, Agent integration or Linux port are included.
