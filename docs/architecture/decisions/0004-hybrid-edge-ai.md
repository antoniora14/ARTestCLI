# 0004 - Plan locally and execute through the Windows station

Approved direction, 2026-12-07. The [master roadmap v0.2](../roadmap-pre-dotnet.md)
owns sequencing. Implementation, network protocols and physical tests are pending.

## Responsibility boundary

The first demonstration is future work. The following split describes behavior
to validate later. It introduces no endpoint, wire format or public API now.

| Owner | Input and responsibility | Boundary |
| --- | --- | --- |
| ARTest Edge AI Agent on VENTUNO Q | Interpret text locally, extract structured intent, clarify missing data, plan steps and deterministically produce the complete ARTest.Script v1 JSON on the board. | No direct instrument access, approval or official verdict. Model output is untrusted. |
| Windows station with ARTestCLI and operator policy | Receive the proposed JSON, check authorization against the selected configuration and exact plan, invoke the Engine and return its results. | Keep CLI thin. No AI interpretation, planning or script generation. No new authorization mechanism is implemented here. |
| ARTestEngine and registered extensions on Windows | Validate and compile offline. Execute only an authorized request, manage drivers, evaluate approved criteria and produce original outcomes and cleanup evidence. | No AI interpretation or inference of missing criteria. Keep the Engine independent of the model. |

For the same approved structured intent, catalog and configuration snapshot,
and generator version, require identical script content. Test this independently
of variability in language interpretation. A missing command or driver must
yield a refusal. Do not invent addresses, thresholds, units or operations.
The first physical comparison requires an independent reference reading, unit
and tolerance selected in advance. Link the request, script, approval, recorded
reading, reference, verdict and cleanup. An AI explanation cannot replace them.

## Decision

Keep the existing C++ and Python execution station. Start with one Linux ARM64
VENTUNO Q interpreting text, one Windows x64 station and one approved read-only
measurement scenario. Evaluate local inference against a fixed prompt corpus
before investing in a Linux Engine port. Voice, vision, a persistent ARTest
Service and multi-station scheduling remain outside the first demonstration.

- The Agent proposes an intent, a Test plan and an explanation. Constrain generation
  to Script v1, canonical commands, primary contracts and known schemas. Ask for
  missing limits or ambiguous units. Reject missing capabilities and unsupported
  operations. Treat model output as untrusted data.
- The station owns its permitted packages, resources, addresses, limits and
  execution approval. Separate static descriptors from configured resources
  and from the inventory established during driver initialization. Offline
  inspection must never use activation, install dependencies or probe hardware.
- Evaluate an opt-in structured CLI channel for the existing compile report and
  run result v2. Keep console behavior, exit codes, default result v1 and the
  private worker protocol intact. Review any new public surface separately.
- Start with fixtures and local files, then an authenticated, bounded exchange.
  The adapter must accept only defined operations. Never pass model-supplied
  shell commands, arbitrary paths or worker IPC to the station. Use one CLI process
  per request initially. A per-Engine lease cannot protect another process.
- Bind operator approval to the exact plan, requirement, station, resource
  configuration and catalog content. Reject changes and repeated requests.
  Correlate the original request, approval, execution, steps, attempts and
  immutable result. On response loss query the recorded state. Never replay
  an uncertain effect. Reconcile the affected resource before reuse.
- Engine owns validation, sequencing and overall status. Registered commands
  evaluate approved measurement criteria. Explain the original verdict, technical
  errors and cleanup outcome separately. Never infer physical shutdown from
  process termination or an attempted cleanup event.

## Consequences

C-03 must exercise both confirmed shutdown and missing acknowledgement.
C-04 must exercise per-session modular inventory. INT-03 and INT-04 inform
readiness. C-06 must cover any observed CLI lifetime regression and precede
persistent subscribed hosts. Keep C-02 as a simulator example only.

Compare inference, transport, acquisition and cancellation latency separately.
Only measured requirements justify STM32 timing work, containers or a migration
of the current Windows build. Keep Windows support and one shared Core.
