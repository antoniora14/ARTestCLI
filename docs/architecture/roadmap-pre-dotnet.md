# ARTest master roadmap · v0.2

**Strategic direction approved · 2026-12-07 · Only DEV-01.7 closure is authorized.**

**Solid Foundations. Controlled Complexity. Incremental Development. Engineering Reliability.**

This file is the sole authority for sequence and priorities across ARTest.
Its historic filename preserves existing links. Revision 0.2 incorporates the
owner's six clarifications to proposal 0.1. The Spanish review is a dated
snapshot. Architecture decisions explain boundaries, delivery plans define
checks and evidence records describe what actually happened. None can advance
a phase. Keep earlier IDs, package identities, failed attempts and acceptances.

**Current decision.** Candidate 014 is under evaluation. DEV-01.7 remains open. Follow the
[DEV-01.7 closure plan](../planning/dev01-7-closure.md) and the
[candidate record](../sdk/artestdev-dev01-7.md). The
[historical preference decision](../planning/dev01-7-preferences.md) is separate.
Neither this revision nor technical completion constitutes owner acceptance.
Stop at the DEV-01.7 verdict. No new features, public contract changes, C-03,
Agent implementation, physical instrument tests or SDK removal are authorized.
D4.3 (.NET) is paused. DEV-01.6 and earlier accepted work remain closed.

## Development policy

One engineer with AI assistance should be able to reproduce and maintain each
increment. Keep one implementation scope active. Prefer the smallest change
that closes an observed gap. Add infrastructure only for a demonstrated need,
with a measurable benefit and a maintenance cost the project can sustain.

| Area | How to decide |
| --- | --- |
| Engine, contracts, Test plan execution, drivers and physical safety | Require explicit ownership and limits, deterministic validation, compatibility, negative tests, cancellation, recovery and honest reporting of uncertain effects. Never trade these controls for convenience. |
| Tools, UI, packaging and deployment | Reuse existing scripts and local builds. Verify the supported journey, diagnostics, integrity and preservation of user data. Defer speculative abstractions, infrastructure and unrelated polish. |
| AI and hardware concepts | Test one hypothesis in isolation with bounded inputs, a measurable outcome and a recorded limitation. Use fixtures first. A prototype cannot establish production readiness or authorization. |

### How Juan, Work and Codex collaborate

Working agreement recorded on 2026-12-09. Juan is the project owner and the
engineer responsible for ARTest. He sets priorities, authorizes scope changes
and decides whether to accept each milestone. Work and Codex are the two
places where he uses AI assistance.

1. In **Work**, Juan and the principal architect define the objective, scope
   and evidence needed to accept the change. The architect maintains this
   roadmap, the architecture decisions, technical documentation and operating
   procedures. A short task in the Codex chat can refer to an existing plan.
2. In **Codex**, carry out the authorized task in the project checkout. This
   includes code, scripts, Git operations, environment setup and tests. If a
   finding requires a change to the architecture, scope or acceptance criteria,
   bring the finding back to Work before proceeding with the affected change.
3. Bring the result back to **Work** with the revision or local diff, what was
   tested, the evidence location and any failure or untested case. The architect
   reviews it against the agreed criteria and updates the relevant record.
   Juan's explicit verdict closes the milestone.

## Independent VENTUNO Q research

While Phase 1 is in progress the owner may independently explore Linux, Docker,
Zephyr, STM32, NPU acceleration and local inference. Capture the setup, question,
measurement and limitation when useful. Examples include memory and latency for
a fixed text sample or a comparison of local execution environments. These
experiments are optional and do not gate DEV-01.7. They do not start Agent or
station integration, require changes to ARTestEngine, select a deployment stack,
authorize physical instrument use or count as end-to-end acceptance.

## First end-to-end objective

After simulation and separate authorization, demonstrate one text request, one
VENTUNO Q, one Windows station and one authorized instrument in a simple
read-only scenario. The [hybrid decision](decisions/0004-hybrid-edge-ai.md)
assigns language interpretation, structured intent, planning and deterministic
ARTest.Script v1 JSON generation entirely to the Agent on the board. The
Windows station owns validation, authorization, execution and original results.
Neither CLI nor Engine performs AI interpretation.

The demonstration passes when the authorized script can be traced to the
request, a reading with units agrees with independent evidence within a
predeclared tolerance, and the original verdict and cleanup status remain
visible. An ambiguous instruction must prompt clarification. An unavailable
capability, changed plan or missing authorization must prevent execution.
Do not expand the command set or instrument inventory before this cycle works.

## Seven phases

Only the first work item of Phase 1 is active. Each subsequent implementation
requires explicit authorization. The phase exits below are broader than the
current delivery. The strategic phases do not renumber the DEV-01 milestones.

| Phase | Dependency and work | Exit evidence |
| --- | --- | --- |
| 1. Windows foundation | Finish DEV-01.7, then C-03, then C-04. Apply the scoped C-05 to C-07 and D4.4 criteria below. | One reproducible candidate with separate Debug/Release, SDK, prepared Python, frozen consumer, cancellation, recovery and modular simulation records. Document limitations and unresolved findings. |
| 2. AI readiness | After phase 1, specify offline component descriptions, station configuration and machine-readable compile/run reports. | Valid fixtures compile without activation. Reject unsupported IDs, contracts, units, ranges and stale snapshots before execution. Trace request, plan, station, approval, run, step and attempt. |
| 3. Local text agent | Use phase 2 fixtures for local interpretation, structured intent, planning and deterministic Script v1 JSON generation on VENTUNO Q. | Valid prompts compile. Missing capabilities are refused, missing criteria prompt clarification. Record negative cases, memory and latency. No device access. |
| 4. Hybrid integration | Verify simulated exchange before a separately authorized single-instrument read on one station. | Match the approved plan and independent measurement. Reject changes, duplicates and replay after lost responses. Preserve Engine results and cleanup status. |
| 5. Linux port | After hybrid evidence, evaluate a native Linux x64 slice before ARM64. Keep one Core. | Compare compilation, results, cancellation, cleanup, SDK consumers and drivers with Windows. Validate process isolation separately. |
| 6. All-in-one | Compare local ARM64 and hybrid operation under concurrent inference and acquisition. | Meet workload budgets for timing, memory and stability. Keep hybrid operation if budgets are missed and AI out of real-time loops. |
| 7. Expansion | Select one scope at a time. D4.3 stays paused unless the owner separately reopens it after C-03/C-04 and applicable prerequisites. | External .NET consumer and mixed-runtime parity, Studio execution equivalence, or exclusive ownership across stations, according to scope. |

C-05 requires repeatable configuration outside the original checkout and measured
build prerequisites. Hosted CI is recommended. C-06 requires lifecycle coverage
on the supported CLI path. A reproduced failure there blocks baseline acceptance.
Resolve concurrent unsubscribe and session ownership before persistent subscribed
hosts, D5 execution or API stabilization. C-07 requires explicit support limits
and a decision record. Broad external review can wait. A focused independent
review is recommended before hardware. No ABI freeze is implied.

D4.3 is **deferred**, including the .NET host, SDK, generator and activation.
Keep its design. Split D4.4 evidence without declaring the stage complete:

- At baseline, verify external C++ and Python consumers, dependency diagnostics,
  offline preparation, repeated sessions, crash handling and resource cleanup.
- Before physical integration, measure all four C++/Python command-driver pairs.
  Record raw samples, startup, percentiles, cancellation, failures, process and
  handle counts separately from inference and network latency.
- After D4.3, add .NET deployment, soak and cross-runtime conformance. D5 retains
  its own integration requirements.

See the [hybrid architecture decision](decisions/0004-hybrid-edge-ai.md).
The approved phases above supersede the original scheduling of D4.3 and D4.4.

## Decision and baseline

C-02 is **ACCEPTED and closed**, committed in
`3ca474ee0f10fc2a3d238a244b4a1c71fc0a24c6` and pushed according to the owner's
closure confirmation. At the C-02 closure, branch `main` and its upstream matched that commit. The dedicated acceptance was executed against
source candidate
`20d3bb6b160ab7f6921fefc45219b7db6c670a3dc5381586d75b7cdb7708aa1c`,
before the commit was created. Candidate identity is not a Git commit hash.

The owner approved **PY-DX-01 — Python Developer Experience: create, prepare and
run** before C-03. This is Python authoring tooling over existing mechanisms,
not a new runtime architecture, a contract revision or a multi-language platform.
See the [execution plan](../planning/py-dx-01-execution-plan.md) for its complete
scope and staged acceptance. The [SDK authoring journey](../planning/sdk-authoring-journey.md)
records the install -> create -> edit -> build -> register outcome and the new
extracted-kit, guided-authoring and installation-registration gates. C++ parity
reuses its existing SDK; C# remains deferred to .NET.

The owner requested a basic graphical authoring journey without the repeated
PowerShell steps. **DEV-01 — ARTestDev: graphical extension development** is now
inserted after PY-DX-01 and before C-03. Read its
[scope and technology decision](artestdev-initial-scope.md) and
[delivery roadmap](../planning/artestdev-roadmap.md). DEV-01.1/01.2/01.2-A/01.3/01.4
are ACCEPTED. DEV-01.4-A (incremental native builds and bounded retention) was
accepted on 2026-09-25 after its selective-recompilation correction.
The readable-ID Generate correction is ACCEPTED. DEV-01.4-B
([simplified authoring and managed identities](../sdk/artestdev-dev01-4-b.md))
is ACCEPTED after its two blocker corrections (2026-09-27). It includes optional
driver/command Description in code. DEV-01.5 is ACCEPTED on 2026-09-28, including
the diagnostic Clear corrections; see its [guide](../sdk/artestdev-dev01-5.md).
DEV-01.6 is ACCEPTED on 2026-10-01; see its [guide](../sdk/artestdev-dev01-6.md).
The owner authorized DEV-01.7 consolidation on 2026-12-07. Acceptance remains pending.
The owner subsequently required separate authoring SDKs/projects and an independently
selected ARTest installation. The [scope amendment](artestdev-initial-scope.md)
replaces the proposed bundled evaluation target for new DEV-01 distribution;
it leaves the accepted PY-DX-01 artifact and its inventory unchanged.
The latest owner diagram sets Welcome -> form -> Generate -> Edit -> Integrate
as the GUI journey. C++ builds in Visual Studio; Python prepares inside Integrate.
Only ARTestCLI is an operational destination. Integrate to ARTestStudio remains
a disabled future menu item, with no dependency on unfinished Studio integration.
The seven main delivery stages are retained, with DEV-01.4-A and DEV-01.4-B inserted; optional
Test plan execution stays separate. The latest owner requirements remove the
bundled Python runtime, allow SDK installation on a chosen drive/folder, suggest
C:\Users\Public\ArtestDev as an editable workspace and require detection plus
manual setup messages for missing Python/Visual Studio/components. No dependency
download or installation assistant is included. The SDK's own installer belongs
to DEV-01.7. This does not authorize D5 or alter C-03/C-04.

## Historical pre-.NET order

| Order | Work | Current disposition |
| --- | --- | --- |
| 1 | C-01: external-effect uncertainty | Completed prerequisite; preserve its result semantics |
| 2 | C-02: bounded TCP SDK example | ACCEPTED and closed; see the [checkpoint](checkpoint-c02-tcp-hello.md) |
| 3 | PY-DX-01: Python Developer Experience: create, prepare and run | ACCEPTED and closed; see the closure record |
| 4 | DEV-01: ARTestDev graphical extension development | DEV-01.1/01.2/01.2-A/01.3/01.4/01.4-A and readable-ID correction/DEV-01.4-B/DEV-01.5/DEV-01.6 ACCEPTED; DEV-01.7 pending |
| 5 | C-03: cleanup, recovery and unconfirmed physical state | Pending; mandatory before .NET |
| 6 | C-04: minimal modular instrument scenario | Pending; depends on C-03 and remains mandatory before .NET |
| 7 | D4.3: .NET runtime parity | Deferred. Requires preceding gates and a separate start decision |
| 8 | D4.4: deployment, compatibility, resource soak and measured performance | Incremental evidence as specified above |
| 9 | D5: Studio integration | Subsequent work with its own integration gates |

PY-DX-01 and DEV-01 do not absorb C-03 or C-04 or claim their acceptance.
C-01..C-04 remain the pre-.NET consolidation gates; the tooling priorities add
PY-DX-01 and DEV-01 to the sequence. Completion of a tooling stage does not
authorize the next phase. DEV-01 uses CLI subprocesses, not Studio/Engine API
subscriptions, and does not satisfy or waive C-06 for its existing scope.

## Historical delivery sequencing added on 2026-09-15

Stage 4 keeps its scoped run orchestration. New Stage 4A packages the development
kit; 4B depends on 4A and supplies guided create/build; 4C depends on 4B and supplies
registration with a selected installation. 4A may proceed independently of Stage
4 and is the first new delivery unit. Stage 5 waits for Stage 4 and all three new
gates, including a first-use exercise and installed-target verification.
This is an explicit extension of the original repository-oriented authoring scope,
not retroactive failure of accepted Stages 1-3 or authorization of .NET. It does
not create a multi-language runtime or waive the following C-03/C-04 gates.

## Preserve the remaining checkpoints

C-03 distinguishes cleanup attempted, acknowledged shutdown and unknown physical
state. It must cover partial initialization, disconnect and cancellation, bounded
device-specific recovery and ownership that prevents recovery racing device I/O.
Acceptance needs separate missing-ACK and confirmed-shutdown cases, retained
failure/uncertainty and cleanup opportunities. Simulator evidence proves only
simulated state. Generic emergency scripts in Core, physical-safety guarantees
and untested watchdog/interlock claims remain excluded.

C-04 uses stable contracts/manifests, configured resources and a session-scoped
inventory discovered and validated during Initialize. Offline compile validates
structure, IDs and ranges without hardware. Acceptance covers present/absent
resources, incompatible capability, invalid IDs/ranges, separate instances and
operation-state rejection. No wildcard relaxation, dynamic manifest rewrite,
hot-plug, plan expansion or general preflight phase is introduced.

C-05 (build accessibility and measured Windows CI), C-06 (subscription quiescence
and session ownership) and C-07 (stability criteria and external review) remain
separate pending work. They are not blanket prerequisites for PY-DX-01 or .NET;
a concrete shared-contract regression may change that disposition. C-06 remains
mandatory before D5 execution/UI integration or stabilization of that API.
C-07 does not declare ABI 1.0. This decision does not initiate any of these items.

## Known incidents and parallel work

| Item | Disposition for subsequent authoring work |
| --- | --- |
| Python Debug/Release timeout | Closed: `TIMEOUT CLOSURE ACCEPTED`. Do not reopen without a concrete regression. Preserve eager activation, integrity and `Wait(30000)`. |
| `ARTESTPKG015` | Separate, nonblocking publication incident. A sharing-violation mechanism was reproduced; exact attribution of the historical failure remains unproven because its original log is unavailable. Do not claim the build graph was repaired. If current tooling validation encounters it, preserve the log and report the affected gate; graph repair needs separate scope. |
| ProcessWorker Release intermittent failure | Cause remains unresolved; isolated rerun and later complete aggregate passed. Keep as a separate follow-up, not an automatic blocker. A recurrence must be recorded and assessed, never hidden with retries until green. |
| PicoScope/support | Existing device-specific feedback remains a design input only. Physical instrument testing is not authorized. Physical availability, vendor installation and latency work are not required to accept the hardware-free initial tooling flow. |
| Additional C-02 fault/concurrency cases and other deferred improvements | Remain deferred unless the new tooling exposes a concrete regression relevant to its own acceptance. Do not expand this iteration to collect unrelated fixes. |

## Closure evidence and document ownership

The C-02 evidence index is
`artifacts/acceptance/c02/dedicated-acceptance-20d3bb6b-20260913T005756Z/acceptance-record.md`
with `provenance.json` and `SHA256SUMS.txt`. The timeout record remains under
`artifacts/acceptance/c02/python-timeout-sha-only/current-eager-candidate/`.
These are local generated evidence, not a requirement to commit artifacts or
manual reports. This roadmap records the accepted decision; it does not rerun or
replace those records.

The [PicoScope developer-experience feedback](python-extension-developer-experience-feedback.md)
is a historical input, now located in ARTestCLI. Its original proposals are not
all approved features. The PY-DX-01 execution plan governs its closed iteration; the DEV-01 scope
and delivery roadmap govern the new GUI work.
