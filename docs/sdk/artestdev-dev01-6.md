# DEV-01.6 — Validation and explicit Test plan execution

Candidate **with the authorized Python startup correction, verified in Debug and
Release**, based on `138717eaba5023bba393a5e0a7b31ce2a5593833`. This delivery record
preceded acceptance; see the Architect closure below. DEV-01.5 and previous stages
remain ACCEPTED. This unit does not start DEV-01.7.

## Usage

1. Open the project. In **Project → Run Test plan**, select a Test plan file and
   an ARTestCLI profile previously configured through Integrate.
2. The default mode is **Integrated revision**: it uses registered code even if
   sources were edited. **Local sources** is an explicit choice: it prepares/reuses
   Python or checks the existing C++ Build, then composes a private catalog that
   preserves the destination's other packages. Stale C++ requires Build in Visual
   Studio; it never rebuilds automatically.
3. Select Debug/Release for C++ sources and the supervisor limit (1–30 minutes,
   initially 5). Click **Validate offline**. CLI, mode, revision and Test plan
   SHA-256 are displayed. The installed CLI validates the catalog and compiles
   offline. Rejection prevents execution.
4. After **VALIDATED OFFLINE**, click **Execute validated Test plan** or **Cancel**.
   Validation expires after ten minutes without authorization. Destination and
   inputs remain locked during that wait; changing selection requires cancellation
   and validation again.
5. Review status, Engine summary, uncertainty, full diagnostics and evidence path.
   Context-menu **Clear** only removes visible messages. It preserves operation,
   controls, result, summary and files; subsequent messages still appear.

The selector uses the exact bytes of the selected file. It does not design or
transform the Test plan, substitute paths or apply `planBindings` from another
local file. A copy already materialized by the existing flow can be selected like
any other Test plan. The displayed revision identifies extension code; the Test
plan is identified separately by SHA-256.

## Orchestration and limits

`TestPlanDialog` starts operations only through explicit buttons. `TestPlanService`
works outside the UI thread and reuses `RegistrationStore` profiles/locks,
`PreparationService`, `NativeService` and `TreeProcess`. It directly invokes the
selected CLI's `extensions validate`, `compile` and `extension-run`. It does not
interpret or execute steps. The authorized private Engine correction is described
below; Core, public SDK, ABI/API/IPC, formats and sequencer policy are unchanged.

Integrated revision requires matching registration and inventory. Local mode copies
other owners' packages and the project's package into an isolated catalog, keeping
Python receipts at their original paths. It does not publish catalog, associations
or profile, recover transactions automatically, or silently switch modes. A pending
journal directs the user to Integrate.

Both CLI invocations use the same Test plan copy. Win32 read handles prevent ordinary
writes/renames of pinned files during validation and execution. Inventories are
verified again before execution, including catalog and environments; a topology
change aborts the attempt. Existing profile/destination locks exclude cooperating
writers and other operations on that destination until termination is observed.
As with existing compilation, this is neither protection against a malicious writer
nor a sandbox for trusted native extensions.

Python preparation and Build checks retain existing limits. Each CLI process retains
at most 1 MiB of output; offline checks have a 120 s limit. The external execution
limit differs from each step's timeout: it changes neither the document nor Engine
policy. If the supervisor cancels, reaches its deadline or exhausts output, it
requests process-tree termination. **This is not cooperative Engine cancellation or
proof of physical cleanup.** The reason, exit code and any available final result
are shown; without a result, no PASS is invented. Unconfirmed termination keeps
operation and destination locked until settlement is observed, even after the
first diagnostic.

The complete Engine JSON v2 result is preserved, including verdict, errors,
cancellation, timeout and step/attempt `outcome.indeterminate`. The GUI neither
retries nor continues executions. Engine retains its existing policy of no retry/
continuation after uncertainty. Another attempt requires another explicit action;
after uncertainty, the user is told to inspect before repeating.

Per-attempt evidence: `.artest/test-runs/<id>/inputs.json`, `catalog.txt`,
`compile.txt`, `execution.txt` when executed, and `result.json`, plus plan and
association copies. These are private outputs, without new public contracts.
Attempts are not deleted and no globally bounded retention is promised. Opening,
Generate, Edit, Integrate, recovery and closing never execute a Test plan. There is
no PowerShell/console in the GUI journey, Studio, .NET, installers or new dependencies
in this unit. Verification uses only simulators; it neither certifies hardware nor
prevents an explicitly selected Test plan from calling drivers in its installation.

## Authorized private Python correction

On 2026-09-30, the owner authorized corrections to `ManagedIntegrity.cpp`,
`FileIntegrity.cpp` and a private helper. Receipt entry #3 was
`Lib/site-packages/__pycache__/pythoncom.cpython-313.pyc` (267 physical path characters):
relative and contained, but `is_regular_file` returned false/Windows error 3.
The same file existed with an extended path; `weakly_canonical` removed the prefix.
All 8348 hashes in four receipts were verified without discrepancies. Original
diagnostics are retained in `python-inventory-diagnosis.json` and its probes.

`PrivatePath.h` converts ordinary drive/UNC paths to extended access and rejects
devices, streams and reserved names. `ManagedIntegrity.cpp` maintains consistent
extended representation for containment, duplicates, receipt exclusion and enumerated
inventory. It rejects reparse points before reading files and in environment/receipt
ancestors. `FileIntegrity.cpp` uses that access for hashing. SHA-256, per-thread CNG
provider and the maximum of eight workers are unchanged. Receipts, environments,
DEV-01.5 layout and global Windows settings are unchanged, as are contracts and
`--extensions` behavior.

`ManagedIntegrityTests.cpp` uses physical files and a receipt/launcher exceeding
300 characters. The old regression gives short-path PASS/long-path FAIL
(`integrity-red-Debug.xml`). All 20 new cases pass corrected gates: missing, modified,
additional, escaped, absolute and duplicate files and junctions, plus devices/streams
and drive/UNC normalization. UNC was checked lexically; no real network share is
certified.

## Authorized worker correction (2026-10-01)

The owner authorized importing `pywintypes` before `win32file` and `win32event` in
`source/ARTest.Python/artest_host/transport.py`. The comment explains that the
implicit `win32file` loader truncates the DLL path in long prepared environments.
The previously reviewed private Engine correction is unchanged.

`source/ARTest.Python/tests/test_transport_startup.py` creates independent processes
with the base interpreter and `-I -B -S`, checks that no modules are preloaded and
uses the real launcher setup. The negative control restores only the old order in
memory and must fail while importing pywintypes. The positive control uses production
transport. Paths are not shortened and environments are not edited. Historical Debug
and Release DLL paths have 264 characters. Final auditing repeats the test with
transport installed in new revisions, alongside full Engine/CLI matrix journeys.

`package.py sdk` regenerates the wheel with existing protoc. `StageDevelopment.ps1`
pins its new SHA-256; versions, dependencies and layout are unchanged. Resources
are generated in `artifacts/dev016-worker-final/wheels`, integration environments
in `artifacts/dev016-worker-final/runtime`, and staging in
`source/ARTestDev/build/dev016-worker-staging/{Debug,Release}`. The previous wheelhouse
is preserved. New wheel SHA-256:
`dda4863823389537f68ce40fce10c787af5d2ebc681585a0f749a0f0973e0cf9`.

The existing matrix creates new projects and revisions through Integrate and
PreparationService. Python driver-command and command-only use integrated revision
and local sources; command-only consumes another package's driver through the broker.
After source edits, integrated revision must retain 5/84 and local sources return
10/168; both modes check verdict FAIL and preservation of catalog, associations and
profile. Prior offline validation, explicit execution, C++, uncertainty without
retries, cancellation, timeout, overlaps and Clear are retained.

The first corrected-import matrix exposed a previously unreachable test expectation:
command-only expected 42 although its generated Test plan sets `factor: 2` and the
external driver returns 42. Only that assertion in `TestPlanTests.cpp` changes to 84;
the local assertion still requires twice that value (168). The plan and product
sources are unchanged. The initial attempt and prior test file are retained separately
from the final repetition. That Debug attempt ended with 23 PASS / 1 FAIL / 0 SKIP
(1781675 ms), with the sole failure being 84 versus 42; see
`worker-final/initial-expectation/matrix-Debug.txt`.

Auditing also found five `pythonEffects` cases selected the historical
`artifacts/python-c01-final` fixture through a fixed path. The test now accepts
`ARTEST_PYTHON_ROOT` and retains the previous value as fallback for other runners;
this candidate's runner explicitly selects `artifacts/dev016-worker-final/runtime`.
Product code and receipts are unchanged. The intermediate corrected-expectation
matrix (24 PASS / 0 FAIL / 0 SKIP, 1927758 ms) is retained in
`worker-final/before-fixture-selection`; its five cases using the historical worker
do not validate the new worker. The final matrix runs again with the new fixture
in both configurations.

`wheel-delta.json` verifies that the wheel changes only `artest_host/transport.py`
and `artest_python-0.2.1.dist-info/RECORD`.

The first supplementary Release CTest run passed 6/8 suites: the runner did not
set CLI for PreparationTests and its output file collided with UiTests. Only the
evidence runner was corrected (explicit variables and `ui-*.console.txt` output).
Initial results remain in `worker-final/runner-corrections`; they are not attributed
to the product or counted as final results.

## Final evidence

Exact directory:
`D:\GitHub\main\ARTestCLI\source\ARTestDev\build\dev016-evidence\worker-final`.
`candidate.json` there and the parent index link sources, resources, binaries,
staging, revisions and reports through SHA-256. `fixture-audit.json` identifies
each attempt and selected receipt, verifies complete inventories and requires SDK
and installed transport to match the new wheel. `preserved-before.json` and
`preserved-after.json` check 12 receipts and 25172 historical files, previous staging
and Engine integrity sources. `preserved-implementation.json` verifies the previous
candidate's 14 implementation files unchanged; guide, assertion and test fixture
selection are documented separately.

The final audit verifies 52 attempts, 52 requests and seven new receipts per
configuration, plus the two new Python integration receipts. Log/result copies are
in `attempts`/`requests`; `inventories` retains audited manifests and receipts.
Original environments remain at their paths.

Reproducible commands from the root (installed base Python; full paths in `run.ps1`
and `*.commands.txt` records):

```powershell
$e = 'source/ARTestDev/build/dev016-evidence/worker-final'
# resources.ps1 preserves the commands used to generate the wheel and wheelhouse.
& "$e/resources.ps1" -OutputRoot 'artifacts/dev016-worker-final/wheels'
& "$e/run.ps1" -Phase prepare -Configuration Debug
foreach ($cfg in 'Debug','Release') {
    & "$e/run.ps1" -Phase root -Configuration $cfg
    & "$e/run.ps1" -Phase gui -Configuration $cfg
    & "$e/run.ps1" -Phase matrix -Configuration $cfg
    & "$e/run.ps1" -Phase python -Configuration $cfg
    & "$e/run.ps1" -Phase ui -Configuration $cfg
}
```

`root` runs exactly `scripts/build.ps1 -Configuration Debug|Release -Platform x64`;
`python` runs `scripts/test-python-runtime.ps1` with the new PythonRoot. Preparation
uses only already available local wheels. Repeating preparation with different
inputs requires a new directory; never edit a receipt or reuse its path for different
inputs. `audit.py`, `preserve.py after` and `seal.py` complete auditing and the final
manifest using Python `-I -B`.

| New check | Debug | Release |
|---|---:|---:|
| Build, ABI/SDK/thin-host gates, GTest and XML/HTML reports | 263 PASS / 0 FAIL | 263 PASS / 0 FAIL |
| Explicitly enabled Python integration | 27 PASS / 0 FAIL / 0 SKIP | 27 PASS / 0 FAIL / 0 SKIP |
| Python worker contracts | 4 PASS | 4 PASS |
| Complete DEV-01.6 matrix | 24 PASS / 0 FAIL / 0 SKIP | 24 PASS / 0 FAIL / 0 SKIP |
| Supplementary GUI/preparation/assembly suites | 8/8 PASS | 8/8 PASS |
| Cold regression: old / corrected order | expected FAIL / PASS | expected FAIL / PASS |

The final Debug matrix took 2054686 ms and Release 1018843 ms. Each configuration
ran the cold regression on real historical paths and transport installed in a new
revision. Negative-control FAIL is required and is not a corrected-candidate failure.

Historical evidence: `worker-final/previous-candidate.json` and
`worker-final/previous-README.md` preserve the previous 22 PASS/2 FAIL candidate.
Engine integrity diagnosis and the red regression are reused, not presented as new
tests. Complete long Native/Integration suites are not repeated; the DEV-01.6 matrix
does run real C++/Python integration and Test plan journeys. The native gate's 31
DISABLED cases do not count as Python passes; the Python suite is explicitly enabled
separately. The four optional TcpHelloPython cases are not enabled in this bounded
correction. No hardware or real UNC share. Builds retain Qt's
`translations/catalogs.json` warning with `--no-translations`.

No contracts, ABI/API/IPC, `--extensions` changes, DEV-01.7, commit or push.
Formal acceptance belongs to the Architect.

## Review prompt

Architect: review only DEV-01.6 based on `138717e`, including the expressly authorized
worker import-order correction. Read AGENTS and this guide; verify
`D:\GitHub\main\ARTestCLI\source\ARTestDev\build\dev016-evidence\worker-final\candidate.json`
and its hashes/reports. Check old/corrected cold regression, new revisions without
reusing the old worker, historical preservation, and the integrated/local Debug/
Release matrix with external driver, edits and FAIL. Check offline validation,
explicit execution, uncertainty without replay, cancellation, timeout, overlaps and
Clear. Distinguish new from reused evidence and return **DEV-01.6 ACCEPTED** or
**DEV-01.6 REQUIRES FIXES**, with verifiable findings.

## Architect closure — 2026-10-01

**DEV-01.6 ACCEPTED.** The Architect verified the final candidate based on `138717e`,
1938 sealed entries and 58580 historical/new files without discrepancies.
Debug/Release: gates 263 PASS (31 disabled), Python 27 PASS, worker 4 PASS, matrix
24 PASS/0 FAIL/0 SKIP and eight supplementary suites passed. Negative controls and
intermediate attempts are distinguished from final results.

Previous sections preserve the pre-acceptance delivery record. Sealed documentation
hashes refer to that earlier record; this closure update changes documentation only,
not executable sources or evidence. DEV-01.7 requires its own handoff; C-03/C-04 remain
later stages.
