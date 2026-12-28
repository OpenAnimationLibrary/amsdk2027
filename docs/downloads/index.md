# Animation:Master plug-in downloads

These are **Windows x64 previews for Animation:Master 19.5** from Open Animation Library. Choose the tool you need below. The ZIP links download the actual packages from a pinned GitHub revision. No Actions account or SDK is required to use them. For an example that leaves the model unchanged, try **Model and Selection Reports** first.

**Use a test project.** These are native modules loaded by A:M. Compatibility with your exact release, menu visibility, undo and save behavior need a host test. [OT3D](../ot3d/index.md) reads A:M resources independently and cannot run these plug-ins.

## Install or remove

1. Download one ZIP, compare its SHA-256 to the [package checksums](SHA256SUMS.txt) and extract it to a separate folder. Open `INSTALL.txt` for the specific requirements. Each ZIP also lists hashes of its contents.
2. Close A:M. Move older copies outside all scanned plug-in folders. For commands copy the chosen `.hxt` files to the active **HXT** folder. Keep helper programs and examples in their extracted folder.
3. For materials, check **Options → Folders** in A:M. Put `.trb` in **Turbulence** and `.atx` in **Textures**. Preserve the module names. Some saved materials depend on these exact plug-ins.
4. Restart A:M. For a wizard right-click the object indicated below and check **Plugins → Wizards**. Import and export commands have their own categories. Try the exercise on a copy and reopen it before relying on the result.
5. To uninstall, close A:M and remove the installed modules. Restore your backups and restart. Retain referenced textures and any originals needed by saved projects.

For example, in PowerShell in the download directory, compare the result of this command to the line for the same filename.

```powershell
Get-FileHash .\ChorPOV-0.5.1-win64.zip -Algorithm SHA256
```

## Modeling and drawing

**Patch Draw Studio** needs its included frontend, Tk and Pillow. The optional dependency installer prompts before using pip. Keep the generated paint PNGs with the project. **FontWiz2** works standalone. The optional launcher is an earlier companion build whose compatibility with this particular wizard revision requires a host test.

| Download ZIP | First use | Source |
|---|---|---|
| [MakeaBone 0.1.0](https://github.com/OpenAnimationLibrary/amsdk2027/raw/3f632bfc7dcad1aaf7dc1282f3ae8cf9178424a4/docs/downloads/packages/MakeaBone-0.1.0-win64.zip) | In a Model window choose MakeaBone. Enter separate start and end points in absolute model centimeters. | [MakeaBone](https://github.com/OpenAnimationLibrary/amsdk2027/tree/09f88e97e6cc382ac24f3ebbae3f45afa8cde4f0/tools/am-cloud/plugins/MakeaBone) |
| [Setbiaser 0.1.1 preview](https://github.com/OpenAnimationLibrary/amsdk2027/raw/3f632bfc7dcad1aaf7dc1282f3ae8cf9178424a4/docs/downloads/packages/Setbiaser-0.1.1-win64.zip) | Select interior control points in a Model window and run Setbiaser. Run it again to bind a new selection. | [Setbiaser](https://github.com/OpenAnimationLibrary/amsdk2027/tree/f458450c6d3bbe535579093e02e82ae2bba85910/tools/am-cloud/plugins/Setbiaser) |
| [GLB Import 0.1.7](https://github.com/OpenAnimationLibrary/amsdk2027/raw/3f632bfc7dcad1aaf7dc1282f3ae8cf9178424a4/docs/downloads/packages/AMGLBImport-0.1.7-win64.zip) | Right-click Objects, a model or one of its groups. Choose Import > GLB as Quad Patches. Start with a simple colored cube. | [AMGLBImport](https://github.com/OpenAnimationLibrary/amsdk2027/tree/86f809e458f0b4429042e4dd77084a2bcbae180e/tools/am-cloud/plugins/AMGLBImport) |
| [FontWiz2 and optional text launcher](https://github.com/OpenAnimationLibrary/amsdk2027/raw/3f632bfc7dcad1aaf7dc1282f3ae8cf9178424a4/docs/downloads/packages/FontWiz2-win64.zip) | Install FontWiz2_64.hxt first. On a model choose FontWiz2 and try a short word with a hole such as O. Check the contours. | [FontWiz2](https://github.com/OpenAnimationLibrary/amsdk2027/tree/e5a4e6a490d67b3e0822cf1fa67aa37ded46e297/tools/am-cloud/plugins/FontWiz2) · [PassTextToFontWiz](https://github.com/OpenAnimationLibrary/amsdk2027/tree/b44c377ac66b3ec72d4130b2bef0908d7d454d11/tools/am-cloud/plugins/PassTextToFontWiz) |
| [Patch Draw Canvas 0.1](https://github.com/OpenAnimationLibrary/amsdk2027/raw/3f632bfc7dcad1aaf7dc1282f3ae8cf9178424a4/docs/downloads/packages/AMPatchDraw-0.1-win64.zip) | On Objects or a model choose A:M Patch Draw v0.1 - Canvas. Draw a ring of eight cells on a 3 by 3 grid. | [AMPatchDraw](https://github.com/OpenAnimationLibrary/amsdk2027/tree/9ade0480bca4814cba4d7f2eb3a7075d28ede7ac/tools/am-cloud/plugins/AMPatchDraw) |
| [Patch Draw Studio 0.2](https://github.com/OpenAnimationLibrary/amsdk2027/raw/3f632bfc7dcad1aaf7dc1282f3ae8cf9178424a4/docs/downloads/packages/AMPatchDrawStudio-0.2-win64.zip) | Keep the extracted Studio folder together. Requires 64-bit Python 3.12 with Tk and Pillow. Send drafts and paint to a named model. | [AMPatchDrawStudio](https://github.com/OpenAnimationLibrary/amsdk2027/tree/da42ca9b8a93cbe1c18729fbc6369d585428faa6/tools/am-cloud/plugins/AMPatchDrawStudio) |

## Export, scripting and online generation

**Before using Astra Modeler**, read its source README. This version expects a plaintext `api_key.txt` beside `master.exe`, sends prompts and applicable images to OpenAI and can write sensitive local logs. Use only if that location can be kept private to your Windows account and the costs and data handling are acceptable. No credentials are included. **Script Builder** can run Python with your user permissions. Only open scripts you trust. Its JSON path works offline without Python.

| Download ZIP | First use | Source |
|---|---|---|
| [ChorPOV 0.5.1](https://github.com/OpenAnimationLibrary/amsdk2027/raw/3f632bfc7dcad1aaf7dc1282f3ae8cf9178424a4/docs/downloads/packages/ChorPOV-0.5.1-win64.zip) | Right-click a choreography and choose Export > POV-Ray Scene. Wizards > Render with POV-Ray additionally requires an installed pvengine64.exe. | [ChorPOV](https://github.com/OpenAnimationLibrary/amsdk2027/tree/82914b2ce1319bb6648277d9507a3fed409a2ea3/tools/am-cloud/plugins/ChorPOV) |
| [Script Builder v1](https://github.com/OpenAnimationLibrary/amsdk2027/raw/3f632bfc7dcad1aaf7dc1282f3ae8cf9178424a4/docs/downloads/packages/AMScriptBuilder-v1-win64.zip) | From Objects or a model choose A:M Script Builder v1 - New Model. Try examples/three_point_spline.json without Python. | [AMScriptBuilder](https://github.com/OpenAnimationLibrary/amsdk2027/tree/2aef54165a47a05f25f83e4a9e4a10a1e1716878/tools/am-cloud/plugins/AMScriptBuilder) |
| [Astra Modeler 0.3.0](https://github.com/OpenAnimationLibrary/amsdk2027/raw/3f632bfc7dcad1aaf7dc1282f3ae8cf9178424a4/docs/downloads/packages/AMAstraModeler-0.3.0-win64.zip) | Optional online model creation. Requires your own OpenAI API access. Requests can incur charges and send prompts and images to the API. | [AMAstraModeler](https://github.com/OpenAnimationLibrary/amsdk2027/tree/768625b4a5241dce5e9698f5bacc070cd73aa69a/tools/am-cloud/plugins/AMAstraModeler) |

## Materials and procedural patterns

Each ZIP contains a turbulence combiner and a texture. Start with contrasting child colors on a single patch. Compare preview and final render, then save, reopen and scrub to a keyed frame. Source links are provided only where a matching public revision is available.

| Download ZIP | First use | Files |
|---|---|---|
| [Sugar Glass](https://github.com/OpenAnimationLibrary/amsdk2027/raw/3f632bfc7dcad1aaf7dc1282f3ae8cf9178424a4/docs/downloads/packages/AMSugarGlass-win64.zip) | Blend amber and pale colors with Sugar Glass Fracture. Key Crack Phase from 0 to 4 over 48 frames. Test Sugar Glass Surface separately. | `AMSugarGlass_64.atx` · `AMSugarGlass_64.trb` |
| [Generative Tree](https://github.com/OpenAnimationLibrary/amsdk2027/raw/3f632bfc7dcad1aaf7dc1282f3ae8cf9178424a4/docs/downloads/packages/AMGenerativeTree-win64.zip) | Use Generative Tree Mask on a patch. Key Growth Phase from 0 to 1. Set the first child to the background and the second to the tree. | `AMGenerativeTreeColor_64.atx` · `AMGenerativeTree_64.trb` |
| [Procedural Pattern Mask 0.3.0](https://github.com/OpenAnimationLibrary/amsdk2027/raw/3f632bfc7dcad1aaf7dc1282f3ae8cf9178424a4/docs/downloads/packages/AMProceduralPatternMask-0.3.0-win64.zip) | Install the two AMPolkaDots modules. Check the Polka Dot Mask with two contrasting attributes and switch Pattern Type from dots to stripes. | `AMPolkaDots_64.atx` · `AMPolkaDots_64.trb` |

## Reports and diagnostics

Use a fresh project. Note the A:M release letter, the menu context and whether an object was selected. Build Smoke writes a diagnostic log to the Windows temporary directory.

| Download ZIP | First use | Source |
|---|---|---|
| [Model and Selection Reports v1](https://github.com/OpenAnimationLibrary/amsdk2027/raw/3f632bfc7dcad1aaf7dc1282f3ae8cf9178424a4/docs/downloads/packages/AMReports-v1-win64.zip) | Use A:M Model Report on a Project Workspace model. Select points or a group for A:M Selection Report. Both commands are read-only. | [AMModelReport](https://github.com/OpenAnimationLibrary/amsdk2027/tree/afb599067a36713b9e86bfbfb8869468b84c7a8a/tools/am-cloud/plugins/AMModelReport) · [AMSelectionReport](https://github.com/OpenAnimationLibrary/amsdk2027/tree/afb599067a36713b9e86bfbfb8869468b84c7a8a/tools/am-cloud/plugins/AMSelectionReport) |
| [Message Test A and B](https://github.com/OpenAnimationLibrary/amsdk2027/raw/3f632bfc7dcad1aaf7dc1282f3ae8cf9178424a4/docs/downloads/packages/AMMessageTest-win64.zip) | Install both HXTs together. On a model run Message Test A -> B, acknowledge the receiver and check that the sender resumes. | [AMMessageA](https://github.com/OpenAnimationLibrary/amsdk2027/tree/81e1404f76804b2ce2be46f94001dacba59b5d8d/tools/am-cloud/plugins/AMMessageA) · [AMMessageB](https://github.com/OpenAnimationLibrary/amsdk2027/tree/81e1404f76804b2ce2be46f94001dacba59b5d8d/tools/am-cloud/plugins/AMMessageB) |
| [Build Smoke v2](https://github.com/OpenAnimationLibrary/amsdk2027/raw/3f632bfc7dcad1aaf7dc1282f3ae8cf9178424a4/docs/downloads/packages/AMBuildSmoke-v2-win64.zip) | Try A:M Cloud Build Test v2 on a model, group or control point. Records command discovery and context in a local diagnostic log. | [AMBuildSmoke](https://github.com/OpenAnimationLibrary/amsdk2027/tree/378fb806d29b6bf45343578453575ac4f42e50fa/tools/am-cloud/plugins/AMBuildSmoke) |

## Browse the source examples

**Download withdrawn.** Chrome reported “Virus Detected” for `AM-SDK-Examples.zip`. The cause remains unconfirmed. Leave the archive blocked. If you have a matching antivirus alert, record the detection name and affected filename without sharing personal paths.

These pages can be read in the browser. The model walkthrough includes its input and expected results.

| Exercise | What to inspect |
|---|---|
| [Panel model](../guide/formats.md#walk-through-one-model) | Trace four positions, four references and one patch, including the forward reference on line 13. |
| [Python inspector](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/examples/sdk-guide/am_inspect.py) · [Tests](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/examples/sdk-guide/test_inspect.py) | See how the reader preserves source bytes and distinguishes mesh splines from animation curves. |
| [Project Probe](https://github.com/OpenAnimationLibrary/amsdk2027/tree/main/examples/sdk-guide/ProjectProbe) | Follow the wizard callbacks and compare them with the simulated host. |
| [Shader arithmetic](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/examples/sdk-guide/shader_math.cpp) | Inspect the light threshold, blend and transparency checks. |
| [Make Group](https://github.com/OpenAnimationLibrary/amsdk2027/tree/8cb02b24b5b7154475e071a28afa984cb44dc8ea/tools/am-cloud/plugins/MakeGroup) | Compare the cube geometry test with the model-editing command. |

## Source and verification

[Make Group](https://github.com/OpenAnimationLibrary/amsdk2027/tree/8cb02b24b5b7154475e071a28afa984cb44dc8ea/tools/am-cloud/plugins/MakeGroup) is available as source. Its [Windows build](https://github.com/OpenAnimationLibrary/amsdk2027/actions/runs/40512096088) succeeded, but the artifact is no longer available. [Project Probe](https://github.com/OpenAnimationLibrary/amsdk2027/tree/3d8d7c0b0745bf94cc4d421a2a063ec9b23546a8/examples/sdk-guide/ProjectProbe) is a separate teaching example. See [building a plug-in](../guide/plugins.md) and [writing a shader](../guide/shaders.md).

The [package directory](https://github.com/OpenAnimationLibrary/amsdk2027/tree/3f632bfc7dcad1aaf7dc1282f3ae8cf9178424a4/docs/downloads/packages) holds 15 archives containing 15 command modules, three turbulence combiners and three textures. The binaries were preserved byte for byte. The download archives have fresh installation notes and hashes. Build kits, debugging symbols, personal projects and SDK files are excluded.

- All 21 modules were checked for Windows PE32+ x64 and the relevant loader exports. The 14 command modules with build receipts matched their recorded hashes. ChorPOV matched the executable from [its retained workflow build](https://github.com/OpenAnimationLibrary/amsdk2027/actions/runs/49210036242).
- The four Sugar Glass and Procedural Pattern Mask modules matched their original manifests. **Generative Tree** had no original build checksum manifest. The supplied hashes identify this archived pair.
- Checksums help detect a changed file. They do not authenticate the original build or demonstrate A:M compatibility. Report the module name, hash, host version, context, reproduction steps and result if you find an issue. Omit keys, personal paths, sensitive logs and proprietary assets.

---

[Developer guide](../guide/index.md) · [Plug-ins](../guide/plugins.md) · [Modeling](../guide/modeling.md) · [Shaders](../guide/shaders.md) · [File formats](../guide/formats.md) · [OT3D](../ot3d/index.md)
