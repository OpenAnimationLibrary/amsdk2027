# Building Animation:Master plug-ins

Start with a read-only wizard that displays the project's frame rate. Once the host calls it reliably, you can reuse the command structure for a model importer or a frame exporter. Effects that save parameters with the project have a separate lifecycle.

This guide targets **A:M 19.5 on Windows x64**. Header locations such as `SDK/Entry.h:19` point into the 19.5 SDK's `Include` directory. The linked v12 class pages explain concepts and historical behavior. Check your target SDK before adopting a signature or relying on an ownership rule.

## Choose the interface

| Task | Where to look in 19.5 | What to implement |
|---|---|---|
| Wizard, importer or exporter | `SDK/Entry.h:11` | A command index, its target object type, the context-menu entry and a handler. |
| Extra fields on existing objects | `SDK/Entry.h:25`, `SDK/HPropert.h:155` | Register target types and attach properties. Verify the property callback signature before deployment. |
| Persisted effects | `DllPlugi.h:13`, `Texture.h:13`, `ShadeDll.h:19`, `Turbulen.h:6`, `Volume.h:7` | A class with an owner, stable identifier, controls, copying and family-specific evaluation. |
| Image post-processing | `PostPlug.h:12`, `SDK/HBitmap.h:180` | Declare allowed inputs and process buffers at the requested time. The base `Process` simply returns true. |
| Flock behavior | `FlockDLL.h:11` | Initialize each particle's transform and action offset, then update by ID with a transform, vector and frame time. |
| Motion capture | `MCDriver.h:50` | Advertise capabilities, create sensors, stream frames or capture a sequence. Distinguish `FE_TRYAGAIN` from `FE_FAILED`. |

The effect headers expose virtual methods. [Rendering plug-ins](shaders.md) covers their exports and callback signatures. To determine the factory exports, filename suffix and resource conventions, consult a working plug-in for the same family and host version. The three HXT command exports below cover the command interface only.

## Build and check Project Probe

The [Project Probe source](https://github.com/OpenAnimationLibrary/amsdk2027/tree/3d8d7c0b0745bf94cc4d421a2a063ec9b23546a8/examples/sdk-guide/ProjectProbe) lives in `examples/sdk-guide/ProjectProbe/` and is included in [AM-SDK-Examples.zip](https://github.com/OpenAnimationLibrary/amsdk2027/raw/e0bbdf1accfa76647ed29bb06e6646c4bdea2ab9/docs/downloads/AM-SDK-Examples.zip). Its only command displays the active project's FPS and the SDK tick rate. The callback logic has been exercised with test doubles. The Windows build, loader and menu still require a test with A:M.

1. Extract the full 19.5 SDK, preserving the header tree. Find the directory that contains both `Include` and `Lib`. Check for `Include\SDK\Entry.h` and `Include\3rdParty`. A checkout that only has the top-level headers lacks these dependencies.
2. Open an x64 Developer Command Prompt for Visual Studio 2022 with Desktop C++, v143 MFC and the Windows SDK installed.
3. From the repository root, run the following commands. Replace the example SDK path with your own. Continue only if `verify.cmd` succeeds.

```bat
cd examples\sdk-guide\ProjectProbe
verify.cmd "C:\SDK\V19_5"
dumpbin /headers Release\ProjectProbe_64.hxt
dumpbin /dependents Release\ProjectProbe_64.hxt
```

The script passes the SDK path to MSBuild as `AMSdkRoot`, builds Release x64 and checks for the three exported names in `Release\exports.txt`. Confirm that the machine type is x64 and that A:M can find all required DLLs.

With A:M closed, place `ProjectProbe_64.hxt` beside the matching HXT modules and restart. Open a disposable project. Right-click the **project** node in the Project Workspace and look under **Wizards** for **Project Probe...**. At 30 fps, expect the dialog to report 30 fps and 135000 ticks per second. Change the project rate and repeat. Only the FPS should change. The two values come from `HProject::GetFPS()` in `SDK/HProject.h:74` and `Time::TICKSPERSECOND` in `HashTime.h:29`. Remove the test file with A:M closed to uninstall.

**Build settings.** The example uses C++20, dynamic MFC, a multibyte character set, and the include paths `Include` and `Include\3rdParty`. Inspect `StdAfx.h` for include order and compatibility macros. The Release project links `FileIO_64.lib`, `Matrix_64.lib`, `Plugin_64.lib` and `SDK_64.lib` from `Lib\PC` plus Windows libraries. The x64 SDK and Matrix libraries examined carry release `/MD` and debug `/MDd` directives with iterator debug levels 0 and 2 respectively. Match configurations and use a separate debug build. These settings illustrate one project. Other plug-in families may need different dependencies.

## Follow the three HXT calls

`SDK/Entry.h:19` records the prototypes **in comments**. Including the header alone exports nothing. In `ProjectProbe.cpp`, each callback has C linkage and `__declspec(dllexport)`. Its parameters can still contain C++ references and the SDK's `String`, so compiler and binary compatibility matter.

| Callback | Project Probe | Extension to an exporter |
|---|---|---|
| `HxtLoadCommandEntry` | Accept index 0, set `ObjectType&` to `HOT_PROJECT`, return `TRUE`. Reject other indices. | For a frame exporter add a stable index targeting `HOT_CHOR`. |
| `HxtOnAddCommandMenu` | Check the object and index. Set the name, `MC_WIZARD` and `disabled`. | Choose `MC_EXPORT` or `MC_IMPORT`. Defer geometry and file operations until invocation. |
| `HxtOnCommand` | Recheck the target, fetch the active project, check availability, then display the values. | Validate before casting or prompting. A canceled picker should leave the scene and destination untouched. |

The sample creates one `CPluginApp` (`SDK/Misc.h:36`) and uses `AFX_MANAGE_STATE` at menu and command entry. It catches exceptions before they cross the module boundary and suppresses interaction during network rendering and project load (`SDK/Misc.h:22`, `SDK/HProject.h:88`). If you add a second command, extend the index and object checks in all three callbacks. For long operations guard against re-entry and release temporaries on every exit.

For a working example of multi-command routing, read `Plugin/HXT/STL/Entry.cpp` lines 35–112. The STL plug-in registers two commands for `HOT_MODEL`, one for `HOT_OBJECTS`, one for `HOT_ACTION` and one for `HOT_CHOR`. It uses the index to distinguish importing into a model from exporting that same model.

For a model command, compare `HOT_MODEL` with `HOT_MODELSHORTCUT` (`ObjType.h:9`, `ObjType.h:264`). Check `GetObjectType()`, then call `IsCache()` on a validated animation object (`SDK/HHashobj.h:159`, `SDK/HHashobj.h:227`). [The cache](../classHObjectCache.md) is the shared definition. [The working object](../classHObject.md) carries overrides. A command that edits the original should make that scope explicit. For an animated export preserve the instance and evaluation time.

**Property callback discrepancy.** The v12 [dynamic category page](../classHDynamicCategoryProperty.md) illustrates `HxtOnAddProperties` with a `BOOL` result and `HDynamicCategoryProperty*`. The v12 and 19.5 `SDK/Entry.h` comments show `HProperty*` as the return type and `HCategoryProperty*` as the category argument. The 19.5 header uses `uint32_t` for the index (`SDK/Entry.h:25`). The [TimeLog implementation](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/HXT/Timelog/Entry.cpp#L29-L56) registers `HOT_PROJECT` and uses a third combination, `BOOL` with `HCategoryProperty*`. It also implements `HxtOnPropertyMessage`. Confirm the expected return type with the target host before using these exports, especially on x64 where a pointer and a Windows `BOOL` differ in width. A command-only wizard can omit both property exports.

## Export a frame to memory

Choose the receiver according to the data you want.

| Desired geometry | Receiver | 19.5 declaration |
|---|---|---|
| Original model | [HModelCache](../classHModelCache.md) | `SDK/HModel.h:47` |
| Single animated instance at a given time | [HModel](../classHModel.md) | `SDK/HModel.h:152` |
| Whole shot at a given time | [HChor](../classHChor.md) | `SDK/HChor.h:65` |

Each has polygon and patch overloads of `BuildExportModel`. The **static type of the parameter pointer** selects the overload. Passing an `IEPolyModelParms*` through an `IEModelParms*` variable selects the patch path.

For an exercise, add a `HOT_CHOR` handler and include `<memory>`, `SDK/Misc.h` and `SDK/HChor.h` after the project's SDK preamble. Call the following helper only on a validated choreography. It obtains the current frame's mesh, validates vertex references and counts the triangles an exporter would write. An empty mesh yields zero. The helper leaves the result unchanged on failure. Its subdivision and displacement settings are illustrative.

```cpp
bool countFrameTriangles(HChor& shot, long long& result) {
    const Time t = shot.GetTime();
    IEPolyModelParms p(ST_4);
    p.m_ignorevisibility = false;
    p.m_applydisplacement = false;
    p.m_isdisplaypercentbar = false;
    using Mesh = std::unique_ptr<IEPolyModel, decltype(&DeleteIEModel)>;
    Mesh mesh(shot.BuildExportModel(&p, t, nullptr), &DeleteIEModel);
    if (!mesh) return false;

    long long total = 0;
    const int nv = mesh->GetNumVerts();
    const int nf = mesh->GetNumFaces();
    if (nv < 0 || nf < 0) return false;
    for (int i = 0; i < nf; ++i) {
        const IEPoly* face = mesh->m_polyarray[i];
        if (!face) return false;
        const int n = face->IsTri() ? 3 : 4;
        for (int j = 0; j < n; ++j) {
            const int v = face->m_vertexid[j];
            if (v < 0 || v >= nv) return false;
        }
        total += n - 2;
    }
    result = total;
    return true;
}
```

The [STL exporter](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/HXT/STL/Export.cpp#L41-L131) illustrates Action and Choreography exports. For an Action it obtains the default model, calls `EditWithModelCache`, steps time with the project FPS and pairs the edit with `EndEditWithModelCache` on success or error. For a Choreography it passes the current time directly to `BuildExportModel`. With no model map to write, the sample passes `nullptr` for the filename.

`DeleteIEModel` takes an `IEModel*` (`SDK/Misc.h:19`). The example pairs it with the host-created export result. The 19.5 `Plugin_64.lib` contains both the timed choreography overload and the deleter. Check ownership separately for overloads accepting an existing mesh.

Next, export validated triangles with separate normal, UV and attribute indices. Specify a fallback if normal indices are missing. Test handedness and winding with an asymmetric object, then add one transparent group. A two-triangle fan assumes a suitable quad. Choose a policy for concave and degenerate faces.

## Construct a quad for import

Use `MC_IMPORT` on a validated model cache. First test with a fresh model and four finite, coplanar vertices. This construction fragment needs 19.5's `IEModel.h` and the SDK preamble. It stops before changing the scene so you can inspect the face and its orientation.

```cpp
IEPolyModel quad;
quad.SetNumVerts(4);
quad.GetVertex(0) = Vector(0.f, 0.f, 0.f);
quad.GetVertex(1) = Vector(1.f, 0.f, 0.f);
quad.GetVertex(2) = Vector(1.f, 1.f, 0.f);
quad.GetVertex(3) = Vector(0.f, 1.f, 0.f);
quad.SetNumFaces(1);
quad.m_polyarray[0]->SetVerts(0, 1, 2, 3);
quad.BuildNormalList();
```

`SetNumFaces` allocates the face objects (`IEModel.h:830`). Set the size once on a fresh mesh. `BuildNormalList()` gives one normal per vertex (`IEModel.h:814`). Expect four vertices, one face and two triangles according to `GetNumTris()` (`IEModel.h:846`).

The following call illustrates the merge step once you have validated each argument and confirmed ownership in your target host.

```cpp
BOOL ok = cache->MergeIEModel(mesh, name, peakTolerance, addGroup, showProgress);
```

The two declarations at `SDK/HModel.h:51` accept polygon or patch input, a name, a float peak tolerance and two flags. The [STL importer](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/HXT/STL/Import.cpp#L56-L125) allocates its own `IEPolyModel`, checks the merge status and deletes that input on both success and failure. It sets `addGroup` for an existing model and clears it for a new one. This differs from the host-created export result, which uses `DeleteIEModel`.

The STL dialog labels the threshold in **degrees** and peaks points above it (`Plugin/HXT/STL/HXT.rc` lines 133–135). It uses a fallback of 45° and accepts 0° through 360° (`Plugin/HXT/STL/ImportModelDialog.cpp` lines 21–34). These are example settings. The merge declarations leave rollback behavior unspecified. Compare sharp and smooth edges before and after saving and reopening. Change only the tolerance between tests. A polygon merge cannot be assumed to restore an original spline layout, hooks, biases or animation.

## Check three mesh compatibility traps

- **Triangles.** The v12 `IEModel.h` three-argument setter puts the last vertex in slot 3, while `IsTri()` compares slots 0 and 3. In 19.5, `IEModel.h:301` places the first vertex in slot 3. Use the target's representation and validate each index. The setter leaves the separate `m_istriangle` member untouched.
- **Export options.** v12 defaults to `ST_1` and exposes a normals bit. In 19.5, `IEModel.h:983` and `IEModel.h:1025` default to `ST_VARIABLE` with displacement, consistent IDs and ignored visibility enabled. One constructor accepts an unused second `BOOL`. Set export policy explicitly and inspect resulting normals. Both headers report `IEVERSION` 3.
- **Copying.** In 19.5, face assignment copies map-node pointers that the destructor deletes (`IEModel.h:252`, `IEModel.h:275`). Mesh assignment copies selected arrays and vertex indices (`IEModel.h:774`). For an independent result copy the values your writer needs into owned storage.

## Preserve controls and handle edits safely

**Identity.** For a [DLLPlugin](../classDLLPlugin.md) subclass keep `GetClassName()` stable across versions and languages. An example C++ literal is `"OpenAnimationLibrary\\PatchTint"`. Localize the display resource separately. The 19.5 declarations at `DllPlugi.h:47` use `const char*` for this name, `noexcept` for the resource ID methods and C++ `bool` for serialization. Use `override` so signature mismatches fail at compile time.

**Property schema.** [HPropertyInfo](../classHPropertyInfo.md) describes the control and persisted match name. Share metadata where appropriate and allocate separate values for each instance. For a float, call `HFloatPropertyInfo::New` with a display name and stable match name (`SDK/HPropert.h:298`). Set any factor before setting the range and default. Create the value with `HFloatProperty::New(info)`. Enumerate `GetPropertyAt` from index 0 without gaps until `nullptr` (`DllPlugi.h:60`). Return a category once and keep its children inside it. For a user property, `AddUserProperty` creates metadata dynamically (`SDK/HPropert.h:169`).

**Persistence.** `Save` enumerates extra label/value pairs starting at zero and ending with false. Use durable buffers and a unique label such as `OALPreviewMode`. Return false from `ParseArg` for unrecognized labels (`DllPlugi.h:70`). Avoid saving a second copy of automatically persisted properties. Use `Copy` for extra state that must follow cache changes. Test an instance override after changing the original.

**Pointer lifetime.** Treat callback targets as borrowed. For a persistent reference in an owner-backed effect, pass the address of the member pointer to `ReassignPtr`. In 19.5, `DllPlugi.h:83` forwards only if the owner is set, and `OnPtrMessage` uses `LONG_PTR`. Respond to deletion and project close, clear stale references and interpret payloads per event (`PtrMessa.h:4`). A frame change can send `PTM_OFFINTERPOLATE`. Advancing time alone should never create a key.

**Geometry ownership.** The v12 [HModelCache notes](../classHModelCache.md) say `CopyExtrude` returns a new group list to release with `HGroupCP::Delete` (`SDK/HCP.h:109`). `AddToTemporaryGroup` consumes the passed list. Never release a transferred list twice. Closing a spline with `AttachCPs` can delete its tail. Reacquire the resulting points before populating a group. These historical lifetime rules merit a targeted 19.5 test.

**Undo and redraw.** Validate inputs and finish cancelable dialogs before editing. `StoreValue(time, value, storeundo)` can request undo for keyed values (`SDK/HPropert.h:319`). On the rotation overload the third argument controls roll and the fourth controls undo (`SDK/HPropert.h:408`). For operations that do not record steps, `SDK/HHashobj.h:283` documents the expensive `SaveAllToUndo()` method. Use it before such edits, outside loops, and verify undo in the host. For new spline geometry call `Update()` before dependent tangent work (`SDK/HModel.h:58`). Mark actual changes with `SetChanged` (`SDK/HModel.h:74`) and coalesce view refreshes (`SDK/HProject.h:85`). Verify persistence separately by reopening the file.

## Distinguish image codecs and post effects

The [v12 ImageIO interface](../classImageIO.md) registers capabilities through `GetImageIOInfo`. Probe file contents in `CanLoadImage`. Loading goes through `LoadFrame`, with an information-only option and frame −1 for a single image. The write wrapper opens once, calls `WriteFrame` and uses `CloseWrite` to finish.

The registration example in `Plugin/ImageFormats/PNG/Interface.cpp` (lines 22–39) advertises alpha support, single-frame files and a `png` suffix. The 19.5 include tree examined lacks the corresponding `ImageIO.h`. Obtain a matching interface header before trying to build a codec.

For post-processing, the SDK exposes bitmap nodes and buffers in `SDK/HBitmap.h:118`. For a post effect inspect dimensions, channel type, alpha association and gamma. Depth and normal buffers accept a normalization switch (`SDK/HBitmap.h:180`). For raw depth, handle `hash_constants::max_float` as the documented missing-depth value. The ability to hold several buffers alone does not establish a deep EXR sample API.

## Troubleshoot the first failed step

| Symptom | First check |
|---|---|
| Module absent after restart | Machine type, output suffix, missing DLLs, runtime configuration, exact exports and stale duplicate modules. |
| Menu absent on a visible object | Log the index and object type. Try the original Project Workspace node, then its shortcut. Trace the first rejected index. |
| Works until closing a project | Check owner initialization, reference invalidation, transferred lists and the export deleter. Repeat open, execute and close. |
| Export shows the rest pose or hidden geometry | Confirm the receiver, evaluation time and `m_ignorevisibility`. Compare two distinct poses and one hidden item. |
| Values vanish on reopen | Compare stable class ID, match names, enumeration gaps, save flags and custom labels. Change the UI language if available. |
| Undo restores only part of an edit | Separate per-value undo from topology changes. Inspect the object snapshot before the first edit. Verify undo, redo, save, close and reopen on a copy. |

---

[Developer guide](index.md) · [Modeling](modeling.md) · [Shaders](shaders.md) · [File formats](formats.md) · [OT3D](../ot3d/index.md) · [Downloads](../downloads/index.md)
