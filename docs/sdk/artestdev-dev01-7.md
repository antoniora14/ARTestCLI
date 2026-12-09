# DEV-01.7 — Authoring-only SDK and first-use acceptance

Status on 2026-12-08: **candidate 014, NOT ACCEPTED**. The owner approved
the [master roadmap v0.2](../architecture/roadmap-pre-dotnet.md) direction.
Only the [DEV-01.7 closure plan](../planning/dev01-7-closure.md) is authorized.
The original work started at `1d804fe`. Candidate 013 uses `91b69e5` plus local
authoring, packaging and test changes. No changes to Engine, public ABI/API/IPC or execution.

## Current consolidation and owner disposition

The [separate decision record](../planning/dev01-7-preferences.md) preserves
the owner's earlier exception response and the later request for a separate
explicit disposition before sign-off. That review is pending. The original
settings were not recovered. Keep the failed evidence. Preserve current
projects, settings and unknown files. Human first use remains pending.
Older candidate reports below are historical.

### Current candidate 014

The evaluation used base `ce000ab` and the supervisor correction and tests
now recorded in `44f3c7de3e716b8486577538e7dd2a398b636812`. The
evaluation ZIP and MSI are under `artifacts/sdk-packages/dev017/candidate-014/`.
All 64 files matched across the SDK directory, ZIP and embedded MSI cabinet.
The MSI was inspected without installation. The previous SDK remains installed.

| Artifact | SHA-256 |
| --- | --- |
| MSI | `e409f92c1ce94c692b9cd608e6053895e40ab6ea2c530b023b2ff9053cb546b2` |
| ZIP | `7bee2f328d7a0ccbb2089d2bdbf0b3c16249cc867266b6c93f54d335fcc50bdb` |
| Descriptor | `999dc1b45d9b3ae7dbb8ea0b54237dd2793e92db81cd66f0fd6d95fc4a884fed` |

With MSBuild 18.13.1, a second MSBuild image remained in the Windows Job
with zero threads for over 30 seconds after a successful root exit. The
native image path and parent PID identified it even when Win32 path lookup
failed. In paired evaluations the issue recurred only with default telemetry.
It was intermittent, including runs where neither setting reproduced it.
The precise internal cause remains unconfirmed.

ARTestDev sets `MSBUILD_TELEMETRY_OPTOUT=1` only in the environment passed
to supervised MSBuild launches. The parent and unrelated launches retain
their settings. All prior Job containment, timeout and publication checks
remain active. A second MSBuild process still blocks completion. Keep the
separate compiler-only policy for the exact inventoried vctip path.
Evidence and reproduction scripts are in
`artifacts/acceptance/dev017-msbuild-013/` (013 baseline, 014 correction).
The corrected supervisor passed 128 evaluations across both hosts and
architectures. In 224 paired evaluations, a second process persisted in
5 default runs and 0 opt-out runs. Each pair produced identical evaluation
output. Expected and observed process counts matched across all 143 audited
traces. The regression test still rejected an unexpected MSBuild child.
All three external C++ variants passed with Insiders x86 and
stable x64 using matching CLI, Engine, helper and test binaries. Command-only
passed again with Insiders x86. The isolated Insiders run denied checkout
access to 505 files, locked Python during C++ and passed all three Python
variants with MSBuild locked. Both official builds passed 265 tests with
31 disabled per configuration. The focused native suite passed 27 Qt cases
per configuration including setup and teardown. The later offline Community
Stable run (`artifacts/of0ff25/`) compiled the CLI and Engine in Debug and
Release x64. Each configuration recorded 265 passed and 31 skipped in the
official CLI suite and 27 passed in the focused ARTestDev checks.
Repeat installer lifecycle, preference preservation and human observation
against 014 before seeking acceptance.

### Historical candidate 013

**Simplificación de rutas y nombres generados · 2026-12-08.** The native
[generator](metadata-generation.md) emits `schemas/<typeId>.json` for new
builds. Dropping the redundant role saves 14 characters for driver schemas
and 11 for command schemas. Keep the manifest role, default and explicit
schema IDs, component identity, version and validation rules. Old packages
keep their original paths. Rebuild after SDK reassociation. Do not bulk
rename existing files. The shared registration journal, ownership names,
UUIDs, hashes, Engine and public contracts are unchanged.

The 0.5.0 evaluation kit is in `artifacts/sdk-packages/dev017/candidate-013/`.
Only the native metadata header and descriptor changed in the 64-file payload.

| Artifact | SHA-256 |
| --- | --- |
| MSI | `628089e6c35beab1c983763e77cc58f5490c32ce4030b2f67be6736e126fc040` |
| ZIP | `892152a0d436af77f834d0e6efcff9f29ff5daa6238d070b0713bddbbd42d718` |
| Descriptor | `0e4c785393a5434a0591f3c189c1d8a324475dc468efeed0f331b3c6b9d41540` |

With the same DLL and schema bytes, the CLI rejected the old paths at 266
and 269 characters and accepted the shortened 252 and 255 character paths.
A 274 character path shortened to 260 still failed in this environment.
Preserve that separate Engine issue and the original 010 process incident.
Evidence and the blank observation form bound to 013 are under
`artifacts/acceptance/dev017-paths-013/`. The installed 008 must remain intact.

All three external C++ variants passed at the same root length as 011.
Committed candidate paths measured 252 to 258 characters. The 012-to-013
reassociation test rejected stale output and then integrated the rebuilt
project. Command-only passed again with 407 checkout files locked. In each
configuration, 265 tests passed and 31 were disabled in the isolated build
using verified local dependencies. The frozen consumer passed 8/8 per cell.
Normal dependency restoration and CPython 3.13 remain blocked in this
environment. Installer lifecycle, populated settings and human use are pending.

### Historical candidates 011 and 012

The owner authorized only the [closure work](../planning/dev01-7-closure.md).
Candidate 012 preceded the filename change. No acceptance or public release
is implied. The Kit version is still 0.5.0, with no Engine or contract change.
Keep the existing 008 installation, all earlier attempts and historical evidence.
Do not install or remove a product on this workstation to clear a test blocker.

| Candidate | MSI SHA-256 | ZIP SHA-256 |
| --- | --- | --- |
| 011 | `6629234c4b87ab80d6d4396257288d7821086e893aec42c57d0b1aec9bbac865` | `d4712b1e258d6a0b469f1cad2114dabf7e121b188db1dd8db10c256642594fc8` |
| 012 | `338331db62cf4275fd617d110b7e03d5adfbb278c628abeb4c227e192558b3a9` | `bba418f441faadd4a59ca270961604248827f8b9fbe1f7178658dca8ebc8263f` |

Find the packages under `artifacts/sdk-packages/dev017/candidate-012/`.
The 012 descriptor SHA-256 is
`1fdd4f9689f04a78ea92214665b3d4573a7a10a9eba125712a38911a38419b46`.
The 63 inventoried files plus the descriptor matched the extracted MSI
cabinet and ZIP for each candidate. The guard detected registered product
008 before installation. No actual MSI lifecycle was performed here.

- **011.** The external harness separates generated projects from compiler
  temporary storage. The same project built with a writable temporary root
  and failed with MSB4018 under restricted temporary storage. Project tracking
  remains enabled. The supervisor reports nonzero compiler exit separately
  from rejected tails. With exit zero, only the exact inventoried telemetry
  path can be terminated as success. Verify the job count, image and membership
  on the same child handle. Require final zero active processes. A mixed tail
  is rejected. The original intermittent two-process incident has no proven cause.
- **012.** Native inventory failed at a long path in 011. The helper now uses
  extended local paths for Win32 access, including retention. Ordinary names
  remain in hashes, inventories and project metadata. A regression above 300
  characters verifies content changes and rejects a directory junction.
  Both configurations passed. The formerly failing combined driver/command
  project built using a new copy of the same path length.
- **Independent limitation.** In the tested Windows environment, the CLI
  validated the same schema at 250, 258 and 259 characters and rejected it
  at 260, 261 and 269 with `EXTENSION_CATALOG_EXCEPTION` in `weakly_canonical`.
  At 300 the CLI reported `EXTENSION_CATALOG_EMPTY`. The native helper change does
  not resolve it. Retain the failed long-root run separately from shorter
  external runs. No changes to catalog validation or access checks in Engine.

With a short external project root and separate writable compiler temporaries,
all three Release x64 C++ integration journeys passed on 012. Command-only
passed again with read access denied to 406 tracked implementation and test
files. These runs used the previously identified CLI/Engine copies. They
are not a full Python or clean-machine distribution test. The native
supervisor/recovery selection passed 13/13 per configuration including the
long inventory and mixed-tail cases. No automatic retries were added.

The local report, logs, source identities and pending human observation form
are under `artifacts/acceptance/dev017-native-011/012/`, with earlier attempts
one directory above. Reuse neither 010 nor 011 observations for 012. The
[historical disposition](../planning/dev01-7-preferences.md), current settings,
fresh root builds, supported CPython matrix, two-drive lifecycle and outside
participant must be evaluated independently before acceptance.

### Historical 010 baseline

The Release build contains both the SDK association and publication diagnostic
corrections. Evaluation kit 0.5.0 remains separate from native SDK 0.4.1 and
Python SDK 0.2.1. The candidate lives in
`artifacts/sdk-packages/dev017/candidate-010/`. SHA-256 bindings:

| Item | SHA-256 |
| --- | --- |
| MSI | `5b69e1400fcbd2b219dd58f2ff90330ba1d81e1cff5eb86469702cc3acc17421` |
| ZIP | `a3b2f26147c545d160499e34c67831749b8860952ded19c0fe1ffd9ad6c8e664` |
| Descriptor | `b74f56df2ec0717d0bcd34a2c2c0a6161899c102cdb6214b17140b3aaa0f08f1` |

A read-only comparison verified all 63 inventoried files and the descriptor
against the ZIP and the actual cabinet embedded in the MSI. It checked the
destination guard and product identity separately. Static inspection does not
establish installation, uninstallation or interactive behavior.

All unpublished 0.5.0 candidates share a ProductCode. Candidate 008 is registered
on this machine. Do not run 010 over it or remove it for testing. The harness
now rejects an existing product before invoking Windows Installer and checks
the installed descriptor again before removal. It writes the comparison of
read-only preference digests even on failure and publishes results only after
the final check. An absent key in the test account does not establish
preservation of the owner's settings.

Run the lifecycle on a clean, disposable Windows x64 test machine with two
local drives, a separate runtime and known test preferences. Preserve the
before/after evidence. Repeat external validation with the supported CPython
3.13 x64 installation. Observe the exact 010 MSI visually and both journeys
as described below. Record a new root Debug/Release build with the required
dependencies. See [verification](../../TESTING.md) and the local evidence in
`artifacts/acceptance/dev017-consolidation-91b69e5/`. Existing results from
006 and 008 cannot satisfy these gates.

## Superseded candidate 009 and native validation

The consolidation exercise reproduced two distinct issues in a generated project.
With MSBuild 18.13.1, requesting project preprocessing and evaluated items in
one invocation returned valid JSON but left a zero-byte XML file. Six standalone
queries reproduced it. The old input record hashed the empty file. Separate
preprocessing of that project produced 1,280,490 bytes with identical hashes
in two runs. Candidate 010 requests each output separately with matching global
properties and rejects missing or empty preprocessing output. A previous
fingerprint may require a new IDE build. No automatic rebuild is introduced.

An instrumented test copy of the supervisor also observed the root exiting with
code zero while a job process was still active. This occurred intermittently
with Insiders MSBuild 18.13.1. A process name alone did not establish the cause.
Candidate 010 samples root termination before the job count, reports active
processes or unavailable accounting and retains fail-closed supervision.
There is no general exception for MSBuild descendants. The Community 18.10.1
x64 probe completed 16 item and 16 preprocessing queries without that failure.
In the 010 Release integration run using Community's amd64 MSBuild, driver-only
and driver-command passed. Command-only stopped while building its supporting
driver. The root returned 0 with two active Job processes. A separate control
using Community's Bin/MSBuild.exe and the same x64 target passed command-only
once. This does not isolate a cause or establish reliable completion on either
host. Keep the issue open. These runs used the extracted kit and a separate
runtime under the checkout's test area. They do not replace the full external
gate. See `artifacts/acceptance/dev017-consolidation-91b69e5/final/` for the
report, process traces and SHA-256 index.

## Focused C++ SDK association correction (candidate)

This correction is based on `2076bdf` on `codex/dev017-candidate`. DEV-01.7 remains
pending; the historical results and preservation incident below are unchanged.

Opening a C++ project does not silently change its SDK. Diagnostics identify the
project SDK and this ARTestDev instance's SDK separately from stale configuration,
toolchain selection or toolchain content. Rebuilding cannot fix a different local
SDK association. On the project screen, **Change project SDK…** previews both paths
and defaults to Cancel. Confirmation associates the project with the fully validated
resources beside the current ARTestDev executable. It does not search for another
SDK or modify the SDK installation.

The operation replaces only the literal `ARTestSDKRoot` value in local props,
preserving all other bytes. It supports the generated project import layout and a
single unconditional UTF-8 local property, including relative paths and spaces.
Duplicate/conditional definitions, expressions, custom imports, unsupported XML
encodings and ambiguous layouts fail closed. Missing/corrupt/incompatible destination
resources block the change. The supported project selection chain requires the generated
SDK root fallback and SDK props expression, unconditional Globals placement, and the
exact import order and conditions (including the native inner-build guard). Explicit
old-SDK props paths, disabled imports, duplicate/relocated declarations and overrides
are rejected before transaction creation; customizations are never repaired automatically.
A missing old SDK does not prevent explicit reassociation
to a valid destination. Already associated projects are not written.

The confirmed props and project snapshots are rechecked with file handles excluding
writers/replacement. The operation shares the native Debug/Release operation locks
and a project association lock also held by C++ integration. The GUI excludes other
actions and closing while confirmation or mutation is active. Python is unchanged.

A project-local journal records exact before/after bytes. Same-volume no-overwrite
renames preserve the old props as a backup and promote a complete candidate. This
does not promise atomic availability or power-loss durability: an interruption
between renames can temporarily leave props absent. Native checks reject pending
recovery. Explicit **Change project SDK…** recovery restores the old file before
promotion, or keeps the complete new file after promotion; foreign changes and
unknown recovery content are preserved and block automatic recovery. No partial
props contents are published. Recovery never builds or integrates.

After a change, reload the project in Visual Studio and Build the selected x64
configuration, then Integrate explicitly. Previous SDK outputs remain rejected by
the existing input provenance checks. Sources, identities, Test plans, custom
properties, preferences, existing SDKs/environments and integrated catalogs are not
migrated or deleted. See the distributed `FIRST_USE.md` for the user steps.

New evidence is retained separately under
`artifacts/acceptance/dev017-sdk-association/`; its report records exact final tests,
intermediate failures, source/binary bindings and remaining observation limits.
The subsequent layout blocker correction has separate source/binary SHA-256 evidence
in `artifacts/acceptance/dev017-sdk-association-layout/`; its report distinguishes new
runs from earlier results. No historical evidence is replaced, and this correction
does not declare acceptance.

## Focused publication failure diagnostics (2026-10-10)

Based on `fd61e16`; the SDK association correction is accepted and DEV-01.7
remains pending. Rename failures now retain the Windows error at the failed
no-overwrite operation, with the native system message, publication/recovery
phase, source and destination. Native messages use the Windows language.
Sharing/locking errors, access denied, occupied destinations and unknown errors
have separate guidance. Access denied does not by itself prove an ACL cause.

The original failure remains first when recovery also fails. **Recovery finished**
means the existing recovery checks completed; **RECOVERY REQUIRED** means preserve
the journal, cursor, catalog and backups for inspection. Do not delete unknown
content or locks. A committed transaction retains its existing committed semantics.
There are no automatic retries, process closures, permission changes or elevation.

A single best-effort DELETE-access sharing probe of the source may identify a
resource with a currently incompatible open handle. This later observation does
not replace the original error or prove which process caused it. The probe does
not enumerate descendants or processes; blocking process is **unknown**. Failure
or lack of evidence is reported as **unknown** and does not gate recovery. The
query has a fixed call count, not a guaranteed filesystem response time.
No cause or responsible process is established for the historical incident.

Separate source/binary hashes, new Debug/Release results and unsuccessful attempts
are retained in `artifacts/acceptance/dev017-publication-diagnostics/`. Earlier
evidence is unchanged. This diagnostic correction does not accept DEV-01.7.

## Historical preservation incident - blocked at the time of testing

An intermediate version of the **test harness**, not the MSI, ran `New-Item -Force`
on `HKCU\Software\ARTest\ARTestDev` while preparing a marker. That operation emptied
existing preferences. The final check detected the difference; original preferences
could not be recovered because their values had not been backed up. The owner
confirmed that the previous selection is not remembered. Values will not be invented,
and the suggested workspace will not be written as though it were the previous
preference. Projects and the separate profile store were not targets of this operation.

The corrected source harness only reads preferences and neither creates nor modifies
registry keys. `artifacts/acceptance/dev017/preferences-incident.md` records the incident.
The `installer-final` attempt wrote `results.json` before the failed final check and
**does not demonstrate a complete passed gate**. Earlier checks and later repetitions
are reported separately. This incident prevents claiming that all preexisting work
was preserved.

The corrected `installer-readonly-repeat` passed with the final MSI on C: and D:.
It only demonstrates that current preferences were unchanged during that repetition;
it neither restores nor proves preservation of the lost values.

## Distribution

The new kit's authority is
`source/ARTest.SDK/development-kit/authoring-kit-version.json`: version 0.5.0, Windows
x64, evaluation. `development-kit-version.json` and its historical 0.4.0 kits are
unchanged. Their validators are not relaxed.

`package-authoring-sdk.ps1` reuses `StageDevelopment.ps1` and its accepted wheel hashes;
it transforms only a new staging owned by that invocation. New `artest-authoring-sdk.json`
declares schema v1, kit version, Release configuration, component versions, relative
paths and a complete SHA-256 inventory. The descriptor does not hash itself; ZIP/MSI/
evidence bind it. ARTestDev explicitly recognizes this format and retains recognition
of private staging. Both reject additional, missing or changed files, escapes, duplicates
and reparse points. It does not search for another SDK after detecting corruption.

| Category | Purpose |
| --- | --- |
| ARTestDev.exe | Welcome, form, Generate, Edit, Integrate and explicit Test plan |
| ARTestDevNative.exe + targets | IDE Build and local metadata/provenance publication without PowerShell |
| C++ headers, props and templates | Build external projects without Engine or checkout |
| Python tools, SDK modules and templates | Create and prepare with external CPython |
| Three original inventoried wheels | Python SDK 0.2.1, protobuf 6.33.4 and pywin32 311; private offline preparation |
| Qt 6.8.3 Core/Gui/Widgets/Concurrent and qwindows | GUI application/helper dependencies |
| Five Visual C++ CRT DLLs | Start ARTestDev/Qt without installing the Qt SDK or a compiler |
| Inventory, guide, SBOM and notices/licenses | Integrity, attribution, identification and first use |

CLI/Engine, interpreter, prepared environments, development Qt, compilers, caches,
tests and results are excluded. Python worker modules within the accepted wheel remain
mandatory preparation inputs; no independent worker executable is included. Wheel
licenses remain inside their original distributions. LGPL/GPL texts came from GNU;
Qt SBOM includes attribution and nonstandard license texts. Public redistribution
review and ARTest terms remain out of scope.

## Local installer

The builder uses Windows Installer Automation **5.0** and Windows' `makecab.exe`.
The authoring kit authority pins exact version/hash pairs for `msi.dll` builds
5.0.19041.7725 (historical), 5.0.19041.7846 (candidate 010) and
5.0.19041.7940 (candidate 014, verified Microsoft Windows catalog signature). Other pairs
are rejected. The builder records both tool hashes. No third-party tool is installed. MSI construction is separate from the
Engine solution and normal build. `ARTestDevInstallGuard` belongs exclusively to
ARTestDev CMake, uses Win32/MSI with static CRT and only validates the destination.
Windows Installer owns copying, registration, rollback and uninstallation.

Build references: [Windows Installer API](https://learn.microsoft.com/en-us/windows/win32/msi/installer-object),
[x64 packages](https://learn.microsoft.com/en-us/windows/win32/msi/64-bit-windows-installer-packages),
[package attributes](https://learn.microsoft.com/en-us/windows/win32/msi/word-count-summary).

The MSI is per-user, does not modify PATH and does not install prerequisites. Its dialog
allows entering a drive/folder; it installs the inventory in the `sdk` subfolder. The
helper rejects inaccessible, occupied or reparse-point local destinations before copying.
There are no download actions, PowerShell, automatic updates, Test plan launches or
requested elevation for prerequisites.

Uninstallation enumerates MSI components only; it performs no recursive deletion,
does not touch ARTestDev QSettings/profiles, and preserves projects and unknown files.
Future revisions use versioned folders/components, preserving earlier versions while
projects reference them. No automatic migration or compatibility with a nonexistent
future version is promised. To reinstall the same version elsewhere, first uninstall
that version through Windows.

ARTestDev resolves resources relative to its executable, allows creating/opening/editing
without CLI, and retains Integrate with a separate installation. Distribution adds no
preparation or registration screens. Suggested workspace remains
`C:\Users\Public\ArtestDev`; Studio is disabled and Run Test plan is explicit.

## Maintainer build

End users do not execute these commands. Use ARTestDev Release binaries, Qt 6.8.3
msvc2022_64, accepted local wheels and the Visual Studio x64 redist. Prerequisites are
not downloaded during building, installation or use.

```powershell
.\scripts\package-authoring-sdk.ps1 `
  -Executable '<build>/Release/ARTestDev.exe' `
  -QtRoot '<Qt>/6.8.3/msvc2022_64' `
  -Wheelhouse '<verified-wheels>' `
  -CrtRoot '<VC>/Redist/MSVC/14.44.35112/x64/Microsoft.VC143.CRT' `
  -OutputDirectory 'artifacts/sdk-packages/dev017/<new-candidate>'
.\scripts\package-authoring-installer.ps1 `
  -PackageDirectory 'artifacts/sdk-packages/dev017/<new-candidate>' `
  -InstallGuard '<build>/Release/ARTestDevInstallGuard.dll'
```

Each candidate requires a new destination. `package-evidence.json` links ZIP, inventory
and inputs; `installer-evidence.json` links MSI, helper, builder, MSI engine, makecab
and inventory. Incomplete attempts are retained.

## Historical candidate and results

Original local delivery: `artifacts/sdk-packages/dev017/candidate-006/`.
MSI: `ARTestDevelopmentKit-0.5.0-evaluation-windows-x64.msi`.
There are 63 inventoried files plus the descriptor. SHA-256:

| Artifact | SHA-256 |
| --- | --- |
| MSI | `aae32ed1f773e5f5b34cbc12fc5ffc18592f5041aed27f31e810877b6bdf4e18` |
| ZIP | `2f6e0716c30103640ccb1e23d91b0f7468f80448666585401bb674a784e2877b` |
| Payload descriptor | `bf63d7e0456324273ba6d552238113fb0bd1aff7f24e24ad3fd37bcea5b92c05` |

Candidates 004, 005 and 006 have byte-identical descriptor/payload; the installer
builder changed, not the SDK. Content 004 tests are not presented as MSI 006 tests:
006 has its own lifecycle gate in `artifacts/acceptance/dev017/installer-readonly-repeat/`.

| Check | Result and evidence |
| --- | --- |
| Root Debug and Release build | 263 passed per configuration, 31 disabled; `root-*-host.log`, XML/HTML |
| ARTestDev Debug and Release suites | 8/8 per configuration, including GUI, preparation, authoring, native mode and staging; `ctest-*.log` and `tests/` |
| Frozen SDK 0.2.1 Release consumer against Debug/Release Engine | 8/8 per cell; consumer not rebuilt |
| Installed SDK authoring | 55 passed, 0 skipped; `installed-authoring.txt` |
| Installed integration, Python/C++ × three variants | 44 passed, 0 skipped; `installed-integration.txt` |
| Negative distribution inventory | 22 passed including initialization/cleanup; `distribution-negative.txt` |
| SDK extracted on C:, different CWD, checkout sources locked | 55 passed; 5 additional native cases with Python locked; `external-C.log` and its external directory |
| Final ZIP extracted on D:, spaces and different CWD | 61 authoring and 5 additional native cases passed; `D:/ARTestDev017 external D final/` |
| Final external C++ integration without accessible Python | Three variants + initialization/cleanup passed (5/5); external `native-integration.txt` |
| Final external Python integration without accessible MSBuild | Three variants + initialization/cleanup passed (5/5); external `python-integration.txt` |
| MSI 006, C:/D:, spaces, occupied destination, repetition and uninstall | Passed corrected read-only repetition; foreign files/external project/current preferences preserved |
| Preservation of state from before the entire task | BLOCKED by harness incident; original preferences not recovered |
| Visual installer observation | PENDING; desktop-tool attempt timed out waiting for application authorization |
| Human first use in Python and C++ | PENDING; not replaced by tests |

Installed tests include read-only SDK ACLs, external projects, missing/incompatible
prerequisites, editor/destination selection, stale native output, repetition, new
revision, cancellation/rollback, multiple projects and process auditing. No PowerShell
appears among integration-journey descendants; delivery PowerShell scripts are
maintainer tools. Test plan execution is not added to integration.

The external test exclusively locked all 488 tracked checkout files and confirmed
rejection of an `Authoring.cpp` read. It copied harnesses, support DLLs and CLI/Engine
to external directories, restricted PATH to Windows and used another CWD. All three
C++ variants integrated with the Python executable locked; all three Python variants
with MSBuild locked. Machine tools were not uninstalled; this isolation is not presented
as a clean VM. Process records supplement locks and check no Python in C++ journeys
and no compilers/MSBuild in Python journeys.

`artifacts/acceptance/dev017/evidence-index.json` binds exact artifacts, binaries,
sources and reports through SHA-256. `source-inventory.json` retains the source snapshot;
`evidence-index.sha256` records the index hash. The index includes retained integration
records/receipts, not exhaustive hashes of every temporary environment. Complete package
inventories are verified by tests and the distribution descriptor.

**Automated status:** listed functional checks passed; overall acceptance blocked by
the preservation incident. **Human status:** pending, including visual installer review.
DEV-01.7 is not declared ACCEPTED.

Failed attempts are retained: staging variable collision (001), SQL/COM construction
errors (002), incorrect MSI directory parent (003), sandbox FileTracker/Windows Installer
restrictions and `installer-final`, invalidated by the incident. Later candidates
correct packaging errors; these corrections do not resolve lost preferences.

## Affected source files

- `source/ARTestDev/SdkLocation.cpp`: recognizes the new inventory without weakening old formats.
- `source/ARTestDev/CMakeLists.txt` and `distribution/InstallGuard.cpp`: private MSI destination guard.
- `source/ARTestDev/tests/AuthoringTests.cpp` and `IntegrationTests.cpp`: distributed SDK tests.
- `source/ARTest.SDK/development-kit/authoring-kit-version.json`: new kit authority.
- `scripts/package-authoring-sdk.ps1` and `package-authoring-installer.ps1`: ZIP/MSI and SHA-256 links.
- `scripts/test-authoring-installer.ps1` and `test-authoring-sdk-external.ps1`: distribution gates.
- `source/ARTestDev/distribution/FIRST_USE.md`, `DISTRIBUTION-NOTICES.md`, `LGPL-3.0.txt` and `GPL-3.0.txt`: included guide/notices.
- `docs/sdk/development-kit.md` and this document: authoring entry point and DEV-01.7 delivery.

No commits or push. Preexisting untracked manual documents were retained. Artifacts
and test evidence remain outside source changes.

## Human observation

The distributed guide is `source/ARTestDev/distribution/FIRST_USE.md`. It requests an
identifiable change in a result message, not global metadata replacement. Record
participant, preexisting prerequisites, MSI/hash, SDK/CLI destinations, language,
variant, IDE, exact file/edit, actual steps, diagnostics, integrated revision and any
assistance. Add a Test plan only when explicitly requested.

**PENDING:** no outside user has been observed completing Python and C++. No automated
test substitutes for that record. Required intervention, shell commands or internal
JSON edits block the gate until corrected and repeated.

Pending record, without participant or observed steps:

| Journey | Identifiable edit | Actual steps and time | Assistance received | Result |
| --- | --- | --- | --- | --- |
| Python | Pending | Pending | Not observed | PENDING |
| C++ | Pending | Pending | Not observed | PENDING |

Do not interpret "Not observed" as "unassisted". Complete the record in separate
manual evidence, not source changes, and bind it to the SHA-256 of the MSI used.

## Architect review

Architect: review only DEV-01.7 against the current candidate revision, local changes, this guide and
SHA-256 evidence for the exact candidate. Check the minimum package, x64 installer
with selectable destination, uninstall preservation, runtime/prerequisite separation
and Generate -> Edit -> Integrate without PowerShell or automatic execution. Compare
matrices, retained failures, inventories, frozen compatibility and the separate human
observation status. Return **DEV-01.7 ACCEPTED** or **DEV-01.7 REQUIRES FIXES**, with
verifiable findings. Do not accept without completing the mandatory human gate.

## English-language follow-up (2026-10-02)

At the owner's request, ARTestDev application text, generated authoring guidance,
distributed first-use instructions and maintained DEV-01 documentation are English.
Matching test expectations/progress triggers are translated. User content, Unicode
fixtures, historical packages and original evidence retain their original bytes.
Windows dialogs and external tool diagnostics retain their configured language.

The English candidate is `artifacts/sdk-packages/dev017/candidate-008-english/`.
It retains version 0.5.0 as an unpublished evaluation candidate; historical candidate
006 is preserved. Exact bindings:

| Artifact | SHA-256 |
| --- | --- |
| MSI | `da1fcaa368f30cdf29b92a6582049f6ee260bfc8578150362d27e23042b32ab0` |
| ZIP | `09cead2cf8950d8214482bf003a9a773ab8742962f8a15593bcc9f74e1be7629` |
| Payload descriptor | `3e6e7ed5b9e43ae0308b8c8170e92bab2f506309bd31128aa529bc20a5380705` |

New results, intermediate failures, exact source/binary inventory and limits are in
`artifacts/acceptance/dev017-english/README.md` and its evidence index. Root Debug/
Release gates each passed 263 tests (31 disabled). Final Test plan supplements each
passed 20 cases. The final MSI passed its own C:/D: lifecycle gate; its 63 inventoried
files match the descriptor. English verification does not substitute for the required
human observation or resolve the earlier preference-preservation incident. DEV-01.7
remains **not ACCEPTED**.

The final external English package passed 61 authoring cases, five additional native
cases with Python locked, and all three integration variants per language (5/5 for
C++ with Python locked; 5/5 for Python with MSBuild locked). Checkout access was denied
for all 488 tracked files. Final publication-cancellation supplements passed 3/3 in
Debug and Release against those newly generated fixtures. The initial supplement's
missing-fixture failure remains recorded rather than counted as a pass.
