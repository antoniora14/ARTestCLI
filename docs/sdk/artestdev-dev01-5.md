# DEV-01.5 — Integrate to ARTestCLI

**DEV-01.5 ACCEPTED** by the Architect on 2026-09-28, including the Clear fixes.
Implementation baseline: `5f3c022ac3a050dee278878730491b3a8d1421bc`.
DEV-01.1–01.4-B, readable IDs and previous manual evidence are preserved.
The owner authorized commit/push for that unit; this historical closure did not
start DEV-01.6/01.7.

## Usage

1. Generate or open a project and edit its sources through Edit. For C++, Build
   the configuration to integrate (Debug or Release) in Visual Studio.
2. Open **Integrate → To ARTestCLI**. Select a saved/candidate profile or use
   **Select folder… / Select ARTestCLI.exe…**. With multiple candidates, selection
   is explicit. The dialog shows CLI, catalog and configuration; finding an
   executable does not establish compatibility.
3. Click **Integrate**. Python is prepared/reused internally with the selected
   local interpreter. C++ consumes IDE outputs and requires Build if outputs are
   missing, inputs have changed, or integrity/validation fails. It never rebuilds
   automatically.
4. The result shows destination, revision and diagnostics. CONFIRMED requires
   publication and installed discovery. Cancel requests termination and waits
   for recovery before allowing closure or another attempt.

In the authoring, Integrate and post-**Load** inspection message panels,
right-click → **Clear** to empty visible messages, including during an operation.
New messages continue to appear. Clear does not cancel or change status/results,
or delete logs or evidence.

**To ARTestStudio** remains visible and disabled. There is no Studio discovery,
automatic Test plan, hardware access, external dependency installation, elevation,
runtime DLL replacement or Engine/Core/ABI/API/IPC change.

## Orchestration and formats

`IntegrationDialog` fixes the selection during the operation. `IntegrationService`
works outside the UI thread, uses `PreparationService`, `NativeService` and
`TreeProcess`, and does not execute a shell or PowerShell. It verifies SDK
resources, project, CLI capabilities and existing Engine reports. The full catalog
uses `extensions validate` and `compile` on an intrinsic discovery document, as
in `registration.ps1`; that document is not executed. `NativeService` also retains
native descriptor validation. CLI `extensions doctor` does not accept Python
associations: no arguments are invented and CLI is not modified.

Profiles retain `artest.schema.sdk-installations.v1`; state retains
`artest.schema.sdk-registration-state.v1`; associations and manifests are unchanged.
Historical profiles keep their paths. New manual profiles use a local root per
installation at `ARTest/sdk-authoring/i/cli-<hash>/`, separate from the runtime,
SDK and project. `selected` changes only after installed discovery. Search is
bounded to 64 profiles, 32 PATH entries and two known paths; it does not scan
drives or search for Studio. A missing installation offers manual selection,
not automatic installation/download. When profiles share an executable, the
profile is selected explicitly in the list; manually selecting the executable
does not arbitrarily choose a profile.

Python delegates `output_root` to existing tooling; revisions, venvs and receipts
are created directly under `configuration/r/<id>/py`. Environments are not moved
and receipts/launchers are not rewritten. Without `output_root`, PreparationService
retains its accepted project behavior. C++ packages are copied with an inventory
to an installation-owned revision, and IDE output is checked again. Renaming
presentation or Description does not change IDs. Similarity uses the accepted
comparator and only warns; ownership and validation resolve conflicts.

## Publication and recovery

The exclusive Win32 locks from `registration.ps1` are shared for profiles and each
destination. Before replacement, the registered package inventory is checked and a
candidate is validated against the full catalog, including associations and
packages belonging to other owners. Repetition preserves the revision and prior
registration when bytes match.

The historical 13-field journal and its phases are preserved. Snapshots retain
exact state, association and profile bytes for rollback. Phase and topology
determine whether promotion happened; inventory equality never decides alone.
A private `.artest-register-transaction.json.recovery` cursor resumes the
unpromote → restore → files → done steps. Each rename and restoration can be
repeated after interruption. Completed journals and cursors are archived.

Rollback does not delete trees: it renames and retains candidates, backups and
retired evidence. This unit provides no global cleanup or bounded registration
retention promise. Corrupt states, reparse points, foreign files and ambiguous
topologies are preserved and block the attempt with an inspection diagnostic.
There is no promise of atomic availability, power-loss durability, hot reload
or modification of active sessions.

Limits: JSON 8 MiB/64 levels; inventories 8192 entries/2 GiB; hashed file 512 MiB;
each CLI process 120 s and output 1 MiB. Adapters retain their preparation and
validation limits. Unconfirmed termination is reported and keeps the service/locks
busy until settlement is observed. Cancellation neither turns uncertainty into
success nor releases a writer prematurely.

## Verification and provenance

Local evidence: `source/ARTestDev/build/dev015-evidence/`. Independent staging:
`source/ARTestDev/build/dev015-staging/{Debug,Release}`. ACCEPTED staging inventories
and evidence are unchanged. Temporary fixtures are retained; QtTest logs record
their paths.

Final results (details and earlier failures in the [evidence index](../../source/ARTestDev/build/dev015-evidence/README.md)):

| Check | Debug | Release | Evidence |
|---|---:|---:|---|
| AGENTS root gate | exit 0; 243 PASS / 31 DISABLED | exit 0; 243 PASS / 31 DISABLED | `root-*.txt`, `root-exits.json` |
| Integrate matrix | 43 PASS / 0 FAIL / 0 SKIP | 43 PASS / 0 FAIL / 0 SKIP | `integration-*-delivery.txt` |
| GUI selection | 4 PASS / 0 FAIL / 0 SKIP | 4 PASS / 0 FAIL / 0 SKIP | `integration-ui-*-delivery-3.txt` |
| Published cancellation and missing native output | 3 PASS / 0 FAIL / 0 SKIP | 3 PASS / 0 FAIL / 0 SKIP | `cancellation-*.txt` |
| Existing CTest regression | 6/6 in two calls; preparation 17 PASS | 6/6; preparation 17 PASS | `regression-*.txt`, `preparation-*.txt` |
| Shared Python tooling | 66 PASS / 2 SKIP, plus package 5 PASS | same shared run | `python-project.txt`, `python-package.txt` |

Matrices cover all six Python/C++ × driver/command/both combinations, initial
registration, repetition and update. They include command-only using another
package's driver; original project moved aside; missing/incompatible destination;
permission denial and concurrent writer; corrupt/stale outputs; ownership
collision and foreign-file preservation. There are 24 phase/recovery cuts with
equal/different inventories, plus eight publisher processes terminated before/after
promotion with/without a prior catalog. Recovery cuts reproduce the exact state
between renames and restorations and repeat recover twice. These are not power-loss
tests.

Windows Job auditing requires every observed process (`observed=expected`), no
unresolved images and no PowerShell/pwsh. C++ requests have empty Python selections
and reject any Python descendant. Previous configuration is compared byte for byte
after failures/cancellation. Preparation also tests unconfirmed termination,
bounded output and publication handshake.

The two Python skips are symbolic links disallowed by Windows (WinError 1314),
without elevation. Each gate's 31 disabled tests are optional, not passes. The
complete long `ARTestDevNativeTests` suite was not repeated; `NativeOutputs` and
`NativeRetention` are unchanged. Real native matrices, native-only regression and
AGENTS gates did run. Python worker activation, hardware, active sessions and other
runtime versions are outside this evidence; the Python catalog is checked through
preparation and offline compilation, consistent with historical Stage 4C.

Development failures are retained: CMake initially outside PATH; corrected compile
errors; a Windows separator assertion; a Python driver fixture configuration; two
Debug matrices interrupted while production was reviewed; a blocked QFileDialog
fixture and subsequent timeout; and an incorrect first supplement path. The index
identifies superseded logs and the logs supporting delivery. These attempts are
neither hidden nor added to final results.

[delivery-provenance.json](../../source/ARTestDev/build/dev015-evidence/delivery-provenance.json)
records SHA-256 for sources, binaries, external CLI/Engine, Python and the existing
wheelhouse, and verification of all 54 files in each staging. Binaries and exact
sources for the 43-case matrices are retained. The final test adds the cancellation/
missing-output supplement; CTest includes it in future 44-case matrices without
production changes. Complete temporary trees retain receipts, journals, requests,
logs and audits. [commands.md](../../source/ARTestDev/build/dev015-evidence/commands.md)
reproduces the gates. The historical package generated by the root gate is not the
authoring SDK delivered here: that is `dev015-staging/{Debug,Release}`, without
CLI/Engine/Python runtime. Generated evidence is not added to Git.

Affected files:

- New `IntegrationDialog.h/.cpp`, `IntegrationService.h/.cpp`,
  `RegistrationStore.h/.cpp`, `tests/IntegrationTests.cpp` and `tests/IntegrationUiTests.cpp`.
- `Main.cpp` menu, `AuthoringWidget.h/.cpp` accessors, `PreparationService.h/.cpp`,
  `NativeService.h`, `resources/prepare.py` adapter and `CMakeLists.txt` targets.
- This guide. No changes to Engine/Core, public SDK, formats or historical registration.

Behavior references: `source/ARTest.SDK/development-kit/registration.ps1`,
`scripts/test-development-kit-stage4c.ps1`, `artestdev-dev01-3.md`,
`artestdev-dev01-4.md`, `artestdev-dev01-4-b.md`, DEV-01 scope and roadmap.
Integrate does not invoke the historical script; only its profile/transaction
orchestration was ported.

## Usability supplement: Clear

`DiagnosticMenu.h` adds Clear to the standard authoring and Integrate panel context
menus. It only empties the visible document; operations, indicators, results and
files are unchanged. UI tests exercise the menu with a mouse event, clearing,
subsequent messages and preservation of controls/evidence. Results, the initial
attempt with an incomplete Python environment, and supplement hashes are in
[Clear evidence](../../source/ARTestDev/build/dev015-clear-evidence/README.md).
Original staging is preserved; updated staging is in `dev015-clear-staging`.

## Architect correction: Clear per inspection

`Main.cpp` applies `DiagnosticMenu.h` to the panel shown after Load. Clear hides
messages from the current inspection: visually refreshing the same information
does not restore them. A new **Load** or **Check again** action starts another
inspection and restores its results, even if the text exactly matches the cleared
messages. Suppression does not last for the whole window lifetime. Reset happens
at the start of `openProject`, after its active-operation guard, not in `updateView`
or when results arrive.

This is a presentation filter: Clear preserves project, summary, state, actions and
files. `MainUiTests::loadInvalidClearAndSubsequentDiagnostics` has two cases,
`new-Load` and `new-recheck`. Each loads an invalid folder using the real selector,
clears through the context menu, queues a visual refresh of the same information,
and requires an empty panel. It then starts the corresponding explicit action and
requires exactly the previous text again. It also checks different messages after
loading a corrupt manifest, preservation of indicators/selection/actions, and an
unchanged evidence file.

Current Debug/Release evidence and provenance:
[dev015-clear-scope-evidence](../../source/ARTestDev/build/dev015-clear-scope-evidence/README.md).
Staging: `dev015-clear-scope-staging`. Earlier `dev015-main-clear-evidence` is retained
as history; its expectation of suppression after a new check is superseded by this
fix. The adjustment affects only `Main.cpp`, `tests/MainUiTests.cpp` and this guide.
Integration, publication, recovery and the shared helper are unchanged.

## Architect closure

Final review verified all 20 sources/documents of the combined candidate, final
supplement hashes and both staging inventories without discrepancies. MainUiTests:
4 PASS/0 FAIL/0 SKIP in Debug and Release, distinguishing visual refresh from new
Load/Check again actions with identical diagnostics. Root gates retain 243 PASS
and 31 DISABLED per configuration. Applicable prior integration/recovery and other
Clear panel evidence is reused; those services remain unchanged. No known blockers
remain within that scope.

Acceptance updates in this guide, AGENTS and roadmaps postdate sealing and are
documentation only; they do not replace hashes or historical evidence.

## Historical Architect review prompt

Review only DEV-01.5 in `D:\GitHub\main\ARTestCLI`, baseline `5f3c022`.
Read AGENTS, scope/roadmap, this guide and DEV-01.5 results/provenance. Check explicit
UI, manual/persisted selection, reused services, Python at final paths, C++ without
rebuild, full validation, ownership, exclusion, profile rollback and interrupted
recovery with identical inventories. Review failures/skips and actual coverage
before acceptance. Preserve ACCEPTED stages and unrelated changes; do not execute
hardware or Test plans, advance DEV-01.6/01.7 or commit/push. Return **DEV-01.5
ACCEPTED** or **DEV-01.5 REQUIRES FIXES**, with findings verifiable by file/line/evidence.
