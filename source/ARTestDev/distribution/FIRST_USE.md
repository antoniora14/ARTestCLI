# First use — ARTestDev 0.5.0 (evaluation)

Double-click the MSI to install. Choose a drive and folder you can write to. The
SDK is installed in its `sdk` subfolder; keep projects outside that folder. Python,
Visual Studio and ARTestCLI are not installed. Installation does not change PATH.
Open `sdk/ARTestDev.exe`. You do not need to install Qt or use a terminal.

Before the exercise, prepare these prerequisites manually:

- Python: standard CPython 3.13 Windows x64 with GIL, venv and pip, plus a Python
  editor. The interpreter and editor are separate selections.
- C++: Visual Studio with MSBuild, MSVC v145, C++20 and Windows SDK. ARTestDev can
  create the project before you install the compiler.
- Integrate: a separate compatible ARTestCLI installation. You can create, open
  and edit without it. Multiple projects can use the same destination.

1. Click **Create your own Driver, Command or both** on Welcome.
2. Select Python or C++, driver, command or both, a name and workspace. The
   suggested workspace is `C:\Users\Public\ArtestDev`; you can choose another
   folder outside the SDK.
3. Click **Generate**, then **Edit**. Select your editor manually if it is not
   detected. Open the behavior file indicated by ARTestDev.
4. For the exercise with both components, change only the command's result message:
   add `DEV017 observation` to its text. Do not change the metadata description
   or replace every occurrence. Save the file. In C++, use Build in Visual Studio,
   x64, with the configuration you will select for integration. Python needs no
   Build or manual preparation.
5. Select **Integrate to ARTestCLI**, choose the separate installation and complete
   the dialog fields. Use writable data folders outside the SDK. Wait for
   confirmation of the extension/revision and destination. If C++ reports a
   missing or stale Build, return to Visual Studio, build and repeat Integrate.
6. Repeat Integrate without changes, then after another identifiable edit.
   Preserve diagnostics on failure; the previous revision must remain intact.

Integrate does not execute a Test plan. **Run Test plan** is optional and separate,
and requires offline validation and explicit authorization. Do not connect
hardware for this exercise. Studio remains disabled. If a prerequisite is missing,
follow the diagnostic, install it manually and check again; ARTestDev does not
download or install it.

To update the SDK, use a new folder and preserve the previous SDK while projects
still reference it. Open the project with the new ARTestDev. Do not move Python
environments manually. Check compatibility of older projects before removing the
previous SDK. Uninstalling through Windows removes only SDK files registered by
MSI; external projects and preferences are retained. Do not change files inside
the SDK: an inventory mismatch requires reinstallation.

## Observer record (not automated acceptance)

Observe someone unfamiliar with the project complete Python and C++ using this
guide. Record the MSI version and SHA-256, SDK location, previously installed
prerequisites, language/variant, project, IDE, exact file and edit, CLI destination,
result/revision, actual steps, errors and all assistance received. Retain
screenshots with consent. Record any requested Test plan separately.

Do not provide internal instructions during the journey. If coordinator
intervention, shell commands or internal JSON editing are needed, mark BLOCKED,
record the point, correct the product and repeat the observation. Do not present
an automated test as human observation. Until both languages have been observed,
the human gate remains PENDING.
