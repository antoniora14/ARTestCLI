# ARTest authoring SDK — local evaluation notices

ARTest redistribution terms have not been selected for a public release. This
candidate is for local evaluation only; it is not signed or published.

Qt 6.8.3 Core, Gui, Widgets, Concurrent and qwindows are dynamically linked,
unmodified libraries, copyright The Qt Company Ltd. and contributors. The full
upstream SBOM is preserved as qtbase-6.8.3.spdx, including third-party copyright,
license identifiers and extracted nonstandard license texts. LGPL-3.0.txt and
GPL-3.0.txt reproduce the corresponding license terms. Upstream source for this
version: https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qtbase-everywhere-src-6.8.3.tar.xz
Qt source/build and relinking obligations must be satisfied before redistribution;
this notice does not claim that public release review has occurred.

Microsoft Visual C++ runtime DLLs are application-local dependencies of ARTestDev
and Qt, not a compiler or a prerequisite installer. Microsoft copyright and
redistribution rights remain applicable to the supplied licensed Visual Studio
redist inputs. No system runtime is installed or replaced.

nlohmann/json preserves its copyright/license in native-sdk/include/nlohmann/json.hpp
and native-sdk/THIRD_PARTY_NOTICES.md. The original Python SDK, protobuf and pywin32
wheels preserve their metadata and license texts. They are offline preparation
inputs, not a Python interpreter or a prepared environment. Their contents include
the existing private Python hosting support used by the separate target at execution;
no standalone Engine process worker is shipped in the SDK.

Included categories and necessity:
- ARTestDev.exe: Welcome, Generate, Edit, Integrate and optional explicit Test plan UI.
- ARTestDevNative.exe and targets: native IDE metadata/provenance publication without shell.
- Qt/CRT DLLs and qwindows: dependencies needed to launch those applications.
- native-sdk headers, MSBuild props and templates: external C++ compilation/authoring.
- python tools, SDK modules, templates and three pinned wheels: external interpreter
  scaffolding and automatic offline preparation inside Integrate.
- inventories, version declaration, this notice and first-use guide: integrity,
  component identification, license attribution and operation without internal knowledge.

Excluded: CLI/Engine DLLs and executables, interpreter, prepared environments,
compilers, Qt development SDK, tests, results, caches and sample binary outputs.
Historical STAGING-NOTICES.md is retained as provenance of the shared staging
inputs; this notice describes this distribution's current component versions.
