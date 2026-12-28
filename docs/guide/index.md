# Animation:Master developer guide

Start with the object you want to change. For example, moving a wall corner, sharpening one of its edges and animating the entire wall require different edits. Moving the shared position affects every curve through that junction. Bias belongs to one control point on one curve. A placement belongs to an instance in a choreography.

| I want to… | Start here | First result to check |
|---|---|---|
| Install an existing tool | [Windows plug-in downloads](../downloads/index.md) | Use the model report on one open spline. |
| Add a wizard or exchange geometry | [Plug-ins, import and export](plugins.md) | Read the project rate, then compare a posed mesh at two times. |
| Edit a spline, group, bone or Action | [Modeling and animation](modeling.md) | Move one junction once. Change only one spline’s bias. |
| Design a material or write a shader | [Shaders, textures and materials](shaders.md) | Separate a change in diffuse color from a change in lighting or alpha. |
| Read `.mdl`, `.act`, `.cho`, `.mat` or `.prj` | [File formats and inspector](formats.md) | Trace four shared points through the eight records of a one-patch model. |
| Use A:M resources in OpenToonz | [OT3D user guide](../ot3d/index.md) | Pose a rig, apply a muscle Action and compare two columns over 25 frames. |

## First session

1. Download [AM-SDK-Examples.zip](https://github.com/OpenAnimationLibrary/amsdk2027/raw/e0bbdf1accfa76647ed29bb06e6646c4bdea2ab9/docs/downloads/AM-SDK-Examples.zip) or open the [companion examples](https://github.com/OpenAnimationLibrary/amsdk2027/tree/3d8d7c0b0745bf94cc4d421a2a063ec9b23546a8/examples/sdk-guide). Use the Python inspector on the small Panel example in [file formats](formats.md). Change the target of one attachment to a nonexistent ID. The inspector should report a missing reference. Restore it before continuing.
2. Run the standalone callback and shader tests. These exercise menu decisions and rendering arithmetic without opening A:M. For native development, build Project Probe against your own matching SDK. Open two test projects with different frame rates. The displayed FPS should change while the SDK tick rate stays at 135,000 per second.
3. To see the same geometry through the host, inspect a spline in the model cache and compare the result with an instance in a posed frame. Record the space and evaluation time of each position before comparing coordinates.
4. To test interoperability, load a copy in OT3D. Compare the patch outline, the moving point at a chosen frame and the appearance of a material over dark and light backgrounds. Test save and reopen in each application separately.

## Find the right source

The [A:M SDK 12.0 archive](../index.md) was generated on October 27, 2005. It preserves explanations from Hash and community developers. Start with the [classes](../annotated.md), [files](../files.md) or [related pages](../pages.md). Large references have a short index linking to numbered parts. Search for the member name alone if a qualified C++ name gives no result. Try `GetHead`, `GetDCol` or `BuildExportModel`.

The implementation target here is **A:M 19.5 on Windows x64**. The year in the repository name is not a host version. There are three distinct sources of evidence.

| Source | Useful for | What to verify |
|---|---|---|
| [v12 class notes](../classHCP.md) | Intent, ownership warnings and older examples | Some overloads, types and build instructions have changed. |
| [Repository headers](https://github.com/OpenAnimationLibrary/amsdk2027/tree/ee3dd9fb82bf80de8cdd75e00273e2eeab925e33/Include) and [samples](https://github.com/OpenAnimationLibrary/amsdk2027/tree/ee3dd9fb82bf80de8cdd75e00273e2eeab925e33/Plugin) | Factory names, resource layouts, working patterns and call sites | Confirm the actual header, import library, architecture and runtime used to build the module. |
| Full 19.5 SDK and host | Signatures, inline definitions, compiled bindings and behavior | Check a loaded module in the target host. Record the host release letter, build mode, model and operation. |

The full SDK used for the guides matches [this SDK lock](https://github.com/OpenAnimationLibrary/amsdk2027/blob/82914b2ce1319bb6648277d9507a3fed409a2ea3/tools/am-cloud/sdk.lock.json). The SHA-256 of `sdk195.zip` is `0e917a67d9ac386ea3ad512ce97518f764cddc032957682717c862e64c112977`. A reference like `SDK/HCP.h:21` starts in the full distribution’s `Include` folder. Top-level `Include` in this checkout omits the nested `SDK` and `3rdParty` trees.

**Why use one complete SDK?** At the linked repository revision, [`FileMode`](https://github.com/OpenAnimationLibrary/amsdk2027/blob/ee3dd9fb82bf80de8cdd75e00273e2eeab925e33/Include/HashFile.h#L203) uses `uint16_t` and [`ShaderType`](https://github.com/OpenAnimationLibrary/amsdk2027/blob/ee3dd9fb82bf80de8cdd75e00273e2eeab925e33/Include/ShadeDll.h#L37) uses `UINT`. The complete archive uses `uint8_t` in both locations (`HashFile.h:206` and `ShadeDll.h:37`). Even [`MAXSTRING`](https://github.com/OpenAnimationLibrary/amsdk2027/blob/ee3dd9fb82bf80de8cdd75e00273e2eeab925e33/Include/HashFile.h#L107) differs, 256 here and 4096 on x64 in the archive. A source file that compiles with a mixture can still disagree with the binary interface. Keep headers, import libraries, build configuration and host together.

## Navigate the sample plug-ins

First read the exported functions. Follow the constructor into property registration, then find the callback that uses those values. In the factory rows below, the sample also exports `GetDLLVersion()` and returns the family-specific constant.

| Host operation | Example entry | Version constant or context |
|---|---|---|
| Context menu command | [Align](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/HXT/Align/Entry.cpp#L6-L37) · `HxtLoadCommandEntry`, `HxtOnAddCommandMenu`, `HxtOnCommand` | Registers `HOT_MODEL` and rejects cache objects during menu creation. |
| Image codec | [PNG](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/ImageFormats/PNG/Construc.cpp#L9-L18) · `CreateImageIO` | `IMAGEIODLLVERSION` |
| Per-particle behavior | [Swarm](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Flock/Swarm/Construc.cpp#L9-L17) · `CreateFlocking` | `FLOCKDLLVERSION` |
| Blend two attributes | [Sine](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Turb/Sine/Construc.cpp#L9-L17) · `CreateTurbulence` | `TURBULENCEDLLVERSION` |
| Surface attributes | [Brick](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Textures/Brick/Construc.cpp#L9-L18) · `CreateTexture` | `TEXTUREDLLVERSION` |
| Lighting | [Lambert](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Lambert/Construc.cpp#L9-L17) · `CreateShader` | `SHADERDLLVERSION` |
| Volumetric opacity | [Mist](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Volume/Mist/Construc.cpp#L6-L14) · `CreateVolumetric` | `VOLUMETRICDLLVERSION` |
| Image buffers after shading | [Blur](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Post/Blur/Construc.cpp#L9-L17) · `CreatePostPlugin` | `POSTDLLVERSION` |

### Example investigation — Swarm

The [Flock base class](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Include/FlockDLL.h#L11-L19) exposes two calls. [Initialization](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Flock/Swarm/Evaluate.cpp#L23-L63) samples positions until one lies inside the influence shape, records location and zero direction by particle ID, and chooses an Action offset. [Update](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Flock/Swarm/Evaluate.cpp#L65-L134) looks for a neighbor and then a neighbor of that neighbor. The isolated case steers toward the region center. The sample limits the size of the step and adds the supplied `d` before storing the next location.

Compare the comments to the arithmetic. In the neighbor case, assignment to `newaim` replaces an earlier jitter contribution. The code subtracts the aim above the minimum distance and adds it on the other branch. Log a pair of particles on either side of the threshold before reusing this steering rule. Test the isolated case, frame stepping, a direct jump to a later frame and playback after rewind. State, iteration order and random sampling all matter. OT3D’s [Bone Flocking Constraint](../ot3d/index.md) controls a rig through its own implementation.

## Record a finding others can reproduce

Start with an unchanged save and a second save of the same scene. This reveals incidental changes such as window layout. Change only one property in a fresh copy. Record its value in the UI, its SDK getter, the exact text or byte change, and the result after reopening.

| Hypothesis | Minimal comparison | What could fool the test |
|---|---|---|
| A flag marks a peaked CP | Peak the middle of an open, asymmetric three-point curve. Test closing the curve separately. | The final point may have an independent end flag. |
| Six numbers encode bias | Change only incoming alpha, gamma or magnitude, then repeat on the outgoing side. Sample both adjacent segments. | A symmetric curve can hide reversed sides or units. |
| A channel uses frame numbers | Key immediately before and after one second at both 24 and 30 fps. | A final frame index and the number of sampled poses can differ by one. |
| A surface inherits transparency | Compare an unset group, explicit zero and 78 percent, each against the same base. | Color blending, alpha and material overrides act at different stages. |
| A reference survives a round trip | Put two instances of one linked asset into a scene. Move only one and test relinking on a copy. | Editor windows and embedded definitions can inflate the apparent number of scene instances. |

When contributing, distinguish **declared** in a particular header, **observed** in a saved file, **tested** by a named executable, and **verified in the host** with a reproducible version and result. A counterexample is especially useful when refining a file reader.
