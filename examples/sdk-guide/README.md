# Animation:Master SDK exercises

**Archive notice.** The previous examples ZIP was withdrawn after a reported antivirus detection. Leave it blocked. The [source index](../../docs/downloads/index.md#browse-the-source-examples) and [Panel walkthrough](../../docs/guide/formats.md#walk-through-one-model) are available for inspection in the browser.

Start with the Python inspector or the two standalone C++ tests. Both paths work without Animation:Master. The optional **Project Probe** wizard uses the Windows x64 A:M 19.5 SDK and reads the current project's frame rate.

Run the commands below from `examples/sdk-guide`. They use synthetic test data in the source files. The examples include no SDK libraries, project assets or prebuilt plug-ins.

## Inspect A:M text files

Use Python 3.11 or later. The inspector and tests need only the standard library. Replace the example paths with files on your machine.

```bat
python -B -m unittest -v test_inspect
python -B am_inspect.py "C:\Models\example.mdl" "C:\Projects\scene.prj"
python -B am_inspect.py --json "C:\Projects\scene.prj"
```

The inspector reads each file into memory. It never changes the input, follows linked paths or starts A:M. Its JSON includes names and paths found in the input. Review that output before sharing it.

| File | Expected root | Useful checks |
|---|---|---|
| Model, `.mdl` | `MODELFILE` | Compare mesh splines, candidate control point IDs, patch rows, groups and segments. |
| Action, `.act` | `ACTIONFILE` | Separate channel curves and key rows from mesh splines. |
| Choreography, `.cho` | `CHORFILE` | Inspect shortcut cache paths and linked labels. |
| Project, `.prj` | `PROJECT` | Check embedded models and Actions with separate ID scopes for each model. |
| Material, `.mat` | `MATERIALFILE` | Review block counts and any recorded file-information offsets. |

The exit status is **0** for no observations in these checks, **1** for observations to review and **2** for a read error or unsupported input. With several files the highest status wins. The report lists up to 25 observations per file.

The scanner recognizes line-oriented text, including tag lines with trailing values. It checks `FileInfoPos` against the original bytes, so changing line endings can invalidate that offset. It recognizes position and reference rows with two dot placeholders or six numeric bias values. Other layouts stay opaque and may leave unresolved references in the report. `record_bytes_match` checks that collecting the physical records preserved every byte. It cannot establish that A:M will reopen or render the file correctly. Binary HAMR, wide-character input, external reference resolution and file writing are outside this exercise.

For a controlled comparison, save a copy in A:M. Move one control point, save again under a different filename and compare both reports. Counts can stay identical even when the coordinates change. Inspect the changed lines and reopen both versions in A:M.

## Test the C++ examples without A:M

In an x64 Developer Command Prompt for Visual Studio 2022, compile each test as a separate executable.

```bat
cl /nologo /std:c++17 /EHsc /W4 shader_math.cpp && shader_math.exe
cl /nologo /std:c++20 /EHsc /W4 ProjectProbe\test_callbacks.cpp && test_callbacks.exe
```

On a system with GCC, use these equivalent commands.

```sh
c++ -std=c++17 -Wall -Wextra -pedantic shader_math.cpp -o shader_math && ./shader_math
c++ -std=c++20 -Wall -Wextra -pedantic ProjectProbe/test_callbacks.cpp -o test_callbacks && ./test_callbacks
```

- **Shader arithmetic** checks 12 cases covering a lighting threshold, an attribute blend and a known percentage conversion. A surface at 78% transparency has opacity 0.22 on a zero-to-one scale. Confirm field units before applying this conversion. This test covers the equations only. See [Rendering plug-ins](../../docs/guide/shaders.md) for host callbacks.
- **Callback logic** substitutes a small set of types for the host, then compiles the real wizard callbacks. It checks the menu target, rejected indices, missing project, project loading, network rendering and the dialog values. Leave assertions enabled. Keep `test_callbacks.cpp` out of the Windows plug-in project. It cannot check the binary interface or the A:M loader.

## Build Project Probe for Windows x64

Use Visual Studio 2022 Desktop C++, MSVC v143, MFC for x64 and a Windows SDK. Extract a complete A:M 19.5 SDK matching the host. The path passed to `verify.cmd` must contain `Include\SDK\Entry.h`, `Include\3rdParty\Imath` and `Lib\PC`. A directory containing only the top-level headers is incomplete.

In an x64 Developer Command Prompt run the following commands. Replace the example SDK path with the directory you extracted.

```bat
cd ProjectProbe
verify.cmd "C:\SDK\V19_5"
dumpbin /headers Release\ProjectProbe_64.hxt
dumpbin /dependents Release\ProjectProbe_64.hxt
```

The script builds the Release x64 configuration and records the export table in `Release\exports.txt`. It checks for `HxtLoadCommandEntry`, `HxtOnAddCommandMenu` and `HxtOnCommand`. It performs no installation. Before trying the module, confirm the x64 machine type and that the target installation can load all listed dependencies. Keep the debug runtime and release libraries separate.

## Check the command in A:M

1. Close A:M. Place `Release\ProjectProbe_64.hxt` beside the other HXT modules in a matching 19.5 x64 test installation. Keep any backup outside that folder.
2. Restart A:M and open a disposable project. Right-click the **project node** in the Project Workspace. Look under **Wizards** for **Project Probe...**. Other object types are outside the command's scope.
3. Confirm that the dialog reports the project's FPS and **135000 SDK ticks per second**. Dismiss the dialog with **OK**. The command should leave the project unmodified. In a second project with a different frame rate, only the FPS should change.
4. During network rendering or project loading, the command should be unavailable. A missing menu on a model or group is expected.
5. To uninstall, close A:M and remove the test module.

The portable tests do not establish that the binary will load or show a menu. Windows compilation and live host behavior remain to be checked. The [plug-in guide](../../docs/guide/plugins.md) explains the three callbacks, how to distinguish a model from its cache, and what to verify before adding import, export or editing features.
