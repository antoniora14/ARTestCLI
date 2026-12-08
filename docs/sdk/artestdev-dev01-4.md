# DEV-01.4 — C++ IDE builds and integration-ready outputs

DEV-01.4 is ACCEPTED after the recovery correction reviewed on 2026-09-22.
DEV-01.1/01.2/01.2-A/01.3 remain ACCEPTED. **DEV-01.4-A ACCEPTED** on 2026-09-25
after review of the selective correction and its Debug/Release evidence. Integrate
is not enabled and DEV-01.5 is not implemented. There is no registration, Test plan
execution, hardware, installation discovery, installer or distribution publication.

Delivery files: `Authoring.cpp`, `CMakeLists.txt`, `SdkLocation.cpp`,
`StageDevelopment.ps1`, `TreeProcess.h/.cpp`, `resources/STAGING-NOTICES.md`;
new `NativeMain.cpp`, `NativeOutputs.h/.cpp`, `NativeService.h/.cpp`,
`resources/ARTestDevNative.targets`, `tests/NativeTests.cpp` under
`source/ARTestDev/`, and native probes under `tests/TestSupport/Fakes/`.
This guide describes the accepted delivery and its DEV-01.4-A adjustment below.
Mandatory Rebuild and unlimited retention describe the accepted baseline: the
adjustment authorizes replacing those private policies, not integrity or recovery.
Acceptance results are not rewritten.

DEV-01.7 candidate 010 separates MSBuild preprocessing from item evaluation
after reproducing an empty preprocessing file. Preserve both checks. A prior
input identity may require an explicit IDE build. See the
[consolidation record](artestdev-dev01-7.md).

Candidate 011 adds strict job membership and count checks to the telemetry
exception. A compiler error retains its nonzero status. The external test
workspace can be distinct from MSBuild temporary storage. Candidate 012
corrects long local file access in the native helper. This does not establish
general long-path support in the CLI catalog. See the candidate record for
the observed limits and separate reproduction.

## Workflow and separation

Corrected staging `source/ARTestDev/build/development staging dev014 fix/<config>`
adds `ARTestDevNative.exe` and `native-sdk/build/native/ARTestDevNative.targets`.
The private descriptor retains `internalVersion: 1` and declares
`nativeBuildProfile: 1`; its strict inventory contains 53 files. Historical profiles
retain their inventories and targets. New projects generated with this profile
import the private target; existing projects are not migrated, and
`ARTestMetadata.targets`/`Publish-ARTestPackage.ps1` are unchanged.

Generate/Edit, menus, preferences, portable/local configuration and Python retain
their workflow. C++ projects include `GENERATE-EDIT.md` and exclude `.artest/`
from Git. Visual Studio uses MSBuild and the native helper to compile a DLL and
metadata executable in separate directories. The latter reuses
`ARTEST_METADATA_GENERATOR` and the existing declarative definition. The helper
materializes the bundle, schemas and DLL SHA-256 integrity. Neither project nor
kit includes CLI, Engine/Core or Python interpreter. The new build workflow never
calls PowerShell, including through MSBuild. `Exec` uses MSBuild's standard shell
(cmd), not PowerShell.

Kit **maintenance** assembly still uses the historical staging script and ARTestDev's
local CMake. This differs from building delivered projects: those scripts are not
distributed or involved in native builds. The general SDK is not migrated to
CMake, and ABI/API/IPC or public receipts are unchanged.

## Content and states

Each explicit IDE Build/Rebuild performs a fresh compilation in
`.artest/native/<Debug|Release>/work-<revision>/`. The IDE fast-up-to-date check is
disabled; file existence, date, size or closing Visual Studio are not proof of
freshness. Inspection/validation do not rebuild automatically. Clean preserves
outputs and private evidence.

Local publication leaves:

- `current/package/`: DLL, `artest-extension.json` and `schemas/`.
- `current/inputs.json`: sources, configuration, MSBuild-evaluated imports, full
  SDK inventory, selected MSBuild, x64 compiler, headers/libraries and Windows
  SDK, and relevant environment variables, all identified by SHA-256.
- `current/ownership.json`: absolute owner, revision, input identity and complete
  output inventory, including directories.
- `work-*`, `evaluation-*` and `validation-*`: retained logs and evidence.

The source inventory excludes only top-level output/IDE/Git directories
(`bin`, `obj`, `out`, `.artest`, `.vs`, `.git`). It is conservative: documentation
or Test plans inside the project can also make C++ outputs stale. Compiler/linker
tlogs verify that dependencies belong to inventoried roots or OS resources.
External author dependencies must be placed inside the project; arbitrary custom
builds are not claimed as supported. Projects/extensions are trusted code, not a
hostile-code sandbox. Private limits: hashed file <=512 MiB, JSON <=32 MiB,
file inventory <100000 entries. Complete hashing takes time and is not replaced
by timestamp caches.

`compiled` means intact, current output. `stale` means sources/SDK/configuration/
toolchain changed; `missing` means no build; `failed` means corruption, invalid
selection or unsafe state. `target-validated` binds a specific revision to CLI/
Engine hashes and reports. It is not permanent: changes to inputs, outputs or
target require verification again.

## Publication, recovery and processes

An exclusive Win32 lock per project/configuration serializes build, inspection
and validation. Ownership and inventory are checked before replacing or retiring
outputs. A canonical private journal records phase and topology. Noncanonical
private JSON (including duplicate keys), unknown files/directories, reparse points,
corrupt inventories and ambiguous topologies are preserved and rejected.

The candidate is assembled outside `current`; transitions are
`building -> staged -> ready -> backed-up -> promoted`. Recovery distinguishes
renames from phase changes: it restores backup if promotion did not occur, or
preserves the promoted revision if the rename already occurred. This works even
with identical payload inventories. Only owned, verified trees are retired.
Confirmed compilation failures preserve the previous output and attempt logs.
Atomic name availability, power-loss durability, hot reload and automatic evidence
cleanup are not promised.

A journal interrupted in `building`, `checking` or `validating` remains blocked:
supervisor death does not prove all descendants terminated. State must be inspected
and termination confirmed before manual intervention; markers are not automatically
deleted to admit another writer.

Processes start suspended and enter a kill-on-close Job before continuing. Output
is limited to 1 MiB and each child to five minutes. The outer target and private
API allow at most thirty minutes. Termination is confirmed only with root exit
and zero active processes; otherwise busy/lock remain, preventing incompatible
overlap. `NativeService` inspects SDK through QtConcurrent and supervises the helper
asynchronously; it is not yet connected to Integrate (DEV-01.5).

Bounded compiler exception: after MSBuild exits 0, terminating the `vctip.exe`
tail is allowed **only** at the exact inventoried toolchain path and only if every
remaining process matches it. Zero processes must still be confirmed; a foreign
path, timeout or unconfirmed termination never produces success. PreparationService's
strict default behavior is preserved. This tool's persistent behavior is also
documented in [Microsoft BuildXL](https://github.com/microsoft/BuildXL/blob/main/Public/Sdk/Experimental/Msvc/VisualCpp/visualCpp.dsc).
Global telemetry settings are unchanged, and breakaway is not allowed.

## Explicit target validation

The absolute `ARTestCLI.exe` selection must belong to an installation separate
from project and SDK, with its `ARTestEngine.dll`. There is no automatic search.
After checking freshness and private integrity, the helper delegates to:

```text
ARTestCLI.exe extensions validate <state>/current
ARTestCLI.exe extensions doctor <state>/current
```

Catalog report v2, native ABI 0.2 and exactly one valid package are required;
doctor must return an active valid catalog. Engine performs existing integrity
and descriptor checks; its validator is not reimplemented, and Engine/Core is
not linked into the helper. Doctor loads native definitions/descriptors in its
temporary process without constructing driver/command instances, registering an
installation or executing Test plans. Inputs, outputs and CLI/Engine are rechecked
before `validation-*/result.json` and logs are saved.

Private diagnostic commands (absolute paths, x64, Debug or Release):

```text
<SDK>/ARTestDevNative.exe check-project <project.vcxproj> Debug <SDK>/native-sdk
<SDK>/ARTestDevNative.exe validate-project <project.vcxproj> Debug <SDK>/native-sdk <separate>/ARTestCLI.exe
```

These are internal tools, not a new public contract. Inspection uses MSBuild
`/pp` to check imports; it does not compile. The recorded toolchain must remain
available. MSBuild paths containing `$`, `%` or `;`, and UNC paths, are unsupported.

## Reproducible verification

From the checkout, with CMake/Qt and the offline wheelhouse already prepared,
configure **new** staging. Do not reuse or rebuild historical stagings/baselines:

```powershell
cmake -S source/ARTestDev -B source/ARTestDev/build `
  -DARTESTDEV_STAGING_ROOT="$PWD/source/ARTestDev/build/development staging dev014 fix" `
  -DARTESTDEV_EVIDENCE_ROOT="$PWD/source/ARTestDev/build/dev014-fix-evidence/regression"
cmake --build source/ARTestDev/build --config Debug
cmake --build source/ARTestDev/build --config Release
$env:ARTESTDEV_TEST_MSBUILD = '<absolute MSBuild/Current/Bin/amd64/MSBuild.exe>'
$env:ARTESTDEV_TEST_PYTHON = '<external CPython 3.13 x64/python.exe>'
$env:QTEST_FUNCTION_TIMEOUT = '1800000'
# Repeat with Release and its explicit compatible CLI.
$env:ARTESTDEV_TEST_STAGING = "$PWD/source/ARTestDev/build/development staging dev014 fix/Debug"
$env:ARTESTDEV_TEST_CLI = '<separate Debug installation/ARTestCLI.exe>'
& source/ARTestDev/build/Debug/ARTestDevNativeTests.exe -o '<evidence>/native-Debug.txt,txt'
ctest --test-dir source/ARTestDev/build -C Debug --output-on-failure -E '^ARTestDevNativeTests$'
.\scripts\build.ps1 -Configuration Debug -Platform x64
.\scripts\build.ps1 -Configuration Release -Platform x64
.\scripts\test-native-compatibility.ps1 `
  -BaselineDirectory artifacts/compatibility/baselines/sdk-0.2.1-native-v1-x64-Release `
  -Configuration Debug -EnginePath artifacts/bin/x64/Debug/ARTestEngine.dll `
  -OutputDirectory <new-evidence-directory>
```

PowerShell above is only the maintenance/verification harness. The native test
copies SDK and CLI to separate directories outside the checkout, generates
driver-only/command-only/driver-command in paths with spaces, applies a read-only
SDK ACL and verifies writes fail, reduces PATH to System32, and builds with real
MSBuild. It records images of **all** descendants through the Job completion port,
requiring observed=expected, no Python/PowerShell and no unresolved processes.
Evidence uses actual Visual Studio MSBuild, not manual observation of IDE clicks.
Runtime selection participates only after Build. Tlogs verify no checkout dependencies.

The suite also covers same-size changes, corrupt DLL/manifest, incompatible SDK/
toolchain, missing outputs, invalid descriptors reaching Engine, missing/incompatible
CLI, compiler failure with retention, concurrent writers, publishers actually
terminated in three rename windows, identical inventories, ownership, junction/
reparse, duplicate keys, ambiguous topology and unconfirmed termination.
Containment tests include the previous strict mode, allowed tail, and matching
basename at a foreign path.

## Delivery evidence

Initial candidate results, 2026-09-22 (preserved; they do not cover the recovery
blocker subsequently identified by the Architect):

| Check | Result |
| --- | --- |
| App/helper Debug and Release, C++20/Qt 6.8.3/v143 `/W4` | Builds passed; extensions use v145/Windows SDK 10.0.26100.0 |
| External native Release matrix | 21 cases passed, 0 failures, 0 skips; 494.04 s |
| Native Debug guards | 18 cases passed, 0 failures, 0 skips; 7.88 s |
| External native Debug matrix | 3 variants passed (5 cases with setup/cleanup), 0 failures, 0 skips; 1132.48 s |
| Existing CTest regressions | 6/6 Debug (757.62 s) and 6/6 Release (550.53 s) |
| Generate/Edit, native without Python, preparation, UI | 29 / 5 / 13 / 4 cases per configuration; 0 skips |
| `scripts/build.ps1` Debug/Release x64 | 242 passed, 31 disabled per configuration; ABI, thin-host, XML/HTML reports correct |
| Historical publication | 12 SdkPublicationTests scenarios passed per configuration within the previous gate |
| Frozen SDK 0.2.1 / ABI 0.1 consumer | 8/8 scenarios against each Debug/Release Engine; validation only, no baseline rebuild |
| Historical and new inventories | Original 42/43/51 intact and 53 new, per configuration |
| Helper PE imports | Only QtCore and C++/Windows runtime; no Engine/CLI/Python |

The 31 disabled cases belong to the historical gate; they are not presented as
executed tests or optional Python runtime acceptance. Native acceptance and
ARTestDev suites had no skips. Known Qt deployment/translation warnings remain;
no installer or published SDK is claimed.

Evidence index:

- `source-provenance.json`, `binary-provenance.json`, `staging-provenance.json`:
  source, final binary and descriptor hashes; the binary manifest links the other
  two through SHA-256.
- `external-{Debug,Release}-provenance.json` and `external-Debug-guards-provenance.json`:
  external fixture hashes, including projects, copied SDK, DLL, metadata, schemas,
  logs, inputs, ownership and validations; linked to this delivery's sources/binaries.
- `evidence-index.json`: hash inventory of retained evidence and this guide.
- `native-Debug-matrix-final.txt`, `native-Debug-guards-final.txt`,
  `native-Release-final.txt`, `process-audit-*.txt`: complete matrices/audits
  (39 trees per configuration, observed=expected, no unresolved processes).
- `regression-{Debug,Release}.txt` and `regression/*.txt`: previous results,
  including retained preparation and assembler-rejection fixtures.
- `engine-*.txt`, `compatibility-*/*`, `helper-dependencies.txt`,
  `configuration-rejection.txt`, `sdk-selection-rejection.txt`, `whitespace*.json`.
- `initial-status.txt`, `initial-diff.txt`, `preserved-work.txt`, `final-status.txt`:
  the final tracked diff matches the initial one; previous work is preserved.

Final external fixtures: `C:/Users/anton/AppData/Local/Temp/dev014-hqJcmo` (Debug),
`dev014-yAGhFo` (Debug guards), and `dev014-LbCtKB` (Release), all under that same
temporary folder. Do not delete before review: they contain the complete relation
between sources/SDK, outputs and target checks. Whitespace: `git diff --check`
and all 52 modified/new files pass. The global scan of 414 files found 24
preexisting lines in unchanged tracked sources, retained in `whitespace-all.json`
without out-of-scope cleanup.

Evidence is retained in `source/ARTestDev/build/dev014-evidence/` (ignored by Git)
and external fixtures named in logs. No commit/push was made.

Intermediate failures retained, not counted as acceptance:

1. `native-Debug-attempt1.txt`: Windows SDK exposed as `10.0` instead of its
   effective version; corrected by using `TargetPlatformVersion`.
2. `native-Debug-attempt2.txt`: polling audit could not resolve short-lived
   processes; replaced by immediate completion-port reading and complete counting.
3. `native-Debug-attempt3.txt`: positive build/validation, but QtTest's 300 s
   function timeout aborted the long matrix. The harness now uses 1800 s; the
   five-minute child-operation limit was not extended.
4. `native-Debug-matrix-1.txt`: compiler finished successfully but `vctip.exe`
   remained; strict supervision rejected it. The exact exception above was added
   with positive, foreign-path and uncertain-termination tests.

## Recovery blocker correction

The Architect returned **DEV-01.4 REQUIRES FIXES**: the initial candidate could
not recover first publication in `backed-up` with only candidate, promotion after
backup retirement, or rollback completed before journal retirement. The original
reproduction remains intact at
`C:/Users/anton/AppData/Local/Temp/dev014-architect-recovery-v6sizpk4`.
Initial passing results do not prove this failure was resolved.

The correction is limited to `NativeOutputs.cpp`, `tests/NativeTests.cpp` and
this guide. Before any publication rename, the journal records `candidateOwner`
and, where applicable, `previousOwner`: complete ownership objects with revision
and inventory. Equal payloads cannot confuse identities. Every recovery rechecks
ownership and complete inventories against those identities before mutating trees.

`rolling-back` is recorded before restoring the previous version, and
`retiring-backup` before retiring the promoted backup. `rolled-back` and `completed`
precede journal retirement. Retirement uses same-volume renames to
`work-<revision>/retired-candidate` or `retired-backup`, retaining the entire tree
as evidence rather than recursive deletion that could be partial. The cost is
retained space even after successful publication. No automatic pruning or Clean
change is added.

| Window | Recovery |
| --- | --- |
| First publication, `backed-up`, candidate only | Roll back to no output, retain candidate; next build allowed |
| Backup already retired, journal pending | Verify new current and retained backup by identity; finish cleanup |
| Rollback restored, candidate already retired | Verify previous current and retained candidate; finish cleanup |
| Interruption during recovery | Accept only unambiguous topology for those phases/identities; repeat without losing outputs |

Rejected-candidate journals without these identities are preserved for inspection;
previous identity is not invented to unblock them. No public contract migration
or modification of the Architect's reproduction occurs. New tests generate states
with the corrected protocol using actual processes.

`cleanupInterruptions` kills the probe in six windows: before first promotion,
after renaming backup to retired, after restoring backup, after retiring candidate,
and before retiring the journal following either promotion or rollback. Every
case uses identical payloads, verifies unchanged rejection for foreign identity/
corruption/unknown file/reparse, recovers, repeats recovery and publishes another
revision. Hooks and pause marker exist only with `ARTESTDEV_TESTING`; they are
not distributed in the helper.

New evidence is under `source/ARTestDev/build/dev014-fix-evidence/`, with staging
`development staging dev014 fix/{Debug,Release}`. Initial staging, fixtures and
index are preserved; `before/` retains earlier sources and guide.

- `guards-Debug-final.txt`: **24 passed, 0 failures, 0 skips** (12.08 s).
- `guards-Release-final.txt`: **24 passed, 0 failures, 0 skips** (7.06 s).
- Fixtures: `dev014-CtPRtH` and `dev014-yvcFet`, under the same user TEMP.
- `matrix-Release-final.txt`: three actual variants passed (5 cases with setup/
  cleanup), 0 failures, 0 skips; 472.97 s.
- `matrix-Debug-final.txt`: three actual variants passed (5 cases with setup/
  cleanup), 0 failures, 0 skips; 1098.86 s. Final fixtures: `dev014-iijoTX` (Debug)
  and `dev014-eTxrVe` (Release), under TEMP. Each configuration retains 39 complete
  process audits, without Python/PowerShell or CLI/Engine in the build tree.
  External SDK copied with spaces and read-only ACL.
- Repeated mandatory gates: 242 passed and 31 disabled per configuration; ABI,
  thin-host, historical publication and XML/HTML consistency correct.
- Ten staging inventories verified. Whitespace in 52 modified/new files correct;
  tracked diff equal to initial.
- Frozen compatibility 8/8 preserved: both Engines retain exactly the previous
  trial's hashes; baseline and inventory verified without rebuilding.
- The previous six CTest suites remain regression evidence for unchanged code.
  This correction repeats native tests and AGENTS gates, without claiming those
  six suites were repeated. There were no new skips.
- New provenance manifests link sources, binaries, staging and external fixtures;
  `evidence-index.json` includes their hashes and this guide's hash.

Retained intermediate failure: `recovery-Debug.txt` contains 18 passed and one
failure in the earlier `interrupted(backup-renamed)` test before reaching the pause.
State remained `staged` with candidate moved. The harness repeatedly read the
journal while the process replaced it, potentially preventing its rename on
Windows. The test now waits for a marker written at the pause before reading the
journal and preserves stdout before assertions. The six new windows had already
passed in that first trial. That trial is not treated as final acceptance.

## DEV-01.4-A — Incremental native builds and bounded retention

**Status:** ACCEPTED on 2026-09-25 after the selective correction. Adjustment
requested by the owner on 2026-09-24, between ACCEPTED DEV-01.4 and DEV-01.5.
This section supersedes the rebuild/retention policies above only for the new
implementation documented below. Previous functional approval remains valid.

### Problem and expected outcome

In the accepted baseline, Build forces two Rebuilds in new directories and scans
SDK, compiler, MSBuild and Windows SDK before/after compilation. This prevents
object reuse and adds I/O unrelated to a small edit. Retaining every attempt/
backup prevents evidence loss but causes indefinite growth. Earlier acceptance
did not establish everyday latency or storage budgets.

Developers must be able to edit, click Build and obtain the current package at a
stable path. Keep `.artest/native/<config>/current/package/` as the published
output with DLL, manifest and schemas, and clearly report that path in the Build
log. Do not add parallel copies or hash-based DLL names. Private transaction IDs
may remain but must neither accumulate nor become a user-managed step. Delivering
only a DLL is insufficient.

### Authorized decisions and limits

- **Incremental Build:** stable objects/intermediates per project/configuration,
  separate for DLL and generator. Compile/link/generate only invalidated work;
  Rebuild requests a full rebuild. With no actual changes, verify/reuse output
  without creating a revision or rewriting metadata. Do not disable the helper
  so that same-size/timestamp edits bypass checks.
- **Identity and integrity:** preserve SHA-256 for relevant inputs and outputs.
  Track actual source, header, import, option, configuration, SDK and tool changes
  affecting results. Avoid repeated scans or scans unrelated to effective
  dependencies. Document identity verified in Build, inspection and target
  validation. Do not rely solely on timestamps/sizes or relabel old objects with
  new source hashes. If an edit preserves timestamps, force dependent compilation
  that MSBuild would otherwise skip.
- **Bounded cache:** reuse calculations within an operation without missing
  concurrent mutations. Persistent caching requires content-verifiable invalidation.
  A date/size hit cannot authorize publication or validation. Keep strict kit
  inventory; do not remove entries or update hashes to legitimize corruption.
  Report any optimization requiring a different trust policy before implementing it.
- **Native retention:** after operation and cleanup settle, keep current output,
  stable intermediate directories, and rotating diagnostics for the latest success
  and failure, without historical package versions. A candidate/backup can exist
  during a transaction. Retire obsolete work/evaluation/validation and retired
  trees only with ownership, inventory and confirmed process termination. No
  historical ZIPs or per-Build evidence archives. Keep the existing process-output
  limit and a bounded operation summary; report effective file/byte limits.
- **Recovery before cleanup:** never delete current, active/ambiguous state,
  unknown files or material still required for rollback. Separate publication
  recovery state from deletion state for already-retired garbage. Interrupted
  deletion may continue only through an owned, verifiable record of expected
  remnants; an incomplete inventory must not become a valid package. Repeated
  cleanup must be safe. Preserve remnants and diagnose permission/in-use failures;
  do not pretend cleanup completed. Report exceptional pending-recovery growth
  rather than deleting blindly.
- **Clean:** remove only owned, regenerable intermediates when no operation or
  recovery is pending. Preserve published output and configuration and explain
  that policy. The next Build rebuilds needed intermediates. Never clean sources,
  installed SDK, other projects or destinations.
- **Compatibility:** preserve accepted profile and historical targets. Main tests
  use new projects in new staging. Do not silently migrate previous projects or
  sweep their work/ directories without ownership and proof they are no longer
  needed for recovery. Explain recreation with existing sources or detection of
  an update requirement. Do not edit the owner's exercise during tests. Python,
  its environments and receipts are outside scope.

### Work in verifiable units

| Step | Work | Verification |
| --- | --- | --- |
| A. Measurement | Instrument evaluation/hash, DLL compilation, metadata, publication/cleanup; count files/bytes read and retained | Baseline of accepted implementation; do not attribute whole-suite times to one Build |
| B. Incremental Build | Adjust targets/helper and dependency tracking; preserve publication state and delegated validation | Unchanged Build starts no cl/link/generator; actual edits invalidate; Rebuild recompiles |
| C. Retention | Stable directories, rotating diagnostics and recoverable owned cleanup | Repetition accumulates no revisions; interruptions preserve output/rollback |
| D. Gate | Functional matrix and before/after comparison | Current-candidate evidence; independent DEV-01.4-A decision |

Main components: `NativeOutputs.cpp`, `resources/ARTestDevNative.targets` and
`tests/NativeTests.cpp`. Change `NativeService`, authoring, CMake/staging and fault
tests only as needed to connect or verify the change. Preserve C++20/Qt, bounded
processes, native-only independence, metadata-only behavior and separate Engine.

### Acceptance criteria and tests

1. Debug/Release, driver-only/command-only/both from an external read-only SDK,
   paths with spaces, no checkout/Python/PowerShell/CLI needed for builds. Positive
   and negative validation through a separate CLI; never register or execute Test plans.
2. Measure first Build, unchanged Build, one-source edit and Rebuild on the same
   machine/configuration/template before/after. Publish at least three samples
   and medians per scenario with explicit cache state. Use isolated copies; retain
   only baseline summary and necessary inputs/hashes, not another complete
   historical archive. Do not fabricate comparisons across different machines.
3. Performance PASS requires zero compilations/links/generations and no new
   publication for unchanged Build, at least 50% median reduction versus baseline,
   and measurable improvement for one-source edits. Initial usability target:
   unchanged median <=5 s on the reference machine. Report a miss explicitly to
   the Architect; never omit checks to meet a time. Record first Build/Rebuild and
   explain regressions outside observed variation.
4. Source/header/import/option edits, including identical length and restored
   timestamp; added/removed dependencies; changed SDK/toolchain/configuration;
   missing/corrupt outputs. Include a multi-source fixture proving selective
   recompilation. Verify actual behavior or metadata changes, not only input records.
5. Test plan/documentation without effective build dependencies must not recompile
   the DLL. A real declared input invalidates regardless of extension. Changes
   during the operation must not publish mixed content.
6. Repeat at least 20 unchanged Builds, 20 successful edit/Build cycles and
   freshness checks; count directories/files/bytes after settling. Do not accumulate
   work, evaluation, validation or retired packages. Intermediate size may depend
   on project size, not Build count. Test Clean followed by Build.
7. Preserve DEV-01.4's original three windows and six cleanup windows. Extend to
   interrupted deletion, first publication, rollback, identical payloads,
   concurrency, permissions/in-use files, foreign identity, corruption and reparse
   points. Repeat recovery/cleanup, then publish again.
8. Run AGENTS checks and affected regressions, retaining historical-path/frozen-
   consumer equivalence without regenerating baselines. Keep bounded current-
   candidate evidence: times, counts, failure logs, hashes and results. Do not
   confuse gate evidence with mandatory per-Build retention.

### Out of scope and delivery

No DEV-01.5, registration/run/hardware, Python optimization, global pools, cleanup
outside the owned project, Engine/ABI/API/IPC/public receipt/manifest changes,
installer, Linux, Studio/.NET, unrelated refactors or ARTESTPKG015 repair. No
commit/push, contact with other tasks or automatic Developer start.

Deliver affected files, before/after comparison, retention policy/layout, tests
and limits. Update this guide with implemented behavior and a compact review
prompt requesting **DEV-01.4-A ACCEPTED** or **DEV-01.4-A REQUIRES FIXES**. Report
actual integrity/compatibility blockers before broadening scope; earlier acceptance
does not replace this gate.

Documentation note: at the owner's instruction, historical build evidence/stagings
and their backup ZIP were deleted after acceptance. Earlier paths describe the
trial performed, not guaranteed current availability. `dev014-fix-evidence` remains
the accepted-candidate record. This guide change is later and must not be presented
as the document with that trial's original hash. Do not regenerate old evidence
to hide changes.

## Architect prompt (original DEV-01.4, already resolved)

Review only DEV-01.4 in `D:\GitHub\main\ARTestCLI`, reading AGENTS, scope, roadmap
and this guide. Preserve the previous working tree and ACCEPTED DEV-01.1/01.2/
01.2-A/01.3. Check private targets/helper, content identity, phase/topology-based
publication/recovery including the six corrected cleanup windows and
`dev014-fix-evidence`, delegated validation with separate CLI, asynchronous
containment, external Debug/Release matrices and evidence hashes. Do not register,
execute Test plans, change public contracts or advance DEV-01.5. Return
**DEV-01.4 ACCEPTED** or **DEV-01.4 REQUIRES FIXES**, with verifiable findings and
file/line references. Do not commit/push.

## Initial DEV-01.4-A candidate (REQUIRES FIXES; historical evidence)

This candidate does not declare ACCEPTED or alter prior acceptances. Results in
this section belong to the rejected initial candidate; DEV-01.4 tests do not
replace its gate. New bounded evidence: `source/ARTestDev/build/dev014a-evidence/`.
Accepted staging remains separate. Changed under `source/ARTestDev/`:
`CMakeLists.txt`, `NativeMain.cpp`, `NativeOutputs.h/.cpp`,
`resources/ARTestDevNative.targets`, `tests/NativeTests.cpp`; new
`NativeRetention.h/.cpp`. This guide and roadmap are updated. The owner's previous
tracked diff remains identical.

### Private implementation

- `Build` evaluates/verifies inputs and output inventory. If they match the result
  and intermediates, it returns `compiled`, `reused: true`, the same revision and
  absolute `current/package` path without compiler, linker or generator invocation.
  `DisableFastUpToDateCheck` remains enabled: the IDE does not bypass the helper.
- `intermediates/{obj,metaobj,dll,metadata}` has stable per-configuration paths.
  Read/write traces associate SHA-256 changes with objects and linker outputs.
  Those outputs are invalidated even when size/date are preserved. A grouped
  MSBuild write root conservatively invalidates its whole batch; it does not assume
  one-to-one correspondence with read roots. Added/removed inputs, imports/options,
  SDK/toolchain changes and `Rebuild` require a full rebuild and prior retirement
  of owned obsolete intermediates.
- No persistent date/size hash cache exists. Within an operation, hashes are reused
  only while a Win32 handle prevents writes and replacement of each input. Trees
  are enumerated again to detect additions/removals. Input SHA-256 uses Windows
  CNG independently of the helper's Debug/Release configuration; the algorithm
  and inventory hashes do not change. Full strict kit inventory is still verified.
  Selected tool/header/library trees retain conservative coverage; identity is not
  reduced to a declared version.
- MSBuild returns evaluated items/options in addition to preprocessed imports.
  Only administrative metadata `AccessedTime`, `CreatedTime`, `ModifiedTime` are
  excluded; file identity comes from SHA-256. `.md`, `.txt`, `.json` documents do
  not participate unless declared inputs or observed compiler/linker dependencies.
  Private item `ARTestDevInput` can declare any file extension. Potential include
  names and their additions/removals also invalidate.
- Inspection and CLI validation calculate the same identity and verify ownership
  and complete `current` inventory. Validation continues to delegate integrity/
  descriptors to separate CLI/Engine; it does not register or execute plans.

### Retention and recovery

After settling, only `current`, `intermediates`, the empty lock, and up to two
rotating JSONs remain: `last-success.json` and `last-failure.json`. No historical
packages are retained. Child logs retain the 1 MiB per-process limit; each summary
keeps at most three build logs or two validation logs plus the result. Intermediates
and their inventories depend on project size, not operation count. Measured
counts/bytes are reported in gate evidence.

MSVC also accumulates history within PDBs without creating new files.
`intermediates/budget.json` records the size of the four output trees after a full
rebuild. An edit may retain at most that size plus `max(8 MiB, clean size / 2)`.
If exceeded, both targets Rebuild before publication and a new clean project
baseline is recorded; `metrics.compacted` indicates it. Compaction uses the same
build transaction, preserving `current` until publication. Unchanged Build never
compacts or invokes the compiler. The bound is relative to the current project,
not an absolute DLL size limit; it entails periodic rebuild cost in long editing
cycles. Fixture file counts are not universal quotas: they depend on project
sources/schemas. Limits remain 512 MiB per verified file, 32 MiB per private JSON
read and 1 MiB output per process.

`NativeRetention` separates deletion from the publication journal. It records
retirement only after processes finish and publication is resolved. Its canonical
record retains owner, NTFS directory identity and complete verified inventory.
Deletion recovery accepts only an exact subset of that inventory; it never treats
that subset as a valid package. Content is reverified under a handle allowing
deletion and preventing replacement. Unknown files, corruption, a substituted
directory, reparse points, permissions and in-use files preserve remnants and
produce failure; a new inventory cannot legitimize them. Exceptional pending growth
is preserved for resolution.

`Clean` preserves the published package and configuration, retiring only owned
intermediates without pending transactions. The next Build reconstructs them.
Old states without scratch ownership are preserved and require recreating a project
with the updated SDK and transferring its sources. There is no migration or sweep
of historical projects. Interruption with ambiguous processes continues to block
the project as in DEV-01.4; a deletion journal cannot bypass that block.

### Measurement and gate

Both final matrices (`native-current-Debug.txt`, `native-current-Release.txt`)
pass 32 tests each without failures/skips. They cover three C++ variants, external
read-only SDK ACL, spaces and process auditing: no Python/PowerShell or CLI/Engine
in Build descendants. Explicit validation against separate CLI verifies inventories
and descriptors. Passing cases include source changes with preserved size/date,
headers, `.txt` includes, imports/options and declared inputs, nondependent documents,
missing/corrupt output, corrupt SDK/different selection, failed compiler, missing/
incompatible CLI, concurrency, cancellation, three original and six cleanup windows,
a window after sealing work, and recoverable/idempotent partial deletion.
An additional test preserves full Windows FILETIME (100 ns) while editing source
and header, requires new hashes for both objects (DLL and generator), and checks
published content. A `TargetName` imported after private targets is honored in
Build/Clean/Rebuild and validates against Engine. Arguments expand when each Exec
runs, not early in a global property.

Retention for the two-C++-unit fixture after each settled operation:

| Configuration | Files / directories | Initially and after 20 unchanged (bytes) | Maximum across 20 edits (bytes) | After edit 20 (bytes) | Compactions |
| --- | --- | --- | --- | --- | --- |
| Release | 52 / 16 | 30 010 607 | 43 142 410 | 38 738 794 | 2 |
| Debug | 54 / 16 | 58 877 265 | 82 658 891 | 58 882 291 | 5 |

Twenty unchanged Builds preserve revision/files/bytes and start no compiler/linker/
generator. Twenty edits restore timestamp and preserve length; each manifest
reflects the new text. Clean/Build preserves the package and returns to 30 010 607
bytes (Release) / 58 877 265 (Debug). After additional dependency tests, totals
are 30 021 736 / 58 888 602 bytes with the same counts. Those settled states have
no work/evaluation/validation/backup directories. Failure fixtures deliberately
preserve ambiguous states and foreign data; these are not counted as ordinary
successful-Build growth.

Mandatory root Debug/Release commands pass: 242 tests passed and 31 disabled per
configuration, plus ABI, thin host, historical consumer and XML/HTML consistency.
Three affected CTest regressions pass in each configuration. The frozen SDK 0.2.1
ABI 0.1 consumer passes 8/8 against each Engine without rebuilding; its manifest
retains SHA-256 `6b13eec226ab1207432776428896dbd504f8c7ee7fd6a87fb5a9bf8452cae1c0`.
There are no C++ warnings; the preexisting windeployqt translation warning remains
(deployment uses `--no-translations`).

The final comparison uses three samples per scenario/configuration, independent
projects and supervised outer MSBuild. Functional matrices finished before the
benchmark; Release and Debug were measured sequentially. Medians in seconds
(before → after):

| Scenario | Release | Debug |
| --- | --- | --- |
| First Build | 49.726 → 17.927 | 91.108 → 22.847 |
| Unchanged | 49.362 → 4.643 | 90.924 → 10.624 |
| Edit | 48.944 → 17.823 | 89.384 → 24.245 |
| Rebuild | 51.927 → 18.266 | 87.770 → 27.988 |

Sorted final samples in ms:

| Configuration | First | Unchanged | Edit | Rebuild |
| --- | --- | --- | --- | --- |
| Release | 17868 / 17927 / 20927 | 4622 / 4643 / 4644 | 17523 / 17823 / 17884 | 18253 / 18266 / 18347 |
| Debug | 22769 / 22847 / 22928 | 10485 / 10624 / 10645 | 24030 / 24245 / 24404 | 27648 / 27988 / 28908 |

Unchanged improves 90.59% / 88.32%; editing improves 63.58% / 72.88%
(Release / Debug). Both exceed the 50% unchanged minimum and measurably improve
editing. **Release meets ≤5 s; Debug does not: median 10.624 s.** This is an
explicit candidate limitation for Architect decision, not implicit acceptance or
a figure replaced with Release. Edits triggering compaction incur an additional
rebuild; the three editing samples are first edits after the initial Build.

`performance-summary.json` retains three before/after samples and percentages;
`phase-comparison.json` compares evaluation/hash, DLL, metadata, verification and
publication. For unchanged Build, evaluation/hash drops from 17.434 to 4.173 s
(Release) and 40.859 to 9.894 s (Debug); DLL/metadata/publication become zero.
Phase timers do not necessarily sum to total time, which includes outer MSBuild,
intermediate preparation, diagnostics and supervision. Instrumented hashing
counters fall from 2,994,774,425 to 1,521,806,715 bytes (Release) and 3,088,177,591
to 1,594,107,783 (Debug). These are not total physical I/O and exclude the separate
kit verifier and deletion rehash. All nine tool categories retain exactly their
baseline SHA-256 hashes (`toolchain-content-equivalence.json`).

`validation-summary.json`, `matrix-current/` and `benchmark-current-data/` retain
counts, inventories, FILETIME tests and 228 complete process audits.
`candidate-source-hashes.json`, `candidate-binary-hashes.json` and
`evidence-hashes.json` identify sources/evidence. Excluded attempts are in
`failure-history.json`: MSBuild administrative timestamps, concurrent evidence
writing, batch invalidation and internal PDB growth, all corrected. Late argument
binding has an explicit regression. Cancelled or earlier trials are not counted
as final results.

### Initial candidate prompt (superseded by the following correction)

Review only DEV-01.4-A in `D:\GitHub\main\ARTestCLI`. Read AGENTS, scope, roadmap,
amendment and candidate section of this guide. Preserve previous work and ACCEPTED
DEV-01.1/01.2/01.2-A/01.3/01.4. Check incremental Build/Rebuild/Clean, content
identity and restored-timestamp edits, external read-only SDK, zero compilation/
publication for unchanged builds, Debug/Release and three-variant matrix, timings
and retention after 20+20 operations, nine previous windows and recoverable partial
deletion. Verify candidate evidence hashes and declared limits. Do not register,
execute plans, modify public contracts or advance DEV-01.5. Explicitly evaluate
the missed Debug usability target (10.624 s unchanged), PDB compaction, and exact
FILETIME/late-import tests. Return **DEV-01.4-A ACCEPTED** or
**DEV-01.4-A REQUIRES FIXES**, with reproducible findings and file/line references.
Do not commit/push or contact other tasks.

## DEV-01.4-A correction — selective object association (2026-09-25)

The Architect marked the initial candidate **REQUIRES FIXES**: editing
`Extension.cpp` also invalidated `Independent.obj` when MSBuild grouped both
sources in one write root. Previous tests did not check preservation of the
independent object. The preceding results remain historical and do not prove
this blocker was corrected.

The correction cross-references `CL.read.1.tlog` dependencies, `CL.write.1.tlog`
objects and explicit source/object associations in `CL.items.tlog`. These files
belong to the intermediate inventory verified before invalidation. Separators and
case are normalized; object names are not guessed from basenames or batch position.
Invalidation narrows only when the association is unambiguous and consistent with
the write root's sources/objects. If the map is missing, ambiguous or incomplete,
batch invalidation remains. SHA-256 still detects changes with identical size and
FILETIME. Publication, rollback, ownership and cleanup/compaction are unchanged.

The `lateBoundArguments` regression includes two compilation units. While editing
first the source and then its header with exact FILETIME preserved, it keeps the
DLL and generator `Independent.obj` open with `FILE_SHARE_READ`: Build fails if
it attempts to write or delete either. Both `Extension.obj` hashes must change,
independent hashes must remain equal, and `compacted: false` is required. Published
metadata is also checked. A subsequent Rebuild must rebuild all four objects;
Clean/Build and late imports remain covered. During all 20 retention edits,
independent-object hash/date are checked on every non-compacting iteration.

The new oracle fails with the previous helper precisely when it tries to delete
`Independent.obj` after editing only `Extension.cpp` (`red-source-Release.txt`)
and passes with the correction. Initial focused trials do not replace final
matrices. Evidence is separate at
`source/ARTestDev/build/dev014a-selective-evidence/`; staging is
`source/ARTestDev/build/dev014a selective staging/{Debug,Release}`. Only
`NativeOutputs.cpp`, `tests/NativeTests.cpp`, this guide and roadmap change from
the reviewed candidate. The Architect subsequently accepted this correction on
2026-09-25; see the closure below.

### Corrected candidate gate

Final matrices pass **32 tests per configuration, 0 failures, 0 skips**, including
three variants, external read-only SDK, late imports, exact FILETIME, corruption,
concurrency and earlier recovery windows. **230 process audits** were verified:
103 matrix and 12 benchmark audits per configuration, with no prohibited/incomplete
descendants and no compilation, linking, generation or new revision during 20
unchanged Builds. Root checks pass again with 242 tests and 31 disabled per
configuration; CTest passes 3/3 per configuration, and the frozen consumer passes
8/8 against each Engine without baseline regeneration. Nine toolchain categories
retain their SHA-256 hashes against the original baseline.

Final retention for the same two-source fixture, with unchanged budget:

| Configuration | Files / directories | Initially and 20 unchanged (bytes) | Maximum across 20 edits (bytes) | After edit 20 (bytes) | Compactions |
| --- | --- | --- | --- | --- | --- |
| Release | 52 / 16 | 30 010 605 | 43 095 868 | 38 705 476 | 2 |
| Debug | 54 / 16 | 58 877 265 | 82 640 987 | 58 882 291 | 5 |

Clean/Build returns to initial bytes. After additional dependency tests, totals
are 30 021 734 / 58 888 602 bytes (Release / Debug), with unchanged counts and
no accumulated work/evaluation/validation/backup directories. Compaction still
periodically rebuilds both targets; non-compacting edits preserve independent
objects. Ambiguous failure fixtures remain preserved.

Medians in seconds, pre-incremental baseline → corrected candidate:

| Scenario | Release | Debug |
| --- | --- | --- |
| First Build | 49.726 → 17.488 | 91.108 → 22.707 |
| Unchanged | 49.362 → 4.584 | 90.924 → 10.583 |
| Edit | 48.944 → 17.603 | 89.384 → 24.264 |
| Rebuild | 51.927 → 18.287 | 87.770 → 27.549 |

Three sorted final samples per scenario, in ms:

| Configuration | First | Unchanged | Edit | Rebuild |
| --- | --- | --- | --- | --- |
| Release | 17387 / 17488 / 17549 | 4574 / 4584 / 4603 | 17543 / 17603 / 17624 | 18255 / 18287 / 18387 |
| Debug | 22668 / 22707 / 22767 | 10464 / 10583 / 10604 | 24184 / 24264 / 24363 | 27528 / 27549 / 30069 |

Unchanged improvement: **90.71% / 88.36%**; editing: **64.03% / 72.85%**.
Both configurations meet mandatory performance requirements. **Debug still misses
the ≤5 s target: median 10.583 s.** Release meets it. The benchmark retains the
single-source template for baseline comparability; selectivity is demonstrated
by the two-source fixture. The baseline improvement is not attributed entirely
to this correction. Measured edits are the first after initial Build, without
compaction.

Matrices finished before measurement. Release/Debug were measured sequentially,
with warm OS caches and three independent projects per configuration.
`performance-summary.json` retains all before/after samples; `phase-comparison.json`
retains evaluation/hash, DLL, metadata, verification and publication. Unchanged
Build evaluation/hash goes from 17.434 to 4.111 s (Release) and 40.859 to 9.871 s
(Debug); DLL/metadata/publication are zero. Earlier caveats about instrumented
counters versus total physical I/O remain.

`README.md`, `validation-summary.json`, `matrix-current/`, `benchmark-current-data/`,
`candidate-source-hashes.json`, `candidate-binary-hashes.json`, `document-hashes.json`
and `evidence-hashes.json` identify the current candidate. `correction.patch`
isolates the two C++ changes from the rejected candidate. `failure-history.json`
records expected red controls and two empty stdout captures: both executions
returned 0, but were repeated with direct QTest reporting and are not used as
final reports. No code changed for that repetition. Previous tracked work remains
identical, and the other six sources from the earlier candidate retain their
hashes. No commit/push or contact with other tasks occurred.

### Compact Architect prompt — corrected candidate

Review only the DEV-01.4-A correction in `D:\GitHub\main\ARTestCLI`. Read AGENTS,
scope, roadmap and this guide; preserve ACCEPTED DEV-01.1/01.2/01.2-A/01.3/01.4.
Compare `NativeOutputs.cpp`, `tests/NativeTests.cpp` and
`source/ARTestDev/build/dev014a-selective-evidence/`. Verify CL.items/read/write
cross-referencing, content invalidation with identical FILETIME, and preservation
of independent DLL/generator objects without compaction. The red control with the
old helper must fail; the candidate must pass and Rebuild must rebuild all four
objects. Review 32 tests per configuration, 230 audits, 20+20 retention, recovery,
hashes and three samples per scenario. Explicitly evaluate the missed 5 s Debug
target (10.583 s) and periodic compaction. Return **DEV-01.4-A ACCEPTED** or
**DEV-01.4-A REQUIRES FIXES**, with reproducible findings, file/line references
and mandatory corrections. Do not implement changes, register packages, execute
Test plans, commit/push, advance DEV-01.5 or contact other tasks.

## Architect closure (2026-09-25)

**DEV-01.4-A ACCEPTED.** CL.items/read/write cross-referencing preserves independent
DLL/generator objects with identical FILETIME. The red control fails with the
previous helper, and Rebuild reconstructs all four objects. Verified: 32 tests
per configuration, 230 audits, 20+20 retention and recovery, with matching hashes
for 8 sources, 14 binaries/descriptors and 625 evidence files.

Unchanged Release: 4.584 s; Debug: 10.583 s. Both meet the minimum 50% improvement;
Debug misses the 5 s usability target. Periodic compaction (2/20 Release, 5/20
Debug) adds a full rebuild and is not included in first-edit medians. These are
documented limitations, not pending blockers. Previous stages remain ACCEPTED.

This closure updates documentation only; it changes neither accepted code nor
evidence records. Their document hashes identify the reviewed version preceding
this note. DEV-01.5 remains pending a separate handoff; registration and Test plan
execution were not implemented in this closure.
