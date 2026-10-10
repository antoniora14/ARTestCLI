# ARTestDev DEV-01.1 — opening and inspection

Status: **DEV-01.1 ACCEPTED**, confirmed by the owner. This document describes
that accepted delivery; the newer flow is documented in
[Generate/Edit DEV-01.2](artestdev-dev01-2.md).

This delivery introduces only the application foundation. Select an existing
project folder and an extracted development kit directory. The window shows the
language, variant, extension, SDK and local tool, along with corrections for
missing files and prerequisites. For Python, it only runs
`python/tools/project.py check` with the interpreter configured in the project;
for C++, it does not start Python. Kit inspection verifies the complete SHA-256
inventory outside the UI thread. No Test plan is prepared, built, registered or
executed.

DEV-01.1 fully validates only the historical 0.4.0 kit manifest declaring CLI,
Engine and the Python runtime. A directory without that manifest, or with another
schema, is reported as an unsupported format with partial validation. It is not
treated as an intact historical kit, and the future authoring SDK is not assumed
to contain those runtimes. Its new manifest belongs to DEV-01.7.

## Pinned tool combination

The verified combination is Qt **6.8.3** `msvc2022_64`, **MSVC v143 14.44.35207**
from Visual Studio **2026 Insiders**, CMake **4.3.1-msvc1**, and Windows SDK
**10.0.26100.0**. CMake identified the compiler as **MSVC 19.44.35229**.
`CMakeLists.txt` requires exactly Qt 6.8.3 and rejects v145. The
[Qt 6.8 matrix](https://doc.qt.io/qt-6.8/supported-platforms.html) lists MSVC 2022
x64; the Insiders IDE can use a side-by-side v143 installation. The application
was built and opened in Debug and Release with this combination. Compatibility
of the Qt binaries with v145 is not claimed.

The official public `qtbase` 6.8.3 package was extracted without a Qt account into
`source/ARTestDev/Qt/6.8.3/msvc2022_64`. It contains Core, Widgets, Concurrent,
Test, tools and plugins required by this application. Its SHA-1 matches the one
published alongside the archive in the
[official repository](https://download.qt.io/online/qtsdkrepository/windows_x86/desktop/qt6_683/qt6_683/qt.qt6.683.win64_msvc2022_64/).
This is a portable development installation under `source/ARTestDev/Qt/`, ignored
by Git, not a global installation or a modification of the accepted kit. The
application and extensions can use different toolsets because they communicate
through files and processes without sharing C++ objects.

## Build and launch

For Visual Studio Insiders, open `source/ARTestDev/build/ARTestDev.slnx`. The
generated solution sets `ARTestDev` as the startup project. Select `Debug | x64`,
build with **Ctrl+Shift+B**, and start the debugger with **F5**. Editable files are
under `source/ARTestDev`: `Main.cpp` contains the window, `Inspection.cpp` reads
projects and kits, `ProcessAdapter.cpp` manages the asynchronous process, and
`tests/Tests.cpp` contains tests. `CMakeLists.txt` defines the solution; `.vcxproj`
files under `build/` are generated and can be regenerated.

The summary distinguishes portable configuration, kit, local tools, and ARTestCLI
as a separate installation. For Python, `check` reports pending, successful,
failed, or missing/incompatible prerequisite from its JSON. Success does not mean
the environment has been prepared. **Check again** rereads selections after a
manual correction. It does not download or install components. Supervision
prevents overlapping checks while termination of the previous process remains
unconfirmed. Opening C++ checks the local MSBuild and native SDK paths but does
not yet certify that the compiler, toolset and Windows SDK can build the project.
It does not validate a separate ARTestCLI installation: that is not required for
opening, and its selection belongs to later stages.

Building `ARTestDev` automatically copies required Qt DLLs and plugins beside the
executable with `windeployqt`, allowing F5 and direct execution without modifying
`PATH`. `source/ARTestDev/build/` contains the solution, Visual Studio projects
and executables; `source/ARTestDev/Qt/` contains the portable Qt distribution.
Both directories are local and ignored by Git. Earlier failed attempts, temporary
files and logs under `artifacts/dev01.1/` were deleted at the user's request.

From the repository root:

```powershell
$cmake = 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$qt = (Resolve-Path source/ARTestDev/Qt/6.8.3/msvc2022_64).Path
& $cmake -S source/ARTestDev -B source/ARTestDev/build `
  -G 'Visual Studio 18 2026' -A x64 -T v143 `
  '-DCMAKE_GENERATOR_INSTANCE=D:/Program Files/Microsoft Visual Studio/18/Insiders' `
  "-DCMAKE_PREFIX_PATH=$qt"
& $cmake --build source/ARTestDev/build --config Debug
& $cmake --build source/ARTestDev/build --config Release
$env:PATH = "$qt\bin;$env:PATH"
$env:QT_PLUGIN_PATH = "$qt\plugins"
& source/ARTestDev/build/Debug/ARTestDev.exe
```

`ctest --test-dir source/ARTestDev/build -C Debug --output-on-failure` and its
`-C Release` equivalent run the tests. Executables are located at
`source/ARTestDev/build/Debug/ARTestDev.exe` and
`source/ARTestDev/build/Release/ARTestDev.exe`. `ARTestDev.exe --smoke-ui` displays
the window and exits after 500 ms. In the Codex environment, initial compiler
detection and MSBuild required execution outside the sandbox because of a
`FileTracker` access error.

## Files for a future commit

Code, `CMakeLists.txt`, `.gitignore`, tests and this guide are source files to
review and version. `build/`, `Qt/` and `downloads/` are local and ignored by
`source/ARTestDev/.gitignore`; they must not be committed. After cloning, another
developer must provide Qt 6.8.3 `msvc2022_64` and run the CMake configuration above.

## Runtime dependencies

For local debugging, `windeployqt` copies DLLs and plugins detected for each
configuration. A future delivery must review actual dependencies and notices.
The matching Microsoft Visual C++ redistributable is required. Debug requires
MSVC development libraries and is not a redistribution configuration. Include Qt
license texts and notices for the third-party components actually shipped. See
the [Windows deployment guide](https://doc.qt.io/qt-6.8/windows-deployment.html)
and [Qt licensing](https://doc.qt.io/qt-6.8/licensing.html). DEV-01.1 does not modify
the accepted ZIP or produce a distributable package.

## Validation performed

The DEV-01.1 correction built in Debug/Release; CTest reported 1/1 suites passed
in each configuration. Focused cases cover normalized paths and escapes, another
CWD, portable/local separation, Python JSON status, stale results, C++ independence
from Python, timeout, bounded output, and unconfirmed termination injected by a
termination operation that does not stop the child. UI smoke from another CWD
exited with 0 in both configurations. The full Engine regression was not repeated,
and the SDK was not rebuilt.

Before that correction, Debug and Release `scripts/build.ps1` builds passed with
242 tests passed and 31 disabled per configuration; XML/HTML consistency was
checked before deleting results. The first sandbox attempt failed with
`MSB4018`/`FileTracker` and succeeded when repeated outside that restriction. The
user requested deletion of generated logs/results from the first DEV-01.1
delivery, so these historical results are retained as a summary. The new
unconfirmed-termination test exercises the adapter's actual branch with controlled
injection; it does not claim to create an operating-system process that cannot be
terminated.
