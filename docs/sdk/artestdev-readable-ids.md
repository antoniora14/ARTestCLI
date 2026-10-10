# Generate — readable identifiers before DEV-01.5

Status (2026-09-27): ACCEPTED by the Architect, including one-pass substitution
and its Debug/Release evidence. DEV-01.1/01.2/01.2-A/01.3/01.4/01.4-A remain
ACCEPTED; DEV-01.5 was still pending at this closure.

[DEV-01.4-B — Simplified authoring and managed identities](artestdev-dev01-4-b.md)
is also ACCEPTED; it simplifies subsequent code edits with optional Description
and preserves historical IDs. This guide retains accepted Generate behavior and
tests. The next authorized implementation at that point was DEV-01.5.

The form accepts project and selected component names. For example, `Bench Power`,
`Power Supply` and `Power-On` suggest `bench-power`, `bench-power.power-supply` and
`bench-power.power-on` in both Python and C++. Visible names retain spaces and case.
Initial component values are `Simulated Source` and `Measure Value`.

Generate reuses normalization: Unicode decomposition, diacritic removal, lowercase
ASCII and hyphen separation. A name without ASCII letters/digits is rejected rather
than replaced by a generic name. Names beginning with a digit retain the `extension-`
prefix. A single-word extension gets the descriptive `-extension` suffix because the
existing Python validator requires at least one dot or hyphen. Neither that validator
nor any public format changes.

Suggested IDs are visible. **Advanced options: edit IDs** allows overrides; edited
fields remain when names change. Components without overrides follow the selected
extension ID. **Restore suggested IDs** discards form overrides. Disabling advanced
options prevents editing but retains values. Unselected components are disabled.
Empty IDs, uppercase letters, invalid separators and duplicates prevent Generate.

Generate fixes IDs once and writes references into sources, configuration and Test
plan. Metadata/schema generation and preparation retain accepted mechanisms. Opening,
Edit and Build neither recalculate nor migrate IDs, including historical `local.<value>`.
Private staging and Visual Studio UUIDs remain. Existing destinations are not replaced
and collisions are not resolved by random suffixes. The local check reads only
`artest-sdk-project.json` in immediate workspace subdirectories (maximum 1024), without
registration or installation discovery. This is neither a global ID reservation nor
a guarantee against concurrent creation at different destinations. Installation
collisions belong to DEV-01.5.

New owned contracts retain descriptive versioned names:
`<extension>.contract.simulated-source.v1`. Schemas preserve roles and versions with
the descriptive extension prefix. `Power-On` is only a name: the template still
simulates/reads values and does not implement power switching. Command-only retains
`com.example.artest.contract.value-source.v1`, operation
`com.example.artest.instrument.value-source.v1/read`, and the compatible reference
driver. Shared contracts are not renamed.

No changes to Engine, ABI/API/IPC, formats, publication, recovery, integrity hashes
or environment selection/preparation. Generate requires no CLI. New candidate staging
inventories are produced by the existing assembler at a new destination; accepted
kits/evidence are neither repaired nor replaced.

## Validation and evidence

Adjustment files: `source/ARTestDev/Authoring.h/.cpp`,
`source/ARTestDev/AuthoringWidget.h/.cpp`, `AuthoringTests.cpp`, `UiTests.cpp`,
`PreparationTests.cpp` and `NativeTests.cpp` under `source/ARTestDev/tests/`, this guide,
`docs/sdk/artestdev-dev01-2.md` and `docs/planning/artestdev-roadmap.md`. Template resources,
preparation/Build services, targets and integrity validators were unchanged.

Previous candidate evidence remains in `source/ARTestDev/build/readable-ids-evidence/`;
independent staging is `source/ARTestDev/build/readable-ids-staging/{Debug,Release}`.
No commit/push, contact with other tasks, registration or manual Test plan/hardware
execution occurred.

Required AGENTS root commands passed Debug and Release: 242 tests passed and 31
disabled per configuration, with ABI, thin host, SDK boundaries, distribution and
XML/HTML consistency. None of those subsystems changed. Initial full regression passed
6/6 CTest suites per configuration: authoring (42 cases), UI (4), native generation
without interpreter (5), preparation (16), inspection/processes and staging assembly.
The initial native matrix passed all three variants per configuration, including
read-only SDK, integrity, diagnostics and descriptor validation with separate CLI.

Subsequent review added regressions for visible names matching template text. Names
are inserted into the specific component after identity substitution; an inserted
name is never reinterpreted as a template token. `initial-*` and
`before-python-name-fix-*` logs preserve earlier runs and do not replace final-candidate
checks. The first build failed because sandbox restrictions denied MSBuild FileTracker
access; later builds used the same toolchain outside that restriction. The existing
windeployqt translation warning remains; no new C++ compiler warnings.

Edit is verified with the existing editor probe: arguments, asynchronous launch,
failures and preservation of files/IDs on opening. No manual Visual Studio/Python IDE
editing session was performed and plugins are not certified. Build uses real MSBuild;
preparation uses external CPython 3.13.15 x64 with GIL. Integrity/failure tests use
fixtures, without hardware. Prior broad coverage and focused final checks do not
reopen DEV-01.4-A performance/retention acceptance.

### Previous candidate results (superseded by the correction below)

Debug and Release compile without errors. After both name-substitution corrections,
final focused checks pass in both configurations:

| Check | Debug | Release |
| --- | --- | --- |
| CTest Generate/Edit and native generation without interpreter | 3/3 suites | 3/3 suites |
| Authoring: six variants, names, overrides, collisions and guards | 44 cases | 44 cases |
| UI / native generation without interpreter | 4 / 5 cases | 4 / 5 cases |
| Preparation/reuse of three Python variants | 5 cases | 5 cases |
| Build/validation of three C++ variants | 5 cases | 5 cases |

No failures/skips; QTest counts include initialization/cleanup. Final native tests
check visible names, IDs, required contracts and schemas, validate descriptors against
separate CLI/Engine, and preserve source/configuration/Test plan bytes, including a
historical `local.*` ID. Python tests check published IDs, preparation/reuse and input
preservation. Generated Test plans are not executed.

`candidate-source-hashes.json`, `candidate-binary-hashes.json`, `candidate.patch` and
`evidence-hashes.json` identify the candidate. `generated/` holds copies of sources,
configuration, Test plans and final metadata/schemas; `retained-fixtures.json` locates
originals. `process-audits.json` preserves counts and hashes of native audits. README
distinguishes earlier broad regressions from final focused checks. ACCEPTED stage
inventories/evidence are unchanged.

To reproduce, use documented local CMake and existing prerequisites without downloads.
Set `ARTESTDEV_TEST_STAGING`, `ARTESTDEV_TEST_PYTHON`, `ARTESTDEV_TEST_CLI` and
`ARTESTDEV_TEST_MSBUILD` to logged paths; run authoring/UI/native-only CTest for each
configuration, `ARTestDevPreparationTests generatedIdentities` and
`ARTestDevNativeTests readableIdentities`. Root gates use exactly AGENTS' two
`scripts/build.ps1` commands, Debug/Release and x64.

### Blocker correction: overrides matching template identities

The previous candidate did not cover chained substitutions. In C++ driver+command,
`extensionId=bench-power`, `driverId=com.example.artest.command.read-value` and
`commandId=bench-power.power-on` turned the driver into the command during Generate.
Prior evidence remains as history and does not demonstrate this correction.

`Authoring.cpp` now substitutes complete literals in a single pass over each original
source/header and `MultipleInstruments.json`. Inserted values are never reinterpreted,
even when another ID is their prefix. Incompatible-template diagnostics and existing
validators remain: no valid ID is prohibited merely because it matches a template
identity. Visible names are inserted afterwards; command-only retains shared contract
and operation. Opening or building does not migrate/recalculate identities.

Regressions share `tests/IdentityOverrides.h`: exact reproduction, component swaps,
original contract/schema/extension IDs and partial matches. Authoring checks six
override sets across all six Python/C++ variants, including all Test plan instruments/
commands. Native Build compares exact published IDs, contracts and schema IDs and
preserves input bytes. Authoring CTest timeout increases to 360 seconds for 36 additional
generations. Other limits/mechanisms are unchanged.

New staging: `source/ARTestDev/build/readable-ids-fix-staging/{Debug,Release}`. Corrected
candidate logs, generated sources, metadata, audits and hashes remain in
`source/ARTestDev/build/readable-ids-fix-evidence/`. Changes are limited to `Authoring.cpp`,
authoring/Build tests, their shared matrix, CTest timeout and this guide.

Corrected-candidate results (Debug and Release, no QTest failures/skips):

| Check | Debug | Release |
| --- | --- | --- |
| Full authoring, including 36 override scenarios | 50 cases | 50 cases |
| Native Build and metadata: nine projects including exact reproduction | 11 cases | 11 cases |
| Python preparation/reuse, three variants | 5 cases | 5 cases |
| UI / native generation without interpreter | 4 / 5 cases | 4 / 5 cases |
| AGENTS root gates repeated for this correction | 242 passed / 31 disabled | 242 passed / 31 disabled |

QTest counts include initialization/cleanup. Debug authoring took 297 seconds and
Release 76; nine native Builds/validations took 462 and 275 respectively. `final-exits-*`
and `root-exits.txt` record exit zero. Reproduction preserves all three specified IDs
in sources/configuration/Test plans/metadata. `generated/<config>/cpp/repro` and its
logs/audits allow review without Test plan execution. Manifest and schemas are generated
and validated through accepted paths; integrity hashes and public contracts are unchanged.

## Architect prompt

Review only readable identifiers in Generate, before DEV-01.5, in
`D:\GitHub\main\ARTestCLI`. Read AGENTS, scope, roadmap, DEV-01.2/01.4 guides and this
guide. Preserve ACCEPTED stages and historical evidence. Check names, shared
normalization, suggested/advanced IDs, six variants, local collisions, consistency
of sources/configuration/schemas/Test plan, preservation during opening/Edit/Build,
and reference command-only contract/operation. Compare Debug/Release tests, Python
preparation, native Build and hashes in `readable-ids-fix-evidence`. Pay particular
attention to overrides matching original component/contract/schema IDs, one-pass
substitution and `MultipleInstruments.json`; confirm Build of the reproduced case
without changing requested IDs. Return **ACCEPTED** or **REQUIRES FIXES** with
reproducible findings and file/line. Do not implement DEV-01.5, execute Test plans/
hardware, commit/push or contact other tasks.
