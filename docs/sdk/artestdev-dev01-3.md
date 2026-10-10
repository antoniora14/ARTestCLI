# DEV-01.3 — private Python preparation for Integrate

Status: **DEV-01.3 ACCEPTED**, according to the Architect's previous decision.
DEV-01.1, DEV-01.2 and DEV-01.2-A remain ACCEPTED. Integrate was not enabled, and
no Prepare, Build, registration, Test plan execution or Studio functionality was added.

`PreparationService` receives the current local Python selection (the same one
saved by Generate/Edit), revalidates resources relative to the installed executable,
and runs the private `python/tools/prepare.py` adapter. The SDK is not selected
through CWD, PATH or preferences. Inventory validation runs outside the UI thread;
the operation and its descendants are supervised without a shell or PowerShell.
The existing UI does not yet call this service: its tests activate it.

The adapter delegates configuration and preparation to `project.py`, and packaging,
venv, offline installation, receipts and inventories to `package.py`. The public
`load_project` reader retains exactly its signature and `cliExecutable` requirement.
Its private implementation allows Python and wheel injection only in memory for
preparation; CLI can be absent on that path. It neither creates fictitious paths
nor writes portable/local configuration, vendor paths or preferences. Public
operations requiring CLI retain their checks.

Files in this delivery (other working-tree changes predate it):

| Area | Files |
| --- | --- |
| Service and containment | `source/ARTestDev/PreparationService.h/.cpp`, `TreeProcess.h/.cpp` |
| Python delegation | `source/ARTestDev/resources/prepare.py`, `source/ARTest.Python/tools/project.py` |
| Staging | `source/ARTestDev/StageDevelopment.ps1`, `SdkLocation.cpp`, `resources/STAGING-NOTICES.md` |
| Build and tests | `source/ARTestDev/CMakeLists.txt`, `tests/PreparationTests.cpp`, `tests/StageDevelopmentTests.ps1`, `source/ARTest.Python/tests/test_project.py` |
| Documentation | `docs/planning/artestdev-roadmap.md`, `docs/sdk/artestdev-dev01-2.md`, this guide |

Identity remains the existing preparation identity, adding the adapter hash and
offline inventory to its private inputs. Receipt/manifest formats, Engine ABI/API
and IPC are unchanged. Sources, lock, SDK, interpreter/runtime, venv/ensurepip
and tools participate; the Test plan does not. Revisions remain in
`.artest/stage3/revisions/<identity>` from creation. Environments are not moved,
and launchers are not patched. Reuse verifies inputs, receipts and inventories
again without reinstalling dependencies. Failed candidates also remain in their
final location, with private evidence in `incomplete` and a `work` marker blocking
new attempts. The adapter does not apply the historical workflow's quarantine
move; that public behavior remains intact.

## Containment and publication

The process starts suspended, enters a kill-on-close Job, and only then resumes.
Inherited handles are limited to stdin/stdout/stderr. Detached console launch
avoids counting a console host as Python work. Retained output is limited to
256 KiB, each read uses bounded blocks, and the default timeout is five minutes
(private configurable maximum: thirty minutes). `ProcessAdapter` remains in use
for accepted Generate/Edit operations.

Before calling the existing publisher, the adapter waits for private authorization
on stdin. The supervisor grants it only when one process remains in the Job,
there is no cancellation or timeout, and space remains for the result. This is
the commitment point: afterward, the publication outcome is reported rather than
a late cancellation. If publication does not finish within five seconds, its state
is reported as unconfirmed, and the service remains busy until actual exit is
observed. A lock-release failure after publication is reported as completed
publication with a recovery diagnostic; it does not claim the previous selection
remains active.

Cancellation, timeout or excessive output before commitment terminate the whole
Job. Termination is confirmed only after observing zero processes and root-process
exit. If that is not confirmed within two seconds, `TerminationUnconfirmed` is
reported, another operation is blocked, and supervision continues. Locks and
markers from an interrupted process are preserved: the service does not delete
them or retry automatically. The next attempt rejects them with an inspection
diagnostic. Destroying the owner closes the Job; it does not turn a missing final
observation into confirmed cancellation. Containment is for trusted authoring
processes, not a sandbox against malicious code from the same user. Support remains
Windows x64 only; this does not imply Linux portability, hardware acceptance or
integration with a runtime.

## Offline resources and limits

The new staging has 51 inventoried files: the previous 43 resources, the private
adapter, three `artest_sdk` files, SDK wheel 0.2.0, protobuf 6.33.4, pywin32 311,
and the existing offline inventory. The three wheels come from an explicit
maintenance path and are checked against pinned hashes; nothing is downloaded.
Historical kits keep their strict inventories. CLI, Engine, interpreter, prepared
environments and project outputs are excluded. The SDK wheel contains modules
needed to install the Python SDK/host, not an ARTestCLI runtime or interpreter.

The private offline profile supports `name==version --hash=sha256:...` lines,
comments and blank lines. It rejects URLs, pip directives and unsupported syntax;
it does not attempt network resolution. It also revalidates the packaged lock.
Every pip install command on this path forces `--no-index --no-cache-dir`;
dependencies must exist in the verified wheelhouse. Historical `package.py`
commands are unchanged. Vendor software and global packages are not installed.

## Reproduce and review

Using the Qt/v143/CMake combination documented in DEV-01.1, configure a new
location with `ARTESTDEV_STAGING_ROOT` and a local folder containing the four
offline inputs through `ARTESTDEV_WHEELHOUSE`. Validation used
`artifacts/sdk-packages/x64/Release/ARTestDevelopmentKit-0.4.0-evaluation-windows-x64/python/wheels`
as their explicit source, without copying or modifying the entire kit. The
destination is `source/ARTestDev/build/development staging dev013/<config>`.
Both previous stagings (`development staging` and `development staging gitignore fix`)
are preserved without repairing their hashes.

Build Debug/Release and run CTest with `ARTESTDEV_TEST_PYTHON` pointing to external
CPython 3.13 x64 with GIL. `ARTestDevPreparationTests` requires those inputs; it
does not turn their absence into acceptance skips. Fixtures and operation logs
are retained in the temporary folder reported by the log. Tests that change and
seal inventories use only new copies identified as fixtures; they do not repair
previous installations. The native matrix continues with an empty Python selection.

Final results (2026-09-21, external CPython **3.13.15** Windows x64 with GIL):

| Check | Result |
| --- | --- |
| ARTestDev Debug/Release build, C++20/Qt 6.8.3/v143, `/W4` | Passed in both configurations |
| Complete CTest | **6/6** per configuration; Debug 617.49 s / Release 482.61 s |
| Preparation service | **13 cases passed** per configuration including setup/cleanup; 0 failures and 0 skips |
| Generate/Edit, inventory and guards | 29 cases passed per configuration; 0 skips |
| Native with no Python selection | 5 cases passed per configuration; 0 skips |
| UI and preferences | 4 cases passed per configuration; 0 skips |
| `scripts/build.ps1` Debug/Release x64 | 242 tests passed and 31 disabled per configuration; ABI, thin-host and XML/HTML correct |
| Python `test_project` | 68 cases: 66 passed and 2 skipped because symlink creation was unavailable on Windows |
| Python `test_package` / `test_sdk` | 5 / 10 tests passed |
| Real launchers at final paths, `-I -B -S ... --help` | Exit 0 in both configurations, without loading extensions or executing Test plans |
| GUI smoke from `C:/Windows/Temp` | Exit 0 Debug/Release |
| Tracked whitespace and explicit affected-file list | No findings |

The service suite covers real offline preparation with no CLI/Engine in staging,
reuse with unchanged receipt/launcher and no reinstall, same-size source changes,
lock, SDK, tools, interpreter selection and venv tools, Test plan changes without
invalidation, corruption, missing dependencies, changes during preparation, two
concurrent services, timeout/cancellation with a writing descendant, unconfirmed
termination, and output limits. It also tests spaces, another CWD, SDK on D: with
projects on C:, and an SDK copy with a read-only ACL. The second interpreter is
a complete copy of the external installation in a separate fixture, not another
version or an SDK/project runtime. All preparation fixtures are retained. The
service did not execute Test plans, and the optional Python runtime integration
suite was not run.

Evidence and provenance under `source/ARTestDev/build/dev013-evidence/`
(outputs ignored by Git):

- `build-{Debug,Release}-retention.txt`, `ctest-{Debug,Release}-retention.txt`,
  `preparation-<config>.txt`, `authoring-<config>.txt`, `native-only-<config>.txt`
  and `ui-<config>.txt`.
- `engine-{Debug,Release}.txt`, `python-{project,package,sdk}.txt`,
  `launchers-final.txt`, `smoke-retention.txt` and `whitespace*.txt`.
- `source-provenance.json`, `inputs-provenance.json`, `staging-provenance.json`
  and `binary-provenance.json`: sources, CPython/wheels, inventories and binaries.
  The four historical trees verify their original inventories (42/43 files per
  configuration); the new ones contain 51 files per configuration.
- `before-retention/` preserves the previous passing matrix. Preparation logs
  identify temporary paths with each result and its final outputs.
  `assembly-<config>-<id>/` retains assembler rejection fixtures.

Retained incidents: `build-Debug-1.txt` records the sandbox's FileTracker
`E_ACCESSDENIED`; subsequent builds outside that restriction passed. Initial
preparation reached publication but exhausted its wait because `CREATE_NO_WINDOW`
added a console host to the Job. `ctest-preparation-Debug-1.txt`,
`preparation-Debug-attempt1.txt` and the first `protocol-Debug*.txt` logs are
preserved; that suite was stopped after recording failure. `DETACHED_PROCESS`
launch and its handshake test corrected the cause. The matrix was repeated after
preserving failed candidates without moving them. Only the known missing
VulkanHeaders/Qt translations warnings remain; there were no new compiler warnings.
Historical kits were neither rebuilt nor modified. No commit/push was made.

## Architect prompt

Review only DEV-01.3 in `D:\GitHub\main\ARTestCLI`, preserving the existing working
tree and ACCEPTED DEV-01.1/01.2/01.2-A. Read AGENTS, scope, roadmap and this guide.
Review PreparationService, TreeProcess, the private prepare.py adapter, private
load_project factoring, staging/inventories and tests. Compare Debug/Release
evidence, real offline preparation, reuse without reinstalling, identity,
failures/concurrency, descendant containment and the publication commitment point,
read-only SDK, and configuration/staging preservation. Do not enable UI,
registration, execution, DEV-01.4 or Studio. Return **DEV-01.3 ACCEPTED** or
**DEV-01.3 REQUIRES FIXES**, with verifiable findings and file/line references.
Do not commit/push.
