# ARTestDev DEV-01.2 — Generate and Edit

DEV-01.1, DEV-01.2 and DEV-01.2-A are ACCEPTED by owner confirmation. This guide
preserves their workflow and evidence. The later [DEV-01.3](artestdev-dev01-3.md)
delivery adds private preparation for review; it does not authorize DEV-01.4 or
later stages.

The ACCEPTED adjustment before DEV-01.5 adds
[readable names and IDs in Generate](artestdev-readable-ids.md). The form lets
authors name components and review/edit their IDs. It does not migrate existing
projects or change ACCEPTED closures. This guide's historical limits and results
are preserved; the linked guide describes only the new adjustment.

## Use without a terminal

1. Open ARTestDev. Welcome shows **Welcome to ARTestDev**, **The Art of Testing**
   and **Create your own Driver, Command or both**. Click that button.
2. Enter a name, Python or C++, Driver/Command/both, and workspace. The initial
   value is `C:\Users\Public\ArtestDev`; it can be changed and is remembered per
   user. Each project occupies a subfolder named after it. The SDK is located
   automatically from ARTestDev.exe; click **Check again** after repairing resources.
3. For Python, select machine-installed CPython **3.13 Windows x64 with GIL**, with
   venv and pip, outside the SDK. You can locate `python.exe` directly. A missing
   or incompatible interpreter blocks Python Generate, but not opening projects
   or C++ Generate.
4. Click **Generate**. Form data is preserved on errors. An existing destination,
   even empty, is rejected. Diagnostics identify permissions, resources or paths
   to correct. If failure occurs after reserving a `.artest-new-*` temporary
   directory, it is preserved for inspection and is not reused automatically.
5. Click **Edit**. Choose a detected candidate or **Select IDE .exe…**. Python
   supports editors such as VS Code/PyCharm; C++ opens Visual Studio through
   `devenv.exe`. The preference is local to the user. The screen identifies the
   behavior file: `src/extension.py`, `SimulatedValueSource.h`, `ReadValueCommand.h`,
   or both headers depending on the variant. Existing Python projects resolve
   the module from portable configuration. Closing ARTestDev does not close the IDE.

Welcome shows only the text and creation button, without a menu bar. On work
screens, **Project > New** opens a fresh form while preserving preferences and
projects; **Project > Load** selects an existing project for inspection/editing.
**Integrate > To ARTestCLI** remains disabled until DEV-01.5; **To ARTestStudio**
is a future option without an action. **Help > About ARTestDev** shows application
information. No tools are downloaded, installers run or PATH changes made. After
manual installation, click **Check again**. An IDE does not replace the interpreter
or compiler.

C++ separately detects MSBuild, the **v145/14.5x** x64 compiler/libraries,
PlatformToolset v145, and Windows SDK 10.x headers/libraries. ARTestDev itself
continues to use Qt 6.8.3 and v143; that toolset does not prove extension
prerequisites. A missing compiler or IDE does not block generation or opening.

## Limits and compatibility

- DEV-01.2-A uses the private staging descriptor. The historical **0.4.0** kit
  reader and its tests remain intact. It does not modify that kit or define the
  DEV-01.7 public manifest. Generate/Edit do not need ARTestCLI.
- Resources are located relative to the actual executable. Sources are generated
  outside the SDK. CLI, Engine and Python are not copied into projects. Preferences
  use per-user QSettings (`ARTest/ARTestDev`); the native SDK is referenced in
  `ARTestSDK.local.props`, excluded from version control by the template.
- Existing guided-creation formats and IDs are preserved. Python delegates
  `create` to `project.py` without preparing environments. Single-component
  variants port the `authoring.ps1` adaptation. C++ adapts the installed template
  in C++. Command-only preserves `com.example.artest.contract.value-source.v1`
  and `com.example.artest.instrument.value-source.v1/read`; its Test plan references
  the existing compatible driver. Driver-only adds no commands.
- **Generate/Edit do not build, integrate or execute Test plans.** C++ projects
  retain the template; this staging excludes the historical Engine-dependent
  publisher. Complete builds belong to DEV-01.4 and are not presented as implemented.
  Each project includes `GENERATE-EDIT.md` to distinguish this workflow from the
  historical README.
- Operational Integrate menus, Studio discovery, preparation, registration,
  execution, installation and new contracts are not implemented.
- Absolute local paths, spaces and another CWD are supported. Reparse points and
  destinations nested with the SDK are rejected. Conservative limits are 190
  characters for the project path and 80 for its name. Native SDK paths reject
  `$`, `%` and `;` because of MSBuild property evaluation.
- Publication uses a same-volume move without replacing the destination. Inventory
  is checked again during generation. This is not a barrier against a malicious
  process from the same user changing paths concurrently. A Python process with
  unconfirmed exit continues to block new operations.

## Delivery validation

Results from 2026-09-21:

| Check | Result |
| --- | --- |
| ARTestDev Debug/Release, C++20, Qt 6.8.3, v143 | Built successfully in both configurations |
| Base DEV-01.1 CTest | Passed Debug/Release |
| Authoring: six combinations and guards | 14 cases passed per configuration, including setup/cleanup; none skipped |
| C++ matrix without a configured interpreter | Three variants passed Debug/Release |
| Generate/Edit UI and preferences | Passed Debug/Release after correcting the launch-callback wait in the test |
| `--smoke-ui`, CWD `C:/Windows/Temp` | Exit 0 in Debug and Release |
| `scripts/build.ps1` regression, Debug/Release x64 | 242 tests passed and 31 disabled per configuration; ABI, thin-host and XML/HTML consistency correct |
| Whitespace in tracked and new text changes | No findings |

Tests covered occupied destinations (including a publication conflict), non-writable
ACL, a junction in a workspace ancestor, escapes, reserved names, case-insensitive
starter collision, names with the same stem and distinct IDs, spaces, different
CWD, SDK on D: with temporary projects on C:, custom workspace, command-only
contract, IDE failures, second opening with an active editor, isolated preferences
and renewed component checks. Workflow auditing finds only the Python probe,
`project.py create` and detached editor launch: no preparation, build, registration,
Test plan, shell or installer invocation. Generation tests verify the absence of
`.venv`, outputs and copied CLI/Engine/Python files in the project.

Validation incidents: FileTracker produced `E_ACCESSDENIED` inside the sandbox;
builds ran outside that restriction. An initial authoring suite without per-case
logging stopped making progress and was stopped. Logs and a 180-second CTest limit
were added. Isolated execution revealed that Windows disallowed symlink creation;
the test now uses an owned junction and passes. UI-test INI isolation was also
corrected, and only its temporary registry preferences were removed. `windeployqt`
warns about a missing Qt translation catalog; this does not affect this application's
build or smoke test.

Authoring tests use `ARTESTDEV_TEST_KIT` (intact historical kit) and
`ARTESTDEV_TEST_PYTHON` (external CPython) without altering their content. CTest
retains logs in `source/ARTestDev/build/authoring-<config>.txt` and `ui-<config>.txt`.
Without a configured kit these tests explicitly skip; that run does not count as
Generate/Edit acceptance. The native matrix empties its interpreter selection and
does not invoke Python. IDE tests use a separate test executable, verifying
arguments, launch failures and survival after releasing the launcher, including
a second opening while already active. They do not certify real IDE plugins,
indexing or builds. Visual smoke uses the actual Qt window.

The tool combination and CMake maintenance procedure remain in
[DEV-01.1](artestdev-dev01-1.md). Generate/Edit users do not need those commands.
Binaries, logs and screenshots under `build/` are local ignored outputs, not
source files for commit.

## Correction of the two review blockers

Explicit Python selection is preserved during rechecking and saved in local
preferences. Generate remains disabled until a compatible probe finishes. Results
from a previous selection are discarded using a selection revision, including
switching from A to B and back to A.

The UI test waits for observable states with timeouts and compares normalized
paths. It covers switching from a simulated incompatible CPython 3.12 probe to
real CPython 3.13, rechecking, discarding stale results and reopening with the
persisted selection. The incompatible executable is a test double, not a test of
a real Python 3.12 installation.

Correction validation (2026-09-21): Debug/Release builds succeeded; CTest passed
4/4 in both configurations with a historical kit and configured interpreter, with
no acceptance skips. Debug/Release UI smoke from another CWD exited 0, and tracked
and new whitespace checks had no findings. SDK and Engine were not rebuilt.
Previous Generate/path-separator failures and new results were preserved in
`source/ARTestDev/build/dev01-2-blockers-20260921-171925/`.

## Architect review prompt

The following prompt is historical DEV-01.2; for the amendment use the final prompt.

Review only DEV-01.2 in `D:\GitHub\main\ARTestCLI`, preserving the previous working
tree. DEV-01.1 is ACCEPTED. Read AGENTS.md, scope, roadmap and this guide; inspect
`source/ARTestDev/` and the editor fake in
`tests/TestSupport/Fakes/ARTestDevEditorProbe.cpp`. Evaluate Welcome/Form/Generate/Edit,
six variants, IDs/command-only contract, paths/publication without overwrite,
separate prerequisites, local preferences, asynchronous behavior and IDE lifetime.
Compare Debug/Release logs with documented limits: intact historical kit, no new
manifest, builds/integration/preparation/Studio or Engine/API/ABI/IPC changes.
Return **DEV-01.2 ACCEPTED** or **DEV-01.2 REQUIRES FIXES**, with verifiable findings
and file/line references. Do not implement DEV-01.3 or commit/push.

## DEV-01.2-A — automatic resource location and private staging

DEV-01.2 and DEV-01.2-A are ACCEPTED by owner confirmation. The later
[DEV-01.3](artestdev-dev01-3.md) delivery adds the private preparation service and
offline resources in new staging, preserving Generate/Edit described here. The
following figures and paths are historical DEV-01.2-A evidence.

The Architect resolved the historical-format blocker by authorizing a private
development directory. The previous stop was correct under the instruction not
to invent formats. This decision permits provisional `artestdev-staging.json`
without making it the 0.5.0 ZIP or DEV-01.7 public format/installer.

`SdkLocation.cpp` validates from the real ARTestDev.exe location. Inspection and
Generate share that service. There is no selector, SDK preference, environment
variable, PATH, CWD, personal path or checkout search as a resource fallback.
`beginCreation` revalidates the origin: private staging or historical kit, without
changing `inspectKit`. The path-injected constructor exists only when building
the UI test with `ARTESTDEV_TESTING`; it is absent from the user executable.

Errors explain the cause and repair/reinstallation. Generate is blocked; opening
and editing existing projects and selecting external tools remain possible. The
workspace retains `C:\Users\Public\ArtestDev` as an editable per-user persisted
suggestion. The old `sdk` preference is ignored and preserved without reading,
writing or deleting other preferences.

### Layout and provenance

Each configuration has an independent tree:

```text
source/ARTestDev/build/development staging/<Debug|Release>/
  ARTestDev.exe
  Qt6{Core,Gui,Widgets,Concurrent}[d].dll
  platforms/qwindows[d].dll
  notices/                         # local notice and configured Qt SPDX
  native-sdk/
    sdk-version.json
    include/                       # public headers and nlohmann/json
    build/native/ARTestSDK.props    # includes and editing properties
    templates/ARTestExtension/      # eight explicit starter files
    THIRD_PARTY_NOTICES.md
  python/
    tools/{project,package}.py
    templates/minimal/             # six explicit files, including .gitignore
  artestdev-staging.json
```

`StageDevelopment.ps1` enumerates 43 files: the newly built executable,
DLL/plugin/SPDX from configured Qt 6.8.3, headers/props/starter/notices from
`source/ARTest.SDK`, `source/ThirdParty/json.hpp`, and tools/templates from
`source/ARTest.Python`. Single-component Python variants remain embedded as Qt
resources in the inventoried executable. Generate needs only the external CPython
standard library, not a wheel or preparation at this stage. No complete historical
package is copied and then trimmed. CLI, Engine, ARTestSdkValidate, interpreter,
prepared environment, extension outputs and publication tools are excluded.
Notices/SPDX are preserved; this private folder is not claimed to have passed
Qt/ARTest public-distribution requirements.

The descriptor contains internal version 1, windows-x64, configuration,
nativeSdk 0.4.0/pythonSdk 0.2.0/Qt 6.8.3 versions, relative paths and SHA-256 for
all files except itself. The inspector also checks the required list, rejecting
missing/extra files, corruption, case-insensitive duplicates, absolute paths/escapes,
and reparse points in files/directories/ancestors. It does not modify files or
hashes. The descriptor is neither a signature nor a defense against an attacker
controlling the executable, descriptor and resources together.

The assembler verifies previous outputs before writing. On corruption, foreign
files, or incompatible/incomplete inventory, it preserves the tree and fails.
For development repair, use a new destination from verified sources. A later
valid build can update its verified inputs; ARTestDev does not repair automatically
on startup. Atomic publication and tolerance of malicious concurrent processes
are not promised.

### Visual Studio and maintenance commands

Use the existing DEV-01.1 Qt/v143/CMake combination. From the root:

```powershell
$cmake = 'C:/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
$ctest = Join-Path (Split-Path $cmake) 'ctest.exe'
& $cmake -S source/ARTestDev -B source/ARTestDev/build
& $cmake --build source/ARTestDev/build --config Debug
& $cmake --build source/ARTestDev/build --config Release
# Select your already-installed CPython 3.13 x64 with GIL, outside staging:
$env:ARTESTDEV_TEST_PYTHON = '<absolute path>/python.exe'
& $ctest --test-dir source/ARTestDev/build -C Debug --output-on-failure
& $ctest --test-dir source/ARTestDev/build -C Release --output-on-failure
```

Open `source/ARTestDev/build/ARTestDev.slnx`, select Debug or Release/x64 and
ARTestDev as startup project. F5 uses `VS_DEBUGGER_COMMAND` pointing to the staged
executable and `build/` as working directory, separate from the SDK. Build Solution
runs `ARTestDevStaging` even when only resources change; compiling/relinking
ARTestDev also assembles it. After resource-only edits, use Build Solution or
explicitly build `ARTestDevStaging` before F5.

A different maintenance folder can be selected with
`-DARTESTDEV_STAGING_ROOT=<absolute path with spaces>` during CMake configuration.
This changes the assembly/debug destination, not the runtime SDK selection. PDBs,
logs and CTest results stay in `build/`, outside staging. QSettings remain per-user;
projects/outputs stay in the workspace. Do not open staging as a solution or save
projects there. MSVC runtime, CPython and IDE must already be installed; dependencies
are not downloaded or installed. These PowerShell commands are maintenance tools,
not part of the GUI workflow.

### DEV-01.2-A evidence

Results of the Debug/Release matrix before the Python `.gitignore` correction
(42 files), retained as historical evidence:

| Check | Result |
| --- | --- |
| ARTestDev C++20/Qt 6.8.3/v143 build | Successful in both configurations; 42 staged files per configuration |
| Complete CTest | 5/5 suites passed per configuration; Debug 130.51 s, Release 46.41 s |
| Authoring, private inventory, ACL and relocation | 28 cases passed per configuration, 0 failures, 0 skips (including setup/cleanup) |
| Native without a configured interpreter | 5 cases passed per configuration, 0 skips; three C++ variants |
| UI and preferences | 4 cases passed per configuration, 0 skips; C++/Python Generate, old SDK preference ignored, Edit enabled without resources |
| Historical inventory | DEV-01.1 suite passed; `inspectKit` and its tests preserved |
| Assembler | Four expected rejections per configuration: corruption, missing, extra and duplicate files; descriptor unchanged |
| Real executable smoke | Debug/Release on D: and copies on C: with spaces, CWD C:/Windows/Temp, Windows-only PATH: exit 0; missing resource: expected rejection with exit 2 |
| Prohibited runtimes | None in either 42-file inventory |
| Whitespace | No findings when recognizing CRLF as line endings |

The ACL test proves that a file cannot be created in the SDK and `project.py`
cannot be opened for writing, while Python/C++ Generate/Edit work from that C:
copy. Inventories are compared before/after. Generation covers all six language/
variant combinations. Edit uses a detached test executable; it does not certify
builds, plugins or indexing in a real IDE. A final text-only correction replaced
“select a kit” with repair/reinstall guidance; both configurations were rebuilt
and UI/smoke repeated.

Local evidence under `source/ARTestDev/build/` (ignored by Git):

- `dev012a-debug-ctest-final.txt`, `dev012a-release-ctest-final.txt` and
  `dev012a-{authoring,native-only,ui}-<config>.txt`.
- `dev012a-*-build-final.txt`, `dev012a-<config>-build-wording.txt`,
  `dev012a-<config>-ui-wording.txt` and `dev012a-smoke-wording.txt`.
- `dev012a-smoke.txt`, `dev012a-runtime-audit.txt`, `dev012a-whitespace-final.txt`
  and screenshots `dev012a-ui-{Debug,Release}.png`.
- `dev012a-evidence/assembly-<config>-<id>/`: damaged fixtures and diagnostics,
  retained without repair. Incomplete smoke copies remain at the C: temporary
  path recorded in `dev012a-smoke.txt`.

Retained incidents: the first restricted build failed with
`FileTracker/E_ACCESSDENIED` (`dev012a-debug-build.txt`); local execution outside
the sandbox built successfully. CMake warns about missing VulkanHeaders and
windeployqt about the missing translation catalog; neither blocks this Widgets UI.
The first whitespace check with autocrlf disabled interpreted CR as trailing
whitespace. Its log is preserved, and the final check uses `cr-at-eol`. Sources
were not mass-normalized to hide those warnings.

Authoring/UI tests receive staging from CTest. External CPython is declared through
`ARTESTDEV_TEST_PYTHON` only in tests; the native matrix clears it. Missing inputs
produce an explicit authoring skip or UI setup failure and do not count as
acceptance; this run had no skips. Extensions were not compiled, and no Engine/
integration gates outside DEV-01.2-A were run.

### Blocker correction: Python `.gitignore`

Staging now includes the original `.gitignore` from
`source/ARTest.Python/templates/minimal/`, and `SdkLocation.cpp` requires it in the
mandatory inventory. The current total is **43 files per configuration**. All
three Python variants compare the generated file with the original staged resource
and check exclusions for `artest-project.local.json`, `.artest/`, `__pycache__/`
and `*.pyc`. The inspector is tested with that file missing, and with both the
file and its descriptor entry removed.

Previous stagings under `build/development staging/{Debug,Release}` are preserved
unchanged. The correction uses a new destination configured with:

```powershell
& $cmake -S source/ARTestDev -B source/ARTestDev/build `
  "-DARTESTDEV_STAGING_ROOT=$((Get-Location).Path)/source/ARTestDev/build/development staging gitignore fix"
```

Visual Studio and CTest use that CMake destination. Previous trees' hashes are not
regenerated. Correction evidence is in
`source/ARTestDev/build/dev012a-gitignore-fix/`, including previous hashes, copies
of earlier logs, per-configuration builds/CTest, and smoke.

Correction validation: successful Debug/Release builds; CTest **5/5** in both
(133.81 s / 44.24 s), authoring **29 cases passed per configuration, 0 failures
and 0 skips**, including the three Python variants and rejection of an uninventoried
`.gitignore`. Smoke from another CWD: **exit 0** in both. Whitespace had no findings.
`inventory-final.txt` verifies the **43 hashes** of each new staging, SHA-256
equality between `.gitignore` and its original, and the **86 previous files
unchanged**, including both descriptors. Only documented Vulkan/Qt translation
warnings remain; this correction introduced no build or test failures.

Blocker review: inspect only `.gitignore` inclusion/enforcement in
`StageDevelopment.ps1` and `SdkLocation.cpp`, `tests/AuthoringTests.cpp`, and this
guide. Compare `dev012a-gitignore-fix/` and confirm previous stagings were not
altered. Return **DEV-01.2-A ACCEPTED** or **DEV-01.2-A REQUIRES FIXES**. Do not
advance stages or commit/push.

### Architect prompt

Review only DEV-01.2-A, preserving accepted DEV-01.1/01.2 and the menu. Read
AGENTS, scope, roadmap and this guide. Review SdkLocation.cpp/.h, Inspection.h,
props-reading adaptation in Inspection.cpp, Authoring.cpp, AuthoringWidget.cpp/.h,
Main.cpp, CMakeLists.txt, StageDevelopment.ps1, resources/STAGING-NOTICES.md,
tests/AuthoringTests.cpp, tests/UiTests.cpp, tests/StageDevelopmentTests.ps1 and
the ARTestDevEditorProbe.cpp fake. Compare Debug/Release evidence: actual executable
resolution, complete integrity, revalidation, absence of selectors/runtimes,
ignored preferences, ACL, relocation/CWD, and Generate/Edit. Keep historical
inspectKit and contracts intact. The descriptor is private/provisional, not
DEV-01.7. Return **DEV-01.2-A ACCEPTED** or **DEV-01.2-A REQUIRES FIXES**, with
file/line references and evidence. Do not implement DEV-01.3/01.4 or integration/
installer; do not commit/push.
