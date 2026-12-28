# Using Animation:Master assets in OT3D

OT3D lets you place an A:M model beside drawings in the Xsheet, animate its controls and render it through the FX Schematic. Its native reader works independently of A:M and the Hash SDK. Keep the original model, rig and materials in A:M. Save shot edits in an OT3D scene.

This guide covers [OT3D revision de044e7](https://github.com/OpenAnimationLibrary/ot3d/commit/de044e76a3e62431efb57aaff623126ba1208f7f), an experimental build. Check the [release notes](https://github.com/OpenAnimationLibrary/ot3d/releases) for the version you run. Work on copies, especially if you also use an older OT3D or OpenToonz build. [Project status](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/README.md#L3-L14) · [Native level design](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_MODEL_LEVEL.md#L240-L265) · [Scene compatibility](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_MODEL_LEVEL.md#L352-L354)

## Choose the right command

Stop playback, return to the top-level scene Xsheet and choose the frame and column where the asset should appear. Set the scene frame rate before importing animation. The paths below follow the [default room menus](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/stuff/profiles/layouts/rooms/Default/menubar_template.xml#L2-L31). Customized menus can differ.

| A:M resource | OT3D command | Result and limits |
|---|---|---|
| Text `.mdl` model | **Level → Load Level…** or drop the model into the Xsheet | A native A:M level with one exposure ID. Hold cell 1 across the shot. [Default Level menu](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/stuff/profiles/layouts/rooms/Default/menubar_template.xml#L106-L118) · [Loading](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_MODEL_LEVEL.md#L9-L29) |
| Text `.act` muscle Action | Right-click an exposed model cell → **Action → Load Action…** | One compact muscle-position Action for this column. The clicked row becomes time zero. [Action binding](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/toonz/amactionmenu.cpp#L183-L225) · [Supported channels](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/am/amaction.cpp#L266-L292) |
| Text `.cho` choreography | **File → Import → Import A:M Choreography…** | A static layout with a column per model shortcut. Repeated instances share a level. The importer takes the first key of each transform channel and skips cameras, lights, Actions and constraints. [Layout scope](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_CHOREOGRAPHY.md#L8-L36) |
| Text `.prj` project with embedded models | **File → Import → Animation:Master Project…** | Extracts embedded models and Actions and tries to bind compatible bone animation. It skips choreographies. [Menu labels](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/toonz/mainwindow.cpp#L2275-L2278) · [Project import](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/toonz/iocommand.cpp#L3949-L4051) |
| Tagged `.mat` material | FX Schematic → **3D → A:M Material** | A linked surface assignment on a native A:M model. Use a single constant attribute. Procedural plug-in trees, layers and animated attribute structures are rejected. [FX category](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/stuff/profiles/layouts/fxs/fxs.lst#L196-L212) · [Reader](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/am/ammaterial.cpp#L77-L115) |

**Choose the animation route deliberately.** An extracted `.act` can contain bone channels that the standalone **Load Action** command cannot read. For those channels, use the embedded project route below, or key the bones directly in OT3D.

## First shot with a rigged model

Use [SculptPad.mdl](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/samples/SculptPad.mdl), a public model with 25 welded positions, 16 patches, a surface group named **Pad** and a rigid bone named **Upper edge**. Download the raw file from GitHub. The [source assignments](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/samples/SculptPad.mdl#L96-L114) identify which points follow the bone.

1. Start a 24 fps scene. Load the model at frame 1 and extend its exposure through frame 25. If the Xsheet stays empty, find the level in **Scene Cast** and choose **Expose**. Auto Expose can be off.
2. Expose the same level in a second column. Move that column sideways with the **Animate Tool** so you can use it as a reference. The **3D Rotation** button rotates the entire model. Each column has its own placement.
3. Select the first column’s exposed cell at frame 1. Turn Preview off. In the Animate Tool options, click **A:M Bones**, or right-click in the Viewer and choose **A:M Bones Tool**.
4. Pick **Upper edge** at its pivot or tip. Right-click in the Viewer and choose **Set Bone Key at Rest Pose**. At frame 13, drag the blue local Z ring in **Rotate** mode. Shift snaps to 15-degree increments. **Move** edits translation along a selected local axis. Esc cancels a drag.
5. Scrub frames 1–25. The top rows should turn, then hold their pose after frame 13. The second column should retain its original pose. Save the scene, reopen it and compare the same three frames.

[Model placement](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_MODEL_LEVEL.md#L31-L42) · [Tool options](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/tnztools/tooloptions.cpp#L500-L542) · [Bone workflow](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_MODEL_LEVEL.md#L118-L142) · [Bone key commands](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/tnztools/ambonestool.cpp#L774-L790)

## Decide where to make a shape change

| Intent | Tool and storage | Effect on a second column |
|---|---|---|
| Correct the underlying shape | **Control Point Editor** with no muscle Action attached. Base edits live on the scene’s model level. | All instances of the level share the change. |
| Animate a point before rigging | Attach a muscle Action and edit with **Control Point Editor** or **Selection Tool**. The offsets are relative to the edited base shape. | Only the column with that Action changes. |
| Repair a silhouette after posing | **A:M Sculpt Tool** creates a scene-local Sculpt Action on the column. | The other column keeps its own pose and corrections. |

In the ordinary model evaluation path, OT3D samples the muscle Action, applies native bone animation, applies Plastic and then evaluates sculpt corrections before rebuilding the surface. The Control Point Editor shows the pre-rig shape. Use Preview and a rendered frame to inspect the result with downstream effects. [Evaluation order](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/toonzlib/txshamlevel.cpp#L654-L729) · [Sculpting and FX](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_MODEL_LEVEL.md#L221-L238)

### Edit a shared junction

With Preview off, drag a point to move its attached positions together. Shift-click toggles points. Dragging from empty space box-selects them. On an instance without a muscle Action, select one point and drag the amber incoming handle or the purple outgoing handle. Hold Shift to adjust length along the current direction. At an intersection, Alt-click the selected point or use **Next Attached A:M Spline** to change which spline receives the bias edit.

The **Selection Tool** can save and recall point sets with **Create Point Group…** and **Select Point Group**. These are scene selection sets. Material targets come from surface groups in the source model. [Control Point Editor](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_MODEL_LEVEL.md#L44-L67) · [Selection groups](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_POINT_SELECTION.md#L7-L33)

### Create a reusable muscle Action

1. On the second column at frame 1, right-click the model cell and choose **Action → Create Action…**. Pick a new `.act` path. Choose an unanimated control point, then use the Viewer’s **Set A:M Position Key**.
2. At frame 25, move that point. Inspect frame 13 for the halfway position. At 24 fps the interval from frame 1 to frame 25 is one second. Position keys interpolate linearly. The last value holds while the model stays exposed.
3. Right-click the cell and choose **Action → Show Control Point in Function Editor…** to inspect a keyed ID. **Set Start to This Frame** moves the Action’s origin. Moving an exposure alone leaves that origin unchanged.
4. Save the scene to retain the working copy. Use **Action → Save Action…** to write the reusable external file. **Reload Action from File…** replaces the attached copy after confirmation. Save any changes you need before reloading.

The reader checks that each animated ID owns its position and that its spline reference matches the first CP of the destination spline. A model with an identical silhouette can still fail this test. Keys use 135,000 ticks per second internally. The exchange subset excludes bone tracks, bias animation, nonzero stride motion and Sculpt Actions. [Key commands](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/tnztools/amcontrolpointeditortool.cpp#L1052-L1085) · [Action menu](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/toonz/amactionmenu.cpp#L330-L410) · [Channel matching](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/am/amaction.cpp#L189-L225) · [Timing and saves](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_MODEL_LEVEL.md#L90-L116)

### Add a correction that fades away

On the first column, choose **A:M Sculpt Tool** from the Viewer menu. Choose **Set Neutral Sculpt Key** at frame 1. At frame 13 use **Grab** on a point along the rotated upper edge. At frame 25 set another neutral key. The silhouette correction should disappear while the keyed rotation remains. One isolated sculpt key holds outside its keyed frame, which is why both neutral keys matter.

Use **Bias** to change tangent magnitudes, **Smooth** to relax connected points and **Restore** to fade a local correction. The brush affects the points highlighted at the start of a stroke. Check **Through** carefully when surfaces overlap. [Brush behavior and storage](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_MODEL_LEVEL.md#L188-L229) · [Sculpt key commands](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/tnztools/amsculpttool.cpp#L508-L531)

## Bring in a project or choreography

**For a rigged project**, embed the models and Actions in A:M. OT3D searches embedded models by name. It first tries an Action window’s model hint and then `DefaultModel`. A named bone must resolve unambiguously. The project reader accepts supported translation channels and synchronized quaternion components. It resamples keys at the scene rate starting on the selected row. Only one supported bone Action binds per model in this revision. An additional Action can be saved separately.

Read the import summary carefully. **Models loaded**, **bone Actions applied** and **Action files saved** are separate counts. If an animated model was found, static columns start hidden to prevent overlap. Look in `+extras/AM-Projects/Import-…` for generated files. A project containing only external references cannot supply embedded models. [Binding and resampling](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/am/amproject.cpp#L42-L141) · [Model matching](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/am/amproject.cpp#L144-L203) · [Generated files and report](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/toonz/iocommand.cpp#L3971-L4051)

**For a layout**, use a text `.cho` containing one choreography. Put any external models beside it or locate them when prompted. Embedded models are extracted under `+extras/AM-Choreography`. Extend the single exposure on each imported column. Undo removes the columns but can leave extracted files. If a shot needs camera motion, lighting or poses, plan to recreate them separately. [Resource resolution](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/toonz/iocommand.cpp#L4060-L4141) · [Layout behavior](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_CHOREOGRAPHY.md#L8-L40)

## Test materials and transparency

Connect the native model column to **Source** on **A:M Material**. Browse to [AM_Specular_Tight.mat](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/stuff/library/materials/AM_Specular_Tight.mat), choose **Pad** under **Group**, connect the result to the Xsheet and enable Preview. Add a light downstream to inspect the highlight. Leave Group empty to target the entire model. With multiple assignments, a later matching material replaces an earlier surface.

**Why did a transparent group become opaque?** The ordinary Viewer shows the level palette. Preview and rendering evaluate the FX chain. In the level palette, alpha 0 is invisible and 255 is opaque. A matching material file supplies its own opacity, even if **Diffuse Color Source** is **Level Palette**. The sample above omits transparency and therefore renders opaque. Try these checks on the same frame.

| Change | Expected result |
|---|---|
| Bypass the material and set palette alpha to 128 | About 50% opacity per surface hit |
| Enable the supplied opaque material and choose Level Palette for RGB | Palette color with full surface opacity |
| Clear the file and enable **Override Specular** | Shine controls change while incoming opacity is preserved |

Use **Inspect** to see the evaluated values. **Supported Attributes Preview** can omit unsupported effects from an otherwise readable material. It cannot convert a procedural tree. Keep the external `.mat` beside your assets when moving the scene. [Assignment and file links](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_MATERIAL_NODE.md#L13-L46) · [Opacity priority](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_MATERIAL_NODE.md#L48-L84) · [FX regression source](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/am/tests/amfx_test.cpp#L877-L924)

## Try a Bone Flocking Constraint

Load [FeatherFan.mdl](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/samples/FeatherFan.mdl), expose it through frame 13 and activate **A:M Bones Tool**. Right-click the Viewer and choose **Bone Flocking Constraint…**. Select **Feather 1** through **Feather 5** and leave **Wing** unchecked. Set **Tip spacing** to 6 model units and both **Alignment** and **Cohesion** to 0%. Key **Enforcement** at 0% on frame 1 and 100% on frame 13. Scrub to check the separation.

At this revision, the constraint adds rotation while keeping each pivot attached and preserving bone length. One group of 2–128 eligible bones can be stored per column. Tip spacing does not guarantee collision avoidance. This is an OT3D scene feature, separate from A:M’s Flock plug-in interface. [Flock exercise and limits](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_MODEL_LEVEL.md#L144-L186) · [Dialog and key controls](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/tnztools/ambonestool.cpp#L181-L231)

## Troubleshooting

| Symptom | Check first |
|---|---|
| Tools are missing or disabled | Stop playback, leave level editing, select an exposed cell in the top Xsheet and turn Preview off. Check that the column is unlocked, visible and has nonzero opacity. The Viewer’s bone shortcut also requires a recognized rig. [Viewer menu conditions](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/toonz/sceneviewercontextmenu.cpp#L76-L98) |
| Geometry loads but the rig is missing | Inspect warnings. The native path uses rigid `NONSKINNEDCPS`. A nonempty `WEIGHTEDCPS` block can cause the rig to be skipped while leaving base geometry visible. [Assignments](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/am/ammodel.cpp#L336-L350) · [Rig fallback](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/am/ammodel.cpp#L586-L606) |
| A model fails to load or a curved edge differs from A:M | The reader needs usable explicit patches. Patch interiors and tangents are approximations. For mixed compact and custom tangent records, use **Save Repaired Copy…** when offered and keep the original. [Surface limits](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_MODEL_LEVEL.md#L312-L328) · [Repair dialog](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/toonz/iocommand.cpp#L1092-L1134) |
| A saved correction disappeared after replacing the model | Scene edits can be suspended when source bytes change. Restore the matching source revision before further edits. Preserve linked files when copying a scene. [Source revisions](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_MODEL_LEVEL.md#L63-L75) |

## Verify a build

The [standalone test targets](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/am/CMakeLists.txt#L1-L67) exercise the C++ reader and deformation library. To reproduce the checks from a checkout of the pinned OT3D revision, use a C++17 compiler and CMake.

```sh
cmake -S toonz/sources/am -B build/otam -DBUILD_AM_TESTS=ON
cmake --build build/otam --config Release
ctest --test-dir build/otam -C Release --output-on-failure
```

Run [am_inspect](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/am/am_inspect.cpp#L5-L24) from the build output with the path to each sample. These counts were observed at the pinned revision. The CP count includes separate spline occurrences at a welded position.

| Model | CP occurrences | Splines | Patches | Preview triangles |
|---|---:|---:|---:|---:|
| SculptPad.mdl | 50 | 10 | 16 | 1,152 |
| FeatherFan.mdl | 68 | 29 | 11 | 792 |

Both samples report warnings about experimental surface fidelity and explicit patch discovery. The 12 standalone tests passed in a local C++17 build. Interactive tool behavior, scene reopening and final image matching require separate checks in the target OT3D application.

---

[Developer guide](../guide/index.md) · [Plug-ins](../guide/plugins.md) · [Modeling](../guide/modeling.md) · [Shaders](../guide/shaders.md) · [File formats](../guide/formats.md) · [Downloads](../downloads/index.md)
