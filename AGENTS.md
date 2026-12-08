# ARTest maintainer context

This file is the fast entry point for human and AI maintainers. Read the
stage-specific architecture documents before changing a public contract.

## Current architecture

- `ARTestCLI` is a thin host. It may include `ARTest.SDK`, but it must never
  include or link `ARTestEngine.Core`.
- `ARTestEngine.dll` owns parsing, compilation, execution, extension loading,
  registries, sessions, and results.
- `ARTestEngine.Core.lib` is a private implementation library, not a public SDK.
- `ARTest.SDK` contains the C ABI, the first-party C++ host facade, and the
  D3.3-A C++ extension authoring API.
- Native extensions depend only on the SDK ABI. Commands obtain Instrument
  Driver capabilities through host services, not direct driver links.

## Contract status

- Engine host API: experimental `0.4`. API additions are append-only.
- Native extension ABI: experimental `0.2`; native SDK `0.4.1`.
- C-01: read docs/architecture/checkpoint-c01-effect-uncertainty.md and
  docs/sdk/external-effect-uncertainty.md before changing result propagation.
  Python SDK `0.2.1` requires private wire `0.2`; reject old wire versions.
  Uncertainty is invocation-scoped across nested native/Python services, not
  a global Python flag. Preserve it when wrapping errors or observing cancellation.
- Script document: `ARTest.Script` version `1`.
- Extension manifest: native versions `1`/`2`; Python uses managed version `3`.
  .NET activation is not implemented yet.
- Catalog report: `artest.schema.extension-catalog.v2`.
- Do not claim ABI `1.0` stability until external consumer compatibility has
  been validated and a formal freeze decision is recorded.

## D3.1 catalog invariants

1. `ExtensionCatalog::Discover` is side-effect free and never calls extension
   code.
2. All manifests are validated before `LoadLibrary` is called.
3. Entry and schema paths must resolve inside their package directory.
4. Duplicate extension and component IDs reject the entire catalog.
5. A declared `integrity.sha256` must match the native entry.
6. Registry activation occurs only after every package and binary descriptor
   passes. The active in-process catalog is immutable for an Engine instance.
7. Failed activation must not prevent a corrected catalog from being loaded by
   the same Engine instance.

## Verification

Read `docs/architecture/stage-d3-2-offline-compilation.md` and
`docs/architecture/schema-profile-v1.md` before modifying compilation or loading.
CompiledStep is data-only. Native loading, factories and component validation may
run only at activation/execution, never during offline compilation. Keep Wait
and reserved IF in Core; concrete commands/drivers belong to packages. Test
doubles belong only in tests/TestSupport/Fakes. Do not equate capability tags
with additional callable service contracts in ABI 0.1.

Engine API code lives in Api/ modules, and native loading, service brokerage,
invocation, schema binding and integrity each have dedicated Extensions/ modules.
Do not rebuild the former EngineApi.cpp or NativeExtensionRuntime.cpp monoliths.
One live session handle owns an Engine lease; commands must be destroyed before
drivers and the lease must be released last. Do not call extension code while
holding registry/catalog locks.

Run both commands from the repository root before integration:

```powershell
.\scripts\build.ps1 -Configuration Debug -Platform x64
.\scripts\build.ps1 -Configuration Release -Platform x64
```

The build enforces `/W4`, runs ABI contract tests, the thin-host check, Google
Test, and XML/HTML report consistency. Generated `artifacts/` and completed
manual-test evidence documents are not source changes and must not be committed
unless the user explicitly requests them.

## Maintenance guidance

- Current sequencing is recorded in docs/architecture/roadmap-pre-dotnet.md.
  C-02 and PY-DX-01 (Stages 1-5 and 4A-4C) are accepted and closed.
  Read docs/architecture/py-dx-01-closure.md for evidence and owner-approved
  deferrals. Preserve the accepted tooling; C-03 and C-04 remain mandatory
  before .NET and require a separate implementation handoff. DEV-01 now records
  the scoped ARTestDev.exe GUI roadmap before C-03.
  DEV-01.1/01.2/01.2-A/01.3/01.4/01.4-A are ACCEPTED. DEV-01.4-A was accepted
  on 2026-09-25 after the selective native recompilation correction and bounded
  retention gate. Read docs/sdk/artestdev-dev01-4.md.
  Generate readable IDs and its one-pass substitution correction are ACCEPTED
  (2026-09-27). DEV-01.4-B, simplified authoring and managed identities, is
  ACCEPTED after its two blocker corrections; read
  docs/sdk/artestdev-dev01-4-b.md and the delivery roadmap. Editable names,
  author/version and optional per-component Description live in existing source;
  changing presentation must not change identity. Similarity is advisory, never
  service selection. Compatible SDK source additions are authorized only for this
  unit; Engine/ABI/API/IPC and execution formats remain unchanged.
  DEV-01.5 (Integrate to ARTestCLI) is ACCEPTED on 2026-09-28, including
  Clear in all diagnostic panels and inspection-scoped suppression. Read
  docs/sdk/artestdev-dev01-5.md. DEV-01.6 is ACCEPTED on 2026-10-01, including
  explicit Test plan execution and the authorized private long-path/worker import
  corrections; read docs/sdk/artestdev-dev01-6.md. The 2026-12-07 owner decision authorizes
  DEV-01.7 closure only. The sole master roadmap is
  docs/architecture/roadmap-pre-dotnet.md (v0.2). Follow
  docs/planning/dev01-7-closure.md and docs/sdk/artestdev-dev01-7.md.
  Candidate 013 is not accepted. Preserve 012 and earlier evidence. Keep the separate owner decision in
  docs/planning/dev01-7-preferences.md pending explicit disposition.
  Never uninstall an existing SDK for testing. Preserve current preferences.
  Maintain strict Engine, driver, execution and physical safety controls.
  Keep tools and delivery simple. Independent VENTUNO Q research does not
  initiate integration. D4.3 is paused. No C-03, new features, Agent work,
  public contract changes or physical instrument tests are authorized.
  Always-Rebuild, repeated full-toolchain hashing and indefinite native output
  retention are replaceable tooling policies, not runtime invariants. Preserve
  content integrity, ownership and interrupted recovery. DEV-01.5 acceptance
  does not include Test plan execution or authorize starting later stages.
  Read docs/architecture/artestdev-initial-scope.md and
  docs/planning/artestdev-roadmap.md. Use C++20/Qt Widgets and application-local
  CMake. Keep orchestration outside Engine through existing CLI processes; the new
  user journey must not invoke PowerShell, including native metadata publication.
  Preserve legacy tooling and native-only independence from Python/.NET.
  The owner amended DEV-01 distribution: keep the authoring SDK, extension projects
  and selected ARTest installation separate. New kits/projects must not bundle the
  ARTestCLI/Engine or Python runtime. Use a compatible machine-installed Python
  for Python tooling. Preserve strict inventories of historical all-in-one
  kits; distinguish missing target installation from SDK corruption. DEV-01.4 must
  preserve Engine-backed package validation using the separate installation.
  The owner's current GUI flow is Welcome -> form -> Generate -> Edit -> Integrate.
  Edit opens an external Python IDE or Visual Studio; native IDE builds precede
  integration, while Python preparation is internal to Integrate. Implement only
  Integrate to ARTestCLI. Keep Integrate to ARTestStudio visible but disabled as
  future work: no Studio discovery, adapter, writes or acceptance dependency.
  Run Test plan remains secondary and explicit, never automatic on integration.
  The form suggests C:\Users\Public\ArtestDev as workspace, with a user override.
  New SDK installation may be on any chosen drive/folder and contains only authoring
  resources plus mandatory ARTestDev tools/dependencies. DEV-01.7 includes the SDK's
  own selectable-destination installation. Missing external prerequisites produce
  manual setup diagnostics only: no downloads, package-manager calls or dependency
  installers. This latest clarification supersedes the proposed install assistant.
  Use docs/sdk/development-kit.md as the current authoring entry point.
  Use Test plan or Test script in new user-facing prose; preserve existing IDs,
  file names and CLI contracts. Read docs/planning/py-dx-01-execution-plan.md
  before changing this tooling.
  The 2026-09-15 SDK authoring journey adds delivery gates 4A/4B/4C before final
  acceptance; read docs/planning/sdk-authoring-journey.md. Python/C++ use existing
  tooling paths; C# remains unavailable until the .NET gates. No Engine contract
  changes or automatic hardware execution are authorized by SDK registration.
  This priority does not authorize .NET or reopen the accepted timeout closure.

- C-02 is an independent TCP example under examples/ARTestTcpHello, not a public
  transport API. Read docs/architecture/checkpoint-c02-tcp-hello.md before edits.
  Keep fault modes under tests and preserve the simulator-side effect oracle.
  Do not add hardware I/O to metadata/discovery or expose WinSock through the ABI.
  Run scripts/test-tcp-hello.ps1 -IncludePython only with its prepared environment;
  the native-only suite must remain Python-independent. Verify a copied external
  kit against the installed SDK with scripts/test-tcp-hello-external.ps1.

- D4.2 implements Python hosting on the D4.1 shared foundation. Read
  docs/architecture/stage-d4-2-python-runtime.md and docs/sdk/python-extension-authoring.md,
  then
  docs/architecture/stage-d4-1-process-foundation.md,
  docs/architecture/stage-d4-managed-execution.md and
  docs/sdk/managed-extension-design.md before adding Python/.NET code.
  Preserve IExtensionRuntime/ComponentLease and keep sequencing policy in Core/Engine.
  ARTestEngine.Process and protobuf are private; never expose them through Core/SDK.
  The supervisor is owner-thread/reentrant; callbacks must remain bounded.
  Manifest v3 activates validated Python packages with an explicitly prepared environment.
  Managed workers are session/package scoped. Cross-runtime services go through
  the Engine broker. Process termination never proves physical hardware cleanup.
  Native-only use must not require Python/.NET. Metadata remains generated and
  offline discovery must not execute language code or install dependencies.

- Read docs/sdk/native-compatibility.md before modifying the independent kit.
  Baseline creation and validation are separate. Never rebuild an old consumer
  during validation or replace its baseline to hide an incompatibility.
  SDK 0.2.1 -> current Engine checks exercise frozen native ABI 0.1 consumers.
  They do not prove general version compatibility; Engine API 0.4 and native
  ABI 0.2 remain experimental. New ABI 0.2 packages require an updated Engine.
  Run test-native-compatibility.ps1 for each explicitly supported matrix cell
  and test-native-compatibility-guards.ps1 when changing the harness.
  Preserve frozen baselines, old SDK packages and manual evidence during cleanup.

- Preserve existing diagnostics and exit codes when adding behavior.
- Never let C++ exceptions, STL objects, or cross-module allocation ownership
  cross a C ABI boundary.
- Add new Engine API functions only at the end of `ARTestEngineApiV0`, define
  the prior minor-size constant, and add a sentinel compatibility test.
- Keep comments focused on ownership, ABI, concurrency, security, and other
  non-obvious invariants; do not narrate ordinary syntax.
- Use fake instruments for automated tests. Physical hardware is reserved for
  explicitly scoped integration tests.

## D3.3-A extension authoring

Read `docs/architecture/stage-d3-3a-extension-authoring.md`,
`docs/sdk/extension-authoring.md`, and `docs/sdk/ai-extension-authoring.md`
before adding a command or Instrument Driver.

- Component authors use `ARTest/Extension.h`; ABI plumbing stays in SDK/detail.
  C++ objects and exceptions stay inside the module.
- Register components explicitly in a metadata-only definition function.
  Constructors and Query must never acquire hardware.
- Context and Parameters are call-scoped borrows. Propagate unsuccessful Result
  values; never turn cancellation, cleanup or service-release failures into success.
- Keep shutdown available after partial initialization and cancellation.
- The SDK example catalog is isolated in `artifacts/sdk-examples`.
- Run the full Debug/Release regressions and the SDK boundary gate.
  Also run scripts/test-python-runtime.ps1 in both configurations for D4 work.
  Its explicitly enabled optional suite requires prepared environments; do not
  count native-only runs as Python acceptance. Keep fault packages under tests.
  Result::TestVerdict / Result.verdict share a measurement envelope. Engine defaults
  to legacy result v1; opt in to resultSchemaVersion 2 for structured outcomes.
  Never retry or continue after an indeterminate external effect.
  `scripts/test-sdk-authoring.ps1` runs focused SDK tests without replacing reports.
- Distribution/templates and external consumer verification belong to D3.3-C.
  Do not claim a published SDK or frozen ABI 1.0.

## D3.3-C SDK distribution

Read `docs/architecture/stage-d3-3c-sdk-distribution.md` and
`docs/sdk/sdk-distribution.md` before changing package layout or SDK versions.

- `source/ARTest.SDK/sdk-version.json` is the version authority.
- Generated SDK directories and ZIPs belong under `artifacts/sdk-packages`
  and must not be committed.
- A package is acceptable only if its complete hash inventory passes and a
  copied template builds from the extracted ZIP without repository includes.
- Keep the starter free of Engine/Core linkage and handwritten ABI plumbing.
- Reference migration is implemented separately in D3.3-B; preserve the
  independent installed-consumer gate during reference maintenance.
- Do not claim ABI 1.0 or a public release. Licensing, signing, SDK-wide CMake
  migration and package feeds remain explicit release-readiness work. DEV-01 permits
  CMake only for ARTestDev and its private helpers/tests, not migration of the SDK
  or Engine build. Its included Qt components require runtime files and notices.

## D3.3-B reference packages

Read `docs/architecture/stage-d3-3b-reference-migration.md` and
`docs/sdk/reference-extensions.md` before modifying the four reference DLLs.

- Entry files declare metadata only. Behavior classes consume the public SDK;
  no private Engine dependency or handwritten ABI support is allowed.
- SDK adapters own lifecycle state; Engine sessions own unconditional cleanup.
- Preserve IDs, aliases, service operations, diagnostics and response schemas.
  `Result::WithData(data, schemaId)` preserves a non-generic service schema.
- SDK package 0.1.1 does not change Engine API 0.4 or native extension ABI 0.1.
- D3.3-B preserved source manifests; D3.4.3 supersedes that transitional layout
  with generated metadata for all reference packages.

## D3.4.1 declarative metadata

Read `docs/sdk/metadata-generation.md` for the complete D3.4 design and scope.
Schema/Metadata are public, module-local C++ APIs; Engine/ABI remain unchanged.
The source-tree SDK example shares one definition between its DLL and a build
executable. Generation never invokes component factories. Its manifest/schemas
are generated outputs; do not reintroduce their deleted source JSON files.
SDK 0.2.1 retains legacy authoring calls. D3.4.2 supplies reusable MSBuild targets
and crash-recoverable publication; reference/installed-starter migration is D3.4.3.

## D3.4.3 generated reference packages

- SDK 0.2.2 keeps Engine API 0.4 and native ABI 0.1 unchanged.
- All reference entry files and the installed starter declare Schema/ComponentMetadata
  in C++. Do not reintroduce source manifests/schemas or the removed copy-only packager.
- Preserve IDs, aliases, contract/schema identities and input validation rules.
  The pre-migration JSON fixture is regression evidence, never packaging input.
- Shared schema IDs are valid only for identical definitions.
- Engine -> validator -> reference publication is solution build ordering, not
  extension linkage. Direct reference builds need the matching validator first.
- Keep instance state local; one command type may target multiple driver instances
  through each step's configured instrument ID. Do not imply parallel device I/O.
- Preserve installed SDK versions still referenced by external developer projects.

## D3.4.2 build-time package publication

- Read docs/sdk/metadata-generation.md before changing generation/publication.
- ARTestSdkValidate is a build-time host of the public Engine API, not a new
  validator implementation. Ship its matching Engine DLL only with SDK tools;
  never add Engine linkage to extension projects or the metadata generator.
- Match binary descriptors by stable ID, never enumeration order. Inspection
  must not construct command/driver instances or invoke instrument operations.
- Publication uses a sibling transaction journal, exclusive writer lock, full
  candidate validation, and same-volume renames. Preserve the prior package on
  failure. Do not claim atomic availability, power-loss durability or hot reload.
- Only owned, inventory-checked outputs may be replaced or pruned. Unknown user
  files, corrupt journals and reparse points fail closed; preserve them.
- Metadata child builds must clear inherited solution dependency configuration
  and isolate outputs. Existing custom post-build hooks must opt out when
  ARTestMetadataBuild=true.
- Each implementation includes an audited cleanup of demonstrably obsolete
  generated outputs and replaced sources. Never delete pending manual evidence,
  user IDE settings, active build outputs or recovery material still in use.
- No D3.4.2 Word report is required: publication scenarios are automated Google
  Test cases, including killed publisher subprocesses, with XML/HTML evidence.
