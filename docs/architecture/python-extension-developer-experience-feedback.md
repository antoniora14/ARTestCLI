# Python extension developer experience: PicoScope exercise

> Disposition recorded on 2026-09-13: ARTestCLI retains this file as historical
> feedback from the support exercise. The approved initial scope is
> **PY-DX-01 — Python Developer Experience: create, prepare and run**.
> See the [current roadmap](roadmap-pre-dotnet.md) and
> [execution plan](../planning/py-dx-01-execution-plan.md).
> Observations, proposals and review-status references below reflect their original
> date and do not expand the approved scope.

Date: 2026-09-11.
Status: observations and proposals for discussion, not an architecture decision.

## Context and evidence

A guided support exercise integrated a PicoScope 2204A using Python 3.13 x64, ctypes
and the ps2000 API from PicoSDK installed on Windows. The user confirmed from execution
output that ARTest initialized the driver, executed the identification command, checked
the model and closed the connection. The session ended with one passed step and exit
code 0. This evidence covers identification and lifecycle, not signal acquisition.

The package contains a driver and a command sharing one prepared package environment.
Lib/site-packages contains the SDK and dependencies; Scripts contains virtual environment
tools. The artest-environment.json receipt records preparation and integrity, while
python-environments.json associates extensions with local receipts.

## User observation

Manual package generation, environment preparation and association writing are too
complex for a junior developer. The user questioned the architecture after finding
Lib and Scripts in each environment and asked to retain these questions for a future
Architect discussion. The user explicitly requested that the instrument exercise
continue.

## Observed friction

- Developers must know package.py, the SDK wheel, dependency file, entry point, output
  paths and association file.
- Absolute paths and PowerShell variables add configuration burden.
- A relative output path ended up somewhere unexpected during the tutorial; the cause
  was not investigated.
- Each independent package currently needs its own prepared environment, potentially
  duplicating dependencies and consuming disk space.
- Code changes require a new output destination and corresponding prepared environment,
  leaving users to manage folder versions.
- External PicoSDK must be installed and its DLL with the correct architecture located
  explicitly.

## Proposals for evaluation

Separate developer experience from execution isolation/supervision decisions. Improving
the former does not by itself require replacing IPC or embedding Python in Engine.

Provide project configuration and tools to automate:

1. Creating an extension project with minimal examples.
2. Generating and validating metadata.
3. Preparing the environment and registering its location.
4. Executing a Test plan.
5. Updating packages and conservatively managing previous versions.

Desired interface example, neither implemented nor committed:

```text
artest extension new Pico2204A --language python
artest extension build
artest extension run PicoIdentity.json
```

Simplification must preserve integrity validation and preparation errors; it must
not depend on editing receipts or installing dependencies during test execution.

## Architecture questions

- How should the fast development cycle differ from a verified distribution?
- Where should ARTest manage environments, associations and versions, and how should
  it clean them without deleting foreign data or environments in use?
- Should environments remain per-package or should compatible environments be reused?
  Evaluate dependency conflicts, updates, isolation and disk savings.
- How should external dependencies such as PicoSDK be declared, located and verified?
- How should missing interpreters, wrong architecture, missing DLLs, busy devices and
  preparation failures be presented?
- How can all relative paths resolve predictably?
- Which responsibilities belong to CLI and which to a future Studio interface?

## Suggested improvement criteria

- A new user can create and run an extension through a short flow without manually
  writing associations or locating the SDK wheel.
- Ordinary code changes do not require choosing folder suffixes.
- Developers can inspect managed locations and dependencies.
- Failures show a specific cause and recovery action.
- Native operation still requires no Python.

## Follow-up

Continue PicoScope driver/commands. Proposed next step: bounded channel A acquisition
and calculation of minimum, maximum and peak-to-peak voltage. The user chose the
PicoScope's built-in generator. The proposed signal is a 1 kHz sine wave, 1 V peak to
peak, 0 V offset, externally connected to channel A. Connection and acquisition have
not yet been verified.

Document retained locally for a future review. It has not been sent to the Architect
and no architecture change has been requested.
