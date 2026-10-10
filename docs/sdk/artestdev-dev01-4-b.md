# DEV-01.4-B — Simplified authoring and managed identities

Status: DEV-01.4-B ACCEPTED by the Architect on 2026-09-27, including both corrected
blockers. Documentation closed on 2026-09-28; DEV-01.5 was authorized as the next
independent implementation, without Test plan execution. Position: after ACCEPTED
readable identifiers in Generate and before DEV-01.5. DEV-01.1/01.2/01.2-A/01.3/
01.4/01.4-A and PY-DX-01 remain ACCEPTED. This unit neither starts Integrate nor
reopens its previous work.

Authority: [AGENTS](../../AGENTS.md), [scope](../architecture/artestdev-initial-scope.md),
[roadmap](../planning/artestdev-roadmap.md) and this guide. The
[ID correction](artestdev-readable-ids.md) is the compatibility baseline.

## 1. Developer outcome

In existing code files, authors must be able to declare each value once:

| Field | Scope | Example |
| --- | --- | --- |
| Name | Each driver | `Picoscope2204A` |
| Name | Each command | `Read_Wave_Form`, `Set_Trigger` |
| Author | Extension; shared by components | `Pico Technologies` |
| Version | Extension; inherited by components by default | `0.0.1` |
| Description | Optional and independent per driver/command | `Captures samples from the selected channel.` |

These names illustrate presentation; they do not implement PicoScope. Developers
still write classes, parameters, operations and behavior. They must not edit or
synchronize long IDs, repeated contracts, manifests or receipts. No configuration
files requiring maintenance or console steps are added. Generate provides initial
values; code declarations become the authority for subsequent names, author,
version and description. Opening or Build does not restore initial form names.

New helpers must be small and compatible, with language-appropriate functions,
types or decorators. Replacing strings with macros that still require synchronizing
the same references is insufficient. Do not design a DSL, general C++ parser,
compiler-dependent reflection or multilingual platform. Define the exact syntax in
this unit and demonstrate a compilable C++20 and Python example before extending
all six variants.

## 2. Stable identity and a single authority

- Separate editable presentation from identity. Changing Name, Author, Version or
  Description does not change extensionId, component IDs, contracts or schema IDs.
  It does update metadata, outputs and integrity where applicable.
- Preserve the extension namespace fixed when creating the project. Each new component
  needs a stable symbolic anchor explicitly associated with its code declaration;
  tooling manages identity, not its visible name.
- Choose and document one portable association authority: managed internal declarations
  in existing sources or existing portable private configuration. Do not duplicate
  authorities or add a mandatory-edit file. Any generated auxiliary state must be
  regenerable from that authority and survive Clean, output deletion or project copy/clone.
- Do not derive identity from mutable name, author, version, description, absolute path,
  registration position, build counter, RTTI/mangling or binary hash. Do not create new
  identities on every Build or during loading/execution.
- Adding a command assigns its own identity without rewriting existing identities.
  Reordering or removing components preserves the rest. Duplicate declarations with
  the same identity are errors, not silent renames.
- Renaming an internal class/anchor differs from changing its visible name. This unit
  provides no automatic identity refactoring or similarity reconciliation. Document
  the distinction and diagnose ambiguous associations; never guess a migration or
  reuse an identity for a different component.
- A copied project retains its identities and represents the same extension. Diagnose
  coexistence as a possible duplicate; independent products/forks with new identities
  are outside this unit.
- Test plans retain ID references. Do not overwrite edited Test plans to track visible
  names or synchronize by global string replacement. Preserve `MultipleInstruments.json`
  and the accepted override regression.
- If portable managed state needs updating, do so outside the runtime, with limits,
  containment, writer exclusion and recoverable publication. Errors must preserve
  previous associations, sources and accepted outputs. An unchanged ordinary Build
  must not rewrite inputs or lose incremental behavior.

## 3. Contracts and registration

Reuse the native definition shared by DLL/generator and existing Python declarations.
Registration and invocation must consume the same contract/operation definition through
symbolic references rather than copied strings across files. Schemas continue to
describe actual parameters/configuration; use default IDs where compatible with new
templates.

Do not infer contracts from names/similarity or silently select a particular driver.
Command-only preserves `com.example.artest.contract.value-source.v1`, operation
`com.example.artest.instrument.value-source.v1/read`, and broker access. Do not link
external driver classes to commands. A shared contract is not renamed when a driver's
commercial name changes. Calling a simulated example PicoScope or Set_Trigger does
not turn it into hardware support.

## 4. Description without Engine changes

An optional presentation field per component, edited once in code. Support missing/
empty strings (omit when serialized), Unicode and JSON-escaped characters. Helper
limit: 512 Unicode code points; reject NUL, invalid text and excess length with a
diagnostic, never silent truncation. It does not affect identity, contract, operation,
parameter validation or selection.

The current catalog already accepts `components[].description`
(`source/ARTestEngine/Extensions/ComponentSchema.cpp`). Use that optional field;
do not add a manifest property, version or ABI field, or confuse it with parameter/
schema descriptions or result messages.

C++: extend metadata projection and authoring helpers additively, preserving existing
signatures/usage. Python: add a compatible optional declaration keyword and the same
projection in packaging/describe. Test equality of expected and observed descriptors
with the current Engine. Do not change protobuf, wire versions or the DESCRIBE envelope.
Without Description, preserve the prior output.

Preserve the description in packages and display it beside the component in ARTestDev
summary/inspection using available metadata. Do not import Python or load DLLs just
to display it. Report missing current metadata instead of presenting an old build's
description as current. This unit does not promise a new Engine API/CLI report field.

## 5. Duplicates and similarity: errors versus warnings

| Situation | Disposition |
| --- | --- |
| Two declarations with one ID in a package | ERROR before publication; identify both components |
| Same ID in another known workspace project | Preserve existing collision rejection/diagnostics; no automatic rename |
| Rebuild/preparation of the same project/component | Do not report a collision with itself |
| Equivalent names with different IDs | WARNING, not a global name prohibition |
| Similar names, such as PicoScope2204A / PicoScope2205A | WARNING; these may be different models |
| Missing/stale metadata in another project | Explain incomplete coverage; do not execute its code to check |
| Selected installation and package update | Connected in DEV-01.5; not implemented here |

Deterministic local policy: compare components of the same kind; normalize Unicode,
case-folding, diacritics, spaces, hyphens and underscores while retaining letters/
digits. `Read_Wave_Form`, `Read Wave Form` and `read-wave-form` produce an equivalence
warning. The initial bounded heuristic also warns for edit distance <= 1 when both
keys have at least six characters. Test the rule; do not promise semantic understanding.
Do not change visible spelling or identity. No AI/network.

Consult only the current project and known workspace projects, bounded to 1024 immediate
subdirectories without global traversal. Reuse verified local configuration/metadata.
An index is a cache, never identity authority or proof of no conflicts. Bound reads,
comparisons and results; group warnings and show name, kind, project and reason.
Report incomplete checks instead of a false "no collisions". Preserve existing corrupt
file, reparse point and containment errors/guards; new warnings must not weaken them.

Generate compares inputs and known metadata. After Build/preparation, ARTestDev uses
actual published names, including code edits. No shell command or generation of other
projects is required for indexing. Neither similarity nor absence of warnings proves
instrument compatibility.

## 6. Components and invariants

Reuse:

- `source/ARTestDev/Authoring.*`, UI/inspection and template resources.
- Native SDK `Definition.h`, `Metadata.h`, metadata generation and starter; new functions
  remain module-local and preserve the ABI adapter.
- Python SDK `artest_sdk/api.py`, its tests and `tools/package.py` projection;
  `tools/project.py`/preparation only for necessary wiring and compatibility.
- Existing incremental Build/publication and private staging; no second packager,
  environment preparer or Engine validator.

Additive authoring APIs are allowed, as are compatible tooling-maintained authoring
configuration extensions if required by the current private model. Do not modify
execution contracts or reinterpret old fields. Update affected authorities, versions
and SDK minima under distribution rules: never publish new content as a historical
artifact or replace baselines. Diagnose insufficient SDK versions. Low-level commands
and previous projects continue to work without automatic opening/Build migration or
source rewrites.

Preserve thin host/private Core, out-of-process Python, offline compilation, broker,
explicit metadata-only registration without constructing instances, integrity,
receipts, recovery, previous selection and accepted incremental/retention behavior.
Native-only compilation requires no Python, PowerShell, .NET or CLI. The SDK does not
include Engine/CLI/Python interpreter. Trusted metadata generation may execute
definitions in existing processes; catalog inspection neither executes code nor
installs dependencies or initializes hardware.

## 7. Small, verifiable stages

| Step | Goal / components | Criterion and test |
| --- | --- | --- |
| A — Declarations | SDK helpers, metadata projection, portable identity and Description | C++ and Python examples with a driver and two commands; names/Description edited once; stable IDs, optional description and compatible old APIs |
| B — Generated flow | Templates, Generate, inspection, existing Build/preparation | Six variants; IDE C++ Build and Python preparation/reuse; copy/clean/reorder/add-command preserves identities without manual string coordination |
| C — Diagnostics | ARTestDev and local metadata | Duplicates fail, similar names warn, no self-collision; honest partial coverage and bounded UI/processes |
| D — Gate | Tests, extracted SDK/staging, guide/evidence | Matrix below, candidate hashes and Architect report; no DEV-01.5 |

All steps preserve section 6. None authorizes Engine, real registration, Test plan/
hardware or migration changes. A is the first technical unit; do not expand B until
A demonstrates declarations and identity persistence. Do not request a new general
architecture; stop only if a constraint here contradicts a viable solution, and
report evidence.

## 8. PASS / FAIL and evidence

PASS requires evidence for the same candidate:

1. Six Python/C++ variants, including command-only with unchanged contract/operation;
   at least one project per language with a driver and two commands. Adding the second
   command must not require editing internal fields.
2. Edit every presentation field; test missing/empty/Unicode/quoted/escaped Description,
   limits and invalid values. Exact IDs/references remain, metadata updates, empty fields
   are omitted, and Version uses existing major.minor.patch.
3. Reorder, add and remove components; repeat Build/preparation; copy to another path/user;
   clean outputs while retaining surviving identities. Never reuse an identity for a
   different component. Failure/interruption of any introduced internal write preserves
   sources, associations and previous selection.
4. Duplicates, similarity, identical names for distinct components, self-exclusion,
   different projects, corrupt/stale/missing metadata and bounded search. Warnings
   neither change IDs nor select drivers.
5. Historical IDs/overrides, one-pass substitution regressions, MultipleInstruments,
   low-level API and applicable frozen consumers. Never refresh a baseline to make it pass.
6. Real Debug/Release native Build/metadata with an external checkout-independent,
   read-only SDK and no Python/PowerShell/runtime during compilation. Descriptor validation
   uses a separate CLI installation; no registration or Test plan.
7. Real Python preparation/reuse with a compatible interpreter, candidate SDK wheel and
   Description metadata; metadata-only validation/activation with current Engine and no
   hardware to detect descriptor mismatches.
8. SDK, ARTestDev/UI and AGENTS Debug/Release regression tests; applicable Python SDK gates
   when modified. Preserve unchanged Build without recompilation/new revision and prior
   recovery/retention; do not reopen the Debug performance disposition in DEV-01.4-A.
9. Candidate/SDK/binaries and hashes, exact commands, exit codes, reports, intermediate
   failures and justified skips. Local evidence under
   `source/ARTestDev/build/dev014b-evidence/`; separate staging without overwriting accepted
   inventories/evidence. `git diff --check` and whitespace checks for new files.

FAIL if repeated IDs require synchronization, renaming/cleaning changes identity,
Description is lost, similar names imply incompatibility, command-only/legacy breaks,
a new Engine is required, integrity weakens or scope expands. Compilation alone does
not demonstrate correct descriptors or identities.

## 9. Delivery and exclusions

Update this guide with actual concise syntax, adding a command, presentation versus
class/anchor renaming, diagnostics, limitations and evidence. Deliver a compact report
of files, behavior, tests/results, failures/skips, compatibility/versions and hashes.
Include an Architect prompt requesting `DEV-01.4-B ACCEPTED` or `DEV-01.4-B REQUIRES FIXES`.

Excluded: DEV-01.5–01.7, registration/integration and real Test plan execution,
hardware/PicoSDK, GUI aesthetics, extra assistants, general refactoring, automatic
identity/project migration, installation discovery, global indexes, AI/network,
Engine/Core/ABI/Engine API/IPC, new manifests/receipts, Studio, .NET, C-03/C-04,
publication/installers, commit and push. Preserve the incoming working tree.

## Candidate implementation — syntax and authority

The implemented portable authority is `IdentityNamespace` in sources. It preserves
Generate's namespace and initial overrides. C++ `Component(anchor)` and Python
`component(anchor)` produce namespace + dot + anchor, except for an initial override.
They do not read/write caches, paths, configuration, names or counters. Anchors are
explicit and permanent: lowercase ASCII/digits with dot/hyphen separators, maximum
64 characters; the resulting ID retains its 160-character limit. Copying code retains
identity. Changing a class does not change the anchor; changing the anchor declares
another identity. No automatic migration is provided.

C++20 example with behavior classes `Scope`, `Read` and `Trigger` already defined:

```cpp
const artest::sdk::IdentityNamespace ids{"com.example.scope"};
artest::sdk::Extension extension{ids.Id(), "0.0.1", "Scope", "Example"};
const std::string contract = "com.example.contract.scope.v1";
extension.AddDriver<Scope>(ids.Driver("driver", "Scope", contract,
    artest::sdk::DriverMode::Simulated,
    {.schema = artest::sdk::Schema::Object(), .description = "Simulated source"}));
extension.AddCommand<Read>(ids.Command("read", "Read_Wave_Form",
    {.schema = artest::sdk::Schema::Object(), .requiredContracts = {contract}}));
extension.AddCommand<Trigger>(ids.Command("trigger", "Set_Trigger",
    {.schema = artest::sdk::Schema::Object(), .requiredContracts = {contract}}));
```

Python equivalent, with classes and parameter dataclasses already defined:

```python
from artest_sdk import Extension, IdentityNamespace
ids = IdentityNamespace("com.example.scope")
contract = "com.example.contract.scope.v1"
extension = Extension(ids.identity, "0.0.1", "Scope", "Example")
extension.driver(ids.component("driver"), Scope, Configuration,
                 name="Scope", contract=contract, simulated=True,
                 description="Simulated source")
extension.command(ids.component("read"), Read, ReadParameters,
                  name="Read_Wave_Form", requires=(contract,))
extension.command(ids.component("trigger"), Trigger, TriggerParameters,
                  name="Set_Trigger", requires=(contract,))
```

Complete test examples are in `tests/SdkMetadataTests.cpp` and
`source/ARTest.Python/tests/test_sdk.py`; their components never acquire hardware.
Add another command by declaring a new anchor and its behavior/schema, without
copying long IDs or adding override-table entries. The contract remains a shared
semantic declaration, not inferred from the name. Empty Description is omitted.
NUL, invalid UTF-8/Unicode and more than 512 code points are rejected. Existing
Python descriptor-to-manifest projection preserves the field without wire/Engine
changes. Candidate SDKs: native 0.4.1 and Python 0.2.1; historical binaries/artifacts
are not replaced.

## Implemented flow and candidate limits

For new DEV-01.4-B staging projects, edit `Extension.cpp` (C++) or `src/extension.py`
(Python). Generate writes the namespace and initial overrides there to preserve
accepted readable/advanced IDs exactly. `artest-sdk-project.json` still identifies
the original project; it is not another editable-name table or new table to synchronize.
Class names, anchors and visible names have separate roles: change a class while
keeping its anchor; do not change an anchor for presentation-only edits. Author is
`Extension`'s publisher argument; Version uses existing major.minor.patch.

Actual extension of the generated combined C++ project (`ReadValueCommand` is reused
as simulated behavior in the test):

```cpp
extension.AddCommand<ReadValueCommand>(ids.Command("trigger", "Set_Trigger",
    {.schema = Schema::Object().Optional("factor", Schema::Number().Minimum(0).Maximum(10)),
     .requiredContracts = {SourceContract}, .description = "Additional simulated reading"}));
```

In combined Python, inside the existing definition function:

```python
extension.command(IDENTITIES.component("trigger"), MeasureValue, MeasurementParameters,
                  name="Set_Trigger", requires=(CONTRACT,),
                  description="Additional simulated reading")
```

Each adds only one declaration with a permanent anchor. New schemas use the SDK's
default ID; initial C++ schemas retain historical IDs. Contracts/operations are
declared once in behavior code and consumed symbolically by registration and broker.
Command-only retains its shared contract and neither includes nor selects an external
driver.

Build C++ in the IDE through the existing flow; prepare Python through the existing
preparation service. Opening the project or choosing **Check again** reads published
metadata and displays kind, name, ID and Description. It neither regenerates nor
restores form names. Integrate remains outside this historical unit's scope; it does
not enable DEV-01.5 or Test plan execution.

- Same ID: registration error before publication; prior output/selection is preserved.
  Coexisting workspace copies are diagnosed as the same extension.
- Equivalent/similar name with another ID of the same kind: warning with names, project
  and reason. Comparison neither selects a service nor proves compatibility.
- Missing, stale, corrupt, Debug/Release-ambiguous metadata or unverifiable source SDK:
  incomplete coverage. Explicit Build/preparation is required.
- Inspection validates sources, metadata and published inventories; it does not certify
  destination availability or the entire runtime environment. Existing services remain
  preparation/validation authorities.
- Local limits: 1024 immediate subdirectories; 128 MiB shared read budget; 8192 entries;
  depth 32; JSON 2 MiB/file; hashed file 64 MiB; inventory 4096 entries; 256 components;
  65536 comparisons; 100 warnings. Excess reports incomplete coverage. No persistent
  index or network.
- Previous projects are not migrated. Low-level APIs remain available; new sources
  require native SDK 0.4.1/Python 0.2.1 and give actionable diagnostics for earlier SDKs.
  `tools/project.py` also accepts Python 0.2.0.
- Historical all-in-one 0.4.0 kits retain their inventory and explicit 0.4.0 verification.
  They are not repackaged with new parts under that version. The review candidate is
  independent staging and SDK 0.4.1/wheel 0.2.1, not a release or new installer.

The complete independent A example is `tests/TestSupport/Fakes/ManagedAuthoringExample.cpp`;
it was compiled and executed before extending Generate. C++/Python SDK tests verify
three components, supplementary Unicode, limits, empty-field omission, no component
construction and stable IDs. ARTestDev managedAuthoring tests edit presentation,
add/reorder/remove commands, reject duplicates, reuse outputs and build/prepare a
source-only copy. The Python activation probe is a longPathAware test executable
using the existing public API to refresh the catalog only; it creates no session.

The DEV-01 authoring SDK is exclusively `dev014b-staging/<Configuration>`, without
Engine, CLI or Python interpreter. Native 0.4.1 ZIPs generated by root regression
separately exercise existing D3.3-C format, including its historical validator and
build-time Engine. They are retained as compatibility evidence for that path, not
proposed as the DEV-01 kit/installer or included in projects/authoring staging.
New public packaging remains outside this unit.

## Candidate verification results (2026-09-27)

| Gate | Result |
| --- | --- |
| Root Debug / Release x64 regression | Exit 0 both; 243 PASS and 31 disabled per configuration; ABI, thin host, external SDK and XML/HTML correct |
| ARTestDev Debug | Seven suites validated. Initial CTest 6/7; an old-syntax assertion was corrected and full Authoring repeated: 50 PASS, 0 FAIL/SKIP. No production change for this correction |
| ARTestDev Release | CTest 7/7, exit 0; Authoring 50 PASS |
| Real Python preparation | 17 PASS, 0 FAIL/SKIP per configuration, CPython 3.13.15 and wheel 0.2.1; metadata-only activation with the corresponding Engine |
| Installed Python SDK/worker and packaging | 11 + 4 + 5 PASS; project tools 68 cases, 2 skips for Windows symlink privilege (WinError 1314) |
| Frozen SDK 0.2.1 Release consumer | 8/8 against each Engine; baseline not rebuilt and Engine hashes match validation |
| Historical 0.4.0 kit and ACCEPTED evidence | Inventory and source gate PASS; 317 accepted-evidence hashes intact |

Complete native suites passed in 2374.95 s (Debug) and 1496.44 s (Release). They include
three C++ variants, historical IDs/overrides, external read-only SDK, separate CLI
validation, process auditing, twenty unchanged builds, twenty edits, dependencies,
Clean, retention and interruptions. Python and Generate gates complete six variants;
the root's 31 disabled optional cases are not counted as real Python coverage. No
user/generated-project Test plan or hardware was launched; required regressions use
simulated fixtures. DEV-01.5 is not started.

Retained real example: native `managed-extension` keeps
`managed-extension.simulated-source` while displaying `PicoScope2204A`, and
`managed-extension.measure-value` while displaying `Read_Wave_Form`. The added command
uses `managed-extension.trigger`. Python verifies the same relationship under
`managed-python`. Positive copies have three components, publisher `New author`,
version `2.3.4`, two Unicode descriptions and no description for the added command.
See evidence `managed-components.json`.

Local evidence: `source/ARTestDev/build/dev014b-evidence/`, including `README.md`,
`commands.md`, `final-results.json`, original/corrected logs, `retained-fixtures.json`,
compact packages/receipts in `fixtures`, regression binaries/ZIPs in `candidate`, and
source snapshot. `candidate-source-hashes.json`, `candidate-staging-hashes.json` and
`evidence-hashes.json` identify the candidate. Snapshot/diff includes preserved
preexisting changes; not all differences from HEAD belong to this new work. No commit/push.

Initial failed attempts are retained: quoting, FileTracker permissions, Python version
check, unsupported CLI doctor usage, probe longPathAware manifest and syntax assertions.
README explains corrections and repetitions; no known functional failures remain in
this matrix. The collector also retains deliberately incomplete test revisions; an
unselected revision without a package does not mean candidate corruption. Verification
covers Windows x64 and the stated interpreter, without another Windows-user trial or
hardware. Similarity remains local/advisory; no anchor migration, reidentified forks
or new installer are provided.

### Compact Architect prompt

Review only DEV-01.4-B in `D:\GitHub\main\ARTestCLI`. Read AGENTS, this guide and
`source/ARTestDev/build/dev014b-evidence/README.md`, results and hashes. Assess A–D,
six variants, portable identity, Description, collisions/warnings, compatibility,
external SDK, real Python and integrity/incrementality. Preserve the working tree
and ACCEPTED stages; do not advance DEV-01.5 or commit/push. Return **DEV-01.4-B
ACCEPTED** or **DEV-01.4-B REQUIRES FIXES**, with prioritized findings and evidence.
The copyable prompt is also in `architect-review.txt`.

## Bounded correction of both blockers (2026-09-27)

This revision supersedes the prior candidate in only two respects and was accepted
by the Architect. Previously ACCEPTED stages are unchanged.

- Generate inserts Description only beside the Python declaration terminator. It does
  not reinterpret text inside names. Actual `name="simulated=True,"` and
  `name="requires=(CONTRACT,),"` examples remain exact in driver-command and their
  respective driver-only/command-only variants.
- `scripts/prepare-python-example.ps1` consumes the path returned by the current
  `package.py sdk` generation in a new SDK subdirectory. It does not search old outputs
  by version/date/glob or overwrite historical wheels.

Additional evidence: `source/ARTestDev/build/dev014b-blockers-evidence/`, containing
complete authoring-suite Debug/Release logs, real preparations with clean output and
preexisting wheel 0.2.0, receipts, installed versions, hashes and corrected-candidate
snapshot. The real Python parser checks exact names, namespace/IDs, empty per-component
Description and no driver in command-only. Previous six-variant/readable-ID tests remain.
README records rerun results/limits. Original `dev014b-evidence` stays unchanged and
must not be confused with new binaries. The extensive matrix unrelated to these
blockers is not repeated here.

## Architect closure (2026-09-28)

Decision: **DEV-01.4-B ACCEPTED**. Focused review: 55 tests passed per configuration,
no failures/skips; 45 source and 4373 evidence files verified without discrepancies.
Receipts select Python SDK 0.2.1 with clean output and preexisting 0.2.0; historical
wheels are preserved. Before documentation closure, all 45 files were checked again
against the sealed candidate. Closure status updates affect documentation only and
do not replace sealed manifests/evidence. DEV-01.5 may begin through its bounded
handoff; it is not part of this acceptance.
