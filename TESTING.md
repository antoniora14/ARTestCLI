# ARTestCLI automated testing

## DEV-01.7 consolidation

Follow the [DEV-01.7 closure plan](docs/planning/dev01-7-closure.md).
Preserve the original 010 evidence. A changed payload requires a separately
identified candidate. Keep the [historical incident decision](docs/planning/dev01-7-preferences.md)
independent of populated-profile preservation and human observation.
Independent board experiments cannot satisfy these checks. No physical tests.

For 013, run the native Qt tests `compilerTail`, `longNativeInventory`,
`interrupted` and `recoveryGuards`. Include a nonzero root with telemetry,
an authorized and a foreign child together, and a known writable compiler
temporary directory. The external script places integration fixtures under
its fresh external root independently of TEMP. Keep paths with spaces.
Record the full expanded paths of failing catalog schemas. A successful
short-path control never supersedes a long-path failure.

For the schema filename change, run `SdkMetadataTests` and
`OfflineCompilationTests.LegacySchemaFilenamesCanCoexistWithShortNames` in
both configurations. Verify generated schema paths against manifest roles,
IDs and file contents. Repeat the three external C++ journeys under a root
as long as the failed 011 root. Reassociate a copy of a 012 project to 013
using `sdkReassociationIntegration`. Require rejection of stale output and
successful integration after rebuild. Compare identical schema and DLL bytes
at the old 266 and 269 character cases, plus 259 and 260 after shortening.
Record the remaining Engine limit separately.

Use the [current candidate record](docs/sdk/artestdev-dev01-7.md) for identities
and remaining gates. Run the root Debug and Release commands sequentially.
Record fresh builds separately from rerunning existing binaries. Keep original
failure logs if the temporary directory or compiler environment must change.
Run the Python suite explicitly with prepared environments. A native-only
result never certifies Python.

For ARTestDev, build the application-local CMake project with Qt 6.8.3,
x64 v143 and the verified wheelhouse. Run the SDK association suite against
both the Debug staging layout and the Release authoring SDK. Include a Windows
path with backslashes. Confirm rejection of a modified platform in the correct
descriptor for each layout. Preserve compiler and linker tracking when building
external C++ projects.

Use a disposable Windows test account and a clean machine with no existing
registration for the evaluation ProductCode. Do not remove an existing product
to clear a test blocker. A refusal with `DEV017_PRODUCT_IN_USE` is a guard
test only. On a clean machine verify occupied destinations, installation,
repeat, external projects, unknown files, current preferences and uninstall
on C: and another drive with spaces. Archive both `preferences.json` and
`results.json`. Failure or an unavailable check cannot count as acceptance.
Record installer UI and first-use observations separately for each language.

## Structure

The `tests\ARTestCLI.UnitTests.vcxproj` project uses Google Test 1.18, is part of
`source\ARTestCLI.sln`, and links the production `ARTestEngine.Core` library.

- `ScriptDocumentTests.cpp`: JSON parsing, schema, format, version, and typed models.
- `InstrumentFactoryTests.cpp`: injectable registries, lifetime, cleanup, events,
  and fake instrument behavior.
- `CommandFactoryTests.cpp`: semantic compilation, command registration, bindings,
  validation, and atomic rejection.
- `ScriptExecutorTests.cpp`: execution results, events, cancellation, exception
  containment, and execution context.
- `StageCExecutionTests.cpp`: state transitions, cancellation deadlines, retry,
  timeout, failure policies, asynchronous sessions, and cleanup guarantees.
- `StageDExtensionTests.cpp`: ABI negotiation, side-effect-free catalog
  validation, path containment, SHA-256 integrity, duplicate IDs, failure
  containment, native loading, services, cancellation, and unload safety.
- `StageDThinHostTests.cpp`: Engine API 0.1/0.2/0.3 compatibility, detailed
  compilation, controlled sessions, and source-level dependency enforcement.
- `CliThinHostTests.cpp`: compile, run, debug, break, catalog list/validate/doctor,
  validation, cancellation, legacy output, and process exit-code contracts.

The Stage D3.4.2 baseline contains 180 test cases across 38 suites.
`StageD32Tests.cpp` adds schema, metadata-only compilation, transaction ownership,
catalog revision, native lifetime, and ABI-prefix regressions. The official build
also executes `scripts/verify-core-boundary.ps1`.

- `SdkAuthoringTests.cpp`: strict parameter reads, explicit results, local
  commands/drivers and deterministic cancellation/deadline testing.
- `SdkAbiAdapterTests.cpp`: metadata, opaque-handle ownership, lifecycle,
  partial initialization cleanup, errors, malformed input and service release.
- `SdkAuthoringIntegrationTests.cpp`: the SDK example loaded by the unchanged
  Engine, fresh sessions, schema rejection, CLI execution and architecture checks.

The SDK example and these three test sources compile with `/W4 /WX`. The
official workflow also runs `scripts/verify-sdk-authoring.ps1`.

- `ReferenceExtensionTests.cpp`: migrated behavior, service ordering, state,
  typed validation, cancellation, partial initialization and cleanup failures.
- `ReferenceExtensionIntegrationTests.cpp`: all four real DLLs, alias/canonical
  compatibility, malformed CAN frames, initialization and timeout failures.

The reference components and new tests also compile with `/W4 /WX`. The boundary
gate rejects private dependencies and handwritten ABI code in reference packages.

## Run from PowerShell

From the repository root:

```powershell
.\scripts\build.ps1 -Configuration Debug -Platform x64
```

Before integrating changes, run both configurations:

```powershell
.\scripts\build.ps1 -Configuration Release -Platform x64
```

The script returns a non-zero exit code if compilation, any test, the report
generator validation, or report consistency validation fails.

To compile without running tests:

```powershell
.\scripts\build.ps1 -Configuration Debug -Platform x64 -SkipTests
```

## Run from Visual Studio Test Explorer

1. Open `source\ARTestCLI.sln` with Visual Studio 2026 Community (Stable).
2. Select `x64` and `Debug` or `Release`.
3. Open **Test > Test Explorer**.
4. Build the solution with **Build > Build Solution**.
5. Confirm that 180 tests from 38 suites are discovered.
6. Select **Run All Tests**.
7. Verify that all 180 tests finish with a `Passed` verdict.

### Project loading validation

The solution contains eleven projects. `Directory.Build.targets` checks evaluated
file items before each C++ build, including builds started directly in Visual
Studio. Duplicate full paths (also across item types, imports or overlapping
wildcards) fail with `ARTESTBUILD001`. Ordinary MSBuild compilation can otherwise
accept duplicates that the Visual Studio project loader rejects.

If Visual Studio has kept `ARTestCmdHardware` or `ARTestDrvSimCAN` unloaded after
the D3.2 project-file correction, right-click each project and select **Reload
Project**, or close and reopen `source\ARTestCLI.sln`. Confirm that all ten
projects load without duplicate-item errors, then run the regression above.
There is no need to delete `.vs` or reset IDE settings for this correction.

## Stage D3.3-A SDK acceptance

Run the focused SDK regression after building:

```powershell
.\scripts\test-sdk-authoring.ps1 -Configuration Release
```

It now runs 62 tests without overwriting the full XML/HTML baseline. This subset does
not replace the complete Debug and Release regressions before integration.
The example is packaged under `artifacts/sdk-examples/x64/<Configuration>`,
separate from the four-package reference catalog.

Use [the seven-case manual protocol](quality/manual-tests/stage-d3.3a/README.md).
It covers solution loading, author-facing source, a real 12 V run, schema
rejection, cancellation/cleanup, fault-test evidence, and a fresh 5 V/12 V run.
Record actual results in the new Word report; do not overwrite earlier evidence.

## Stage D3.3-B reference migration

After building, run the focused reference regression without replacing reports:

```powershell
.\artifacts\bin\x64\Release\ARTestCLI.UnitTests.exe --gtest_filter=Reference*
```

Expected: 20 tests across three suites pass. The two additional SDK schema tests
are included in the 62-test SDK subset and the complete 180-test regression.
Use [the manual protocol](quality/manual-tests/stage-d3.3b/README.md) and its new
Word evidence report. All fixtures use simulations, not physical instruments.

## Stage D3.4.1 metadata generation

D3.4.1 adds seven SdkMetadataTests and extends the real example integration test.
See [metadata generation](docs/sdk/metadata-generation.md) for the build path and
focused command. The new cases compare schemas with the Engine validator and
exercise invalid declarations, collisions and generation without construction.
Existing example tests now execute a package whose metadata is generated from C++.
No additional manual acceptance workflow is required for this internal build slice.

D3.4.2 adds twelve parameterized BuildTools/SdkPublicationTests cases. They cover
stale generated files, invalid generators/schemas/DLLs/verdicts, descriptor order,
rollback, two killed-publisher recovery points, writer exclusion, user-file
preservation and tool timeout. Each case appears separately in Google Test XML
and HTML. Reproduce one from PowerShell with:

    .\scripts\test-sdk-publication.ps1 -Configuration Release -Case InterruptedBackup

These fixtures use unique temporary directories and simulated components only.
The installed-SDK gate also builds the generated example without source-tree
headers/tools and executes its resulting package.

## Stage D3.3-C installed-SDK compatibility

The official build runs:

```powershell
.\scripts\test-sdk-distribution.ps1 -Configuration Release -Platform x64
```

This is an integration gate, not an additional Google Test count. It packages
and inventories the SDK, checks archive paths and hashes, extracts the ZIP,
builds its copied starter with `/W4 /WX`, activates the external DLL, compiles
its plan without initialization, executes a command-to-driver call, and verifies
cleanup. Run Debug and Release when package or public SDK headers change.

## Stage D3.2 acceptance

Use [the exact manual protocol](quality/manual-tests/stage-d3.2/README.md).
Its Word report has per-case results, defect references and screenshot evidence
areas. Do not commit an unfinished evidence report. The source generator and
fixture scripts are versioned separately.

## Stage D3.1 catalog regression

The two non-loading commands are safe for package inspection. `doctor` also
loads the DLLs and checks their ABI descriptors:

```powershell
$cli = '.\artifacts\bin\x64\Release\ARTestCLI.exe'
$extensions = '.\artifacts\extensions\x64\Release'

& $cli extensions list $extensions
& $cli extensions validate $extensions
& $cli extensions doctor $extensions
```

All commands must return `0` for the packaged reference catalog. The validation
report must use `artest.schema.extension-catalog.v2`; `validate` reports status
`validated` and generation `0`, while `doctor` reports status `active` and
generation `1`. Invalid catalogs return exit code `6`.

## Stage D2 thin-host boundary

Every ARTestCLI build executes `scripts\verify-thin-host.ps1` before compilation.
The build fails if a CLI source or project file references ARTestEngine.Core.
Google Test independently checks the same dependency rule and executes every
legacy command through `ARTestEngine.dll`.

From the repository root, the supported command regression is:

```powershell
$cli = '.\artifacts\bin\x64\Release\ARTestCLI.exe'
$script = '.\source\Scripts\TestScript.json'

& $cli compile $script
& $cli run $script
& $cli debug $script
& $cli break $script 1
```

For `debug`, enter `c` at the first prompt. For `break ... 1`, step 1 executes
without a prompt and the CLI pauses at script step 2. All four commands must
return 0. Invalid scripts retain exit code 3, initialization failures retain 4,
and cancelled/failed executions retain 5.

## Stage D1 native vertical slice

Build packages both reference extensions under
`artifacts\extensions\<Platform>\<Configuration>`. Run the public Engine
path from the repository root:

```powershell
$cli = '.\artifacts\bin\x64\Release\ARTestCLI.exe'
$extensions = '.\artifacts\extensions\x64\Release'

& $cli extension-run '.\source\Scripts\ExtensionScript.json' $extensions
```

The process exit code must be 0, the JSON result must report a passed status,
and the step must be com.artest.command.sample.power-cycle. The command resolves
SimPower1 through artest.contract.instrument.power-supply.v1, and cleanup shuts
the driver down before the Engine releases its native modules.

## Reports

Each execution generates:

- `artifacts\test-results\<Platform>\<Configuration>\ARTestCLI.UnitTests.xml`
- `artifacts\test-results\<Platform>\<Configuration>\ARTestCLI.UnitTests.html`

The workflow first tests the report generator with synthetic `PASSED`, `FAILED`,
and `SKIPPED` cases. It then compares Google Test aggregate counters against
every individual case verdict. A contradiction stops the build.

Reports are local artifacts excluded from Git. Attach them as execution evidence;
do not commit them.

## Stage C end-to-end regression

Use the fixtures in `quality\manual-tests\stage-c\data` with the Debug CLI:

```powershell
$cli = '.\artifacts\bin\x64\Debug\ARTestCLI.exe'

& $cli run '.\quality\manual-tests\stage-c\data\retry-success.json'
& $cli run '.\quality\manual-tests\stage-c\data\timeout-stop.json'
& $cli run '.\quality\manual-tests\stage-c\data\continue-on-failure.json'
& $cli run '.\quality\manual-tests\stage-c\data\cleanup-failure.json'
& $cli compile '.\quality\manual-tests\stage-c\data\invalid-policy.json'
```

Expected exit codes are `0`, `5`, `5`, `5`, and `3`, respectively. For the
interactive cancellation case, run `cancel-cleanup.json`, wait until
`Time.WaitMs` starts, and press Ctrl+C. The output must show `CANCELLING`, then
`CLEANING_UP`, the fake power supply `Shutdown`, and final `CANCELLED`; the
process returns `5`.

## Add a test

For native binary compatibility, additionally follow the
[independent compatibility kit](docs/sdk/native-compatibility.md). Its eight
isolated scenarios and harness guards produce separate evidence, not Google
Test counts. Run each intended candidate/consumer configuration explicitly.
These checks require a retained, hash-verified baseline and do not run in the
default build: rebuilding that baseline in ordinary regression would invalidate
the old-consumer compatibility claim.

1. Choose the suite that owns the changed responsibility.
2. Name the test after observable behavior.
3. Do not depend on physical hardware; use fake instruments or local doubles.
4. Run Debug and Release.
5. Confirm that the case appears in Test Explorer, XML, and HTML.

## D4.1 process foundation regression

The normal Debug/Release builds now run 208 Google Tests across 43 suites:
183 existing native tests plus 25 process/protocol/managed-projection/runtime-seam
tests. Both configurations passed, including XML/HTML consistency, ABI layout,
SDK boundary gates and the extracted-SDK template build.

For a focused rerun after building the selected configuration:

~~~powershell
& '.\artifacts\bin\x64\Debug\ARTestCLI.UnitTests.exe' '--gtest_filter=Process*:RuntimeSeam*:ManagedManifest*' '--gtest_output=xml:artifacts/test-results/x64/Debug/D41.Focused.xml'
if ($LASTEXITCODE -ne 0) { throw 'D4.1 focused tests failed.' }
~~~

The worker is a C++ test mode of that executable, not an installed Python host.
Cases cover wire golden bytes, malformed frames, draft manifest requirements,
repeated calls, fragmented pipe input, nested service callbacks, cycle rejection,
parent cancellation, new-work rejection after cancellation, stop during callbacks,
crash/timeout, unresponsive workers, process-tree cleanup, bounded logs and
environment/handshake isolation. Tests start and terminate only owned subprocesses.
No hardware or Python/.NET installation is required for these checks.

Also run the independent compatibility validator with the retained
SDK 0.2.1 native-v1 x64 Release baseline against both candidate configurations.
All eight scenarios passed in each cell after D4.1; the historical host and
extension were not rebuilt. Reports are under each configuration's
native-compatibility directory.

See [D4.1 implementation](docs/architecture/stage-d4-1-process-foundation.md)
for boundaries, pinned dependencies and the D4.2 installation checklist.
This slice needs no additional manual Word report: its acceptance checks are
automated; existing pending evidence is preserved.
