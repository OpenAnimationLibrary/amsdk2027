# Reading Animation:Master files

A row of numbers inside `SPLINE` might describe a point in space or a value at a moment in time. The decisive information is **which object owns the spline**. Begin with the root block, keep the path to each record, and resolve references after collecting the definitions in that scope.

This guide combines three kinds of evidence. The SDK describes the host’s objects and methods. A survey of eight text files marked 19.5 shows how particular records were saved. A separate reader, OT3D, implements a subset that can be tested independently. Each answers a different question. The survey covers two models, one Action, one project, two choreographies and two materials. It cannot establish a universal file grammar.

Header locations such as `SDK/HCP.h:21` refer to the full 19.5 SDK under `Include`. Links to repository headers pin a public revision that can have different line numbers or types. The historical class pages cover v12.

## Start with the root and its containers

| Extension | Observed root | First path to inspect | Question to answer |
|---|---|---|---|
| `.mdl` | `MODELFILE` | `OBJECTS / MODEL / MESH` | Which spline occurrences share a position, and which form the surface? |
| `.act` | `ACTIONFILE` | `ACTIONS / ACTION` | Which model, properties and time range does the motion target? |
| `.prj` | `PROJECT` | `OBJECTS`, `ACTIONS`, `CHOREOGRAPHIES`, `WINDOWPLACEMENTS` | Which assets are defined, which appear in shots, and which were open in an editor? |
| `.cho` | `CHORFILE` | `CHOREOGRAPHIES / CHOR` | Which instances refer to which embedded or external definitions? |
| `.mat` | `MATERIALFILE` | `MATERIALS / MATERIAL` | Is the surface a constant attribute, a tree of nodes, or a plug-in-dependent effect? |

Record the original bytes, root, `ProductVersion`, optional `Release`, encoding evidence and line endings. Preserve the letter case, order and multiplicity of children. A dictionary with one value per tag drops repeated splines, materials and keys. The [object type enumeration](https://github.com/OpenAnimationLibrary/amsdk2027/blob/ee3dd9fb82bf80de8cdd75e00273e2eeab925e33/Include/ObjType.h#L295-L341) distinguishes file and object kinds. A numeric SDK identifier alone tells you little about the fields that follow a particular text label.

## Run the read-only inspector

The [Panel walkthrough](#walk-through-one-model) includes the complete input and expected results for reading in the browser. The [inspector source](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/examples/sdk-guide/am_inspect.py) and tests use the Python 3.11 standard library. For a local test in a reviewed checkout, save the example as `Panel.mdl` in the repository root.

```sh
python -B -m unittest discover -s examples/sdk-guide -p "test_inspect.py" -v
python -B examples/sdk-guide/am_inspect.py Panel.mdl
python -B examples/sdk-guide/am_inspect.py --json Panel.mdl
```

The script reads each input into memory and leaves external links unresolved. Its JSON includes source names and paths, so review it before sharing. Exit status **0** means the implemented checks found no observations, **1** means there are observations to review, and **2** means a read error or unsupported input. With several inputs the highest status wins.

The scanner expects one physical record per line, including separate opening and closing tags. It permits a value after an opening tag. A compact line such as `<CPS>11 12</CPS>` contains two tags and falls outside that assumption. NUL-containing binary or wide-character data and unknown roots are rejected. A clean result cannot establish that A:M accepts the file. Preserve the original if you make a separate diagnostic copy with different line breaks.

## Walk through one model

This synthetic text example draws a rectangular panel with four boundary splines. It is a reader exercise. The structure and explicit patch were checked with the Python inspector and the [OT3D model reader](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/am/ammodel.cpp#L451-L540). Opening and saving it in A:M remains a separate test.

```text
<MODELFILE>
ProductVersion=19.5
<OBJECTS>
<MODEL>
Name=Panel
<MESH>
<SPLINE>
262145 0 11 0 0 0 . .
262145 0 12 4 0 0 . .
</SPLINE>
<SPLINE>
262145 1 21 12 . .
262145 1 22 31 . .
</SPLINE>
<SPLINE>
262145 0 31 4 3 0 . .
262145 0 32 0 3 0 . .
</SPLINE>
<SPLINE>
262145 1 41 32 . .
262145 1 42 11 . .
</SPLINE>
<PATCHES>
24 11 12 31 32
</PATCHES>
</MESH>
<GROUPS>
<GROUP>
Name=Face
DiffuseColor=65 46 112
<CPS>
11 12 31 32
</CPS>
</GROUP>
</GROUPS>
</MODEL>
</OBJECTS>
</MODELFILE>
```

1. Read the first row as a word of flags, row kind **0**, CP identifier **11**, position **(0, 0, 0)** and two placeholders. The origin is a valid position.
2. On the next spline, CP **21** has kind **1** and references **12**. It shares the position at (4, 0, 0) while retaining its own place along the other spline. Store both identifiers.
3. CP **22** refers forward to CP **31**. Add a pending reference, finish scanning this model and then resolve it. A reader that requires an earlier definition would incorrectly reject the row.
4. The patch row has a leading value **24** and the ordered IDs **11, 12, 31, 32**. Keep that order for winding. The group lists the same four IDs for membership. A group and a patch have different roles even when their numbers happen to match.
5. Compare the report with the table. Then, in a second copy, change the target on line 13 from **31** to **99**. The inspector should flag an unresolved candidate ID at that row. Restore the original before continuing.

| Inspector result | Expected |
|---|---:|
| `models[0].mesh_splines` | 4 |
| `models[0].cp_ids` | 8 |
| `metrics.position_rows` | 4 |
| `metrics.reference_rows` | 4 |
| `metrics.patch_rows` | 1 |
| `models[0].groups` | 1 |

The example has **eight spline occurrences at four positions**. A useful importer tracks at least three things separately for each CP — its own ID, its spline and sequence index, and its resolved position owner. Key the ID map by model, since another model in a project can also contain CP 11. For a full reader, detect duplicate IDs, missing targets, self-references and longer cycles. The inspector checks candidate IDs and direct references. An attachment cycle whose IDs all exist requires an additional graph check.

### Bias, hooks, patches and bones

- **Bias.** Ordinary position and reference rows in the survey ended with two dots or six numbers. Keep the original tokens and the incoming and outgoing sides separate. Mixed default and explicit tangents also occur in supported workflows. The basic inspector leaves those rows opaque, which can lead to secondary missing-ID reports. The order of C++ getters does not establish the field order in a saved row. [Bias notes](../classHCP__02.md) · `SDK/HCP.h:30`
- **Flags.** In a [published 19.5 paired-save comparison](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/doc/ot3d/AM_SDK_GUIDE.md#L117-L137), ordinary peaked and smooth CPs differed by bit `0x01` and the closing CP also carried `0x04`. Keep other bits intact. Calibrate unfamiliar layouts by changing one point in A:M and comparing saves.
- **Hooks.** Matching the second field alone is unsafe. The [OT3D reader](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/am/ammodel.cpp#L468-L486) distinguishes a five-field hook form by its flag and length and reads a fractional position followed by a target ID. Preserve unfamiliar forms until their host behavior is established. See `SDK/HCP.h:71` and `SDK/HCP.h:84`.
- **Patches.** A repeated first and fourth corner can leave only three distinct IDs. Wider records can include normal indices and trailing fields. Five-point patches have their own representation. Avoid interpreting every trailing integer as another corner. Compare [PatchID and PatchID5](https://github.com/OpenAnimationLibrary/amsdk2027/blob/ee3dd9fb82bf80de8cdd75e00273e2eeab925e33/Include/PatchID.h#L6-L48), [HPatch5](../classHPatch5.md) and `SDK/HPatch.h:89`.
- **Rigging.** Read the entire `CPS` or `NONSKINNEDCPS` block, whether its IDs appear on one line or many. Keep named surface groups separate from nested `SEGMENT` ownership and weighted assignments. A rigid owner list cannot reconstruct the influence weights. [HSegmentCache](../classHSegmentCache.md) · `SDK/HSegment.h:19` · `SDK/HCPWeight.h:7`

For the equivalent host operations, see [Modeling and animating with the SDK](modeling.md).

## Distinguish motion curves from geometry

In one measured project, a search for all `SPLINE` tags returned **1,246** blocks. Of those, **1,140** were under `MESH`, **91** under `CHANNELDRIVER` and **15** under `TRANSLATECHANNELDRIVER`. Counting them all as model splines would add 106 fictitious curves.

In an Action, follow the sequence of enclosing shortcuts and `MatchName` values. For example, a path might be `Bones → Arm → Transform → Translate → X`. Two bones can both have an X channel. Use the complete target path to distinguish them. In a simple three-token channel row, preserve the leading field, time token and value. Retain extra interpolation fields whenever present. [HChannelDriver](../classHChannelDriver.md) and [HChannelCP](../classHChannelCP.md) provide a host-side comparison. See `SDK/HPropDri.h:119` and `SDK/HCP.h:157`.

An observed standalone Action had `Frames=11` and keys from 0 through 11 inclusive. Its 75 channel splines contained 900 key rows, or 12 per curve. Treat `Frames` as a field to compare with the actual time range. Blindly allocating 11 entries would lose the last pose.

For a quaternion rotation driver, group its components by bone and transform path. Preserve each component’s key times and any `ParentToBone` basis information. A quaternion and its negation represent the same orientation, so compare orientation and motion between samples as well as component values. Keep the original keys when a destination requires synchronized resampling. [HQuaternionRotateDriver](../classHQuaternionRotateDriver.md) · `SDK/HPropDri.h:239`

### A compact muscle channel

For the panel above, consider this synthetic fragment inside an Action’s `SPLINECONTAINERSHORTCUT`.

```text
<COMPACTMUSCLECHANNELS>
12 11 0 0 0 0 1:0 0 0 2
</COMPACTMUSCLECHANNELS>
```

In the [compact reader and target checks](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/am/amaction.cpp#L159-L225), **12** identifies the position owner and **11** identifies the first CP on its spline. The remaining tokens form two groups of time and XYZ offset. The first is zero at time 0. The second is (0, 0, 2) at one second. Under this linear sampling rule, the halfway offset is (0, 0, 1). Using the attached occurrence **21** as the position owner would fail the target check. These compact records do not contribute to the Python inspector’s count of channel splines.

### Separate SDK ticks, file time and scene frames

The full 19.5 SDK’s `HashTime.h:29` defines **135,000 ticks per second**. The [public Time declaration](https://github.com/OpenAnimationLibrary/amsdk2027/blob/ee3dd9fb82bf80de8cdd75e00273e2eeab925e33/Include/HashTime.h#L24-L81) also distinguishes the integer-seconds constructor from the 64-bit ticks constructor. In SDK code, use the two-argument frame constructor with a verified positive frame rate.

| Expression or interval | Seconds | SDK ticks |
|---|---:|---:|
| `Time(1)` | 1 | 135,000 |
| `Time(int64_t{1})` | 1 / 135,000 | 1 |
| One frame at 30 fps | 1 / 30 | 4,500 |
| One frame at 24 fps | 1 / 24 | 5,625 |
| `Time(12.0, 24.0)` | 0.5 | 67,500 |

The [OT3D compact Action time reader](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/am/amaction.cpp#L19-L77) interprets text as optional seconds, a frame component in a 30-unit second and an optional tick remainder after the dot. Under that convention, `1:0` is one second, and `0.2250` is 2,250 ticks. The suffix is a count of ticks. It is unsafe to parse the entire token as a decimal number of seconds. This convention describes the cited reader and tested subset. It cannot be inferred for every A:M record from the SDK clock.

Keep the original token, decoded time and destination frame separate. A one-second interval starting at displayed frame 1 lands at frame 25 in a 24 fps scene. Derive each sample time from its absolute index to avoid cumulative rounding. For loops, distinguish a duplicate closure pose from an additional displayed frame.

## Resolve project and choreography links

A project can contain several overlapping views of the same assets. Build three inventories and diagnose disagreements explicitly.

| Evidence | What it establishes | SDK comparison |
|---|---|---|
| Project containers, embedded models and linked labels | Available definitions and unresolved dependencies | [HProject](../classHProject.md) · `SDK/HProject.h:72` |
| `CHOR` and its `MODELSHORTCUT` children | Instances in the shot, their transforms and local Actions | [HChor traversal](../classHChor__02.md) · `SDK/HChor.h:54` |
| `ACTIONWINDOW`, `ModelName` and other window state | Editing context that may help disambiguate an Action target | [HActionCache](../classHActionCache.md) · `SDK/HAction.h:72` |

For example, an Action’s `DefaultModel` could name an unrigged copy while a saved Action window names a rigged copy. Verify the target’s required bone paths and present unresolved choices to the caller. For a shot export, enumerate the actual choreography instances. A window that was open at save time cannot establish shot membership.

For external paths, split a label only at the first equals sign. Preserve quotes, case, separators and trailing target names. Keep three shortcuts to one linked model as one definition and three placements, even if the external file is temporarily unavailable. Store the original path and any proposed relink separately. Require an explicit resolution policy before accessing files referenced by a document. The Python inspector logs `Linked…` fields and shortcut `Cache` paths without opening them.

## Preserve the material graph

Read each `MATERIAL` as an ordered tree. In the survey, one material contained one `ATTRIBUTE` block. Another contained eight `GRADIENT` nodes with nine attribute leaves. Flattening both into a dictionary would erase which child contributes at each point. Distinguish a missing property, an explicit unset value and numeric zero.

Trace the material in three stages. Identify the reusable definition, identify the model or group assignment, and evaluate the surface at a known position. Two equal transparency values in different files do not prove that one file links to the other. For a simple constant transparency percentage, 25% transparency corresponds to 75% opacity. Verify the value’s units and controlling node before applying this conversion.

The [HMaterialNode](../classHMaterialNode.md) hierarchy identifies node types. In 19.5, `SDK/HMaterial.h:34` exposes the class name, `SDK/HMaterial.h:50` the gradient endpoints and threshold, and `SDK/HPropert.h:223` the surface properties and material head. For actual render callbacks see [Rendering plug-ins](shaders.md). For an application with a smaller interchange subset see [Using A:M assets in OT3D](../ot3d/index.md).

## Use the SDK streams safely

**Always pass an explicit load mode for a read probe.** In the full 19.5 SDK, `HashFile.h:206` gives both `HS_ASCII` and `HS_STORE` the value zero. The `FileStream::Open` default at `HashFile.h:523` therefore selects storage. Check the [public mode bits](https://github.com/OpenAnimationLibrary/amsdk2027/blob/ee3dd9fb82bf80de8cdd75e00273e2eeab925e33/Include/HashFile.h#L203-L214) and [open declaration](https://github.com/OpenAnimationLibrary/amsdk2027/blob/ee3dd9fb82bf80de8cdd75e00273e2eeab925e33/Include/HashFile.h#L514-L524) as well. The following fragment operates on a disposable text copy and only checks the selected mode.

```cpp
bool openTextProbe(const String& copyPath) {
    FileStream input;
    if (!input.Open(copyPath, FileMode::HS_LOAD)) return false;
    const bool loading = input.IsLoading();
    input.Close();
    return loading;
}
```

- [Label and header lookups](https://github.com/OpenAnimationLibrary/amsdk2027/blob/ee3dd9fb82bf80de8cdd75e00273e2eeab925e33/Include/HashFile.h#L190-L200) map text to SDK identifiers. [Label.h](https://github.com/OpenAnimationLibrary/amsdk2027/blob/ee3dd9fb82bf80de8cdd75e00273e2eeab925e33/Include/Label.h#L442-L445) includes identifiers for the version and file-information offset.
- [HashStream](../classHashStream.md) exposes line and token parsing, header checks and skipping. [FileStream](../classFileStream.md) and [MemoryStream](../classMemoryStream.md) provide backing stores. A successful open only establishes stream access.
- The [v12 history](../HashFile_8h-source__00.md) ends at 12.00. The [later version notes](https://github.com/OpenAnimationLibrary/amsdk2027/blob/ee3dd9fb82bf80de8cdd75e00273e2eeab925e33/Include/HashFile.h#L53-L72) record binary HAMR support in 13.00, `.hinfo` sidecars in 13.01, channel bias changes in 13.02 and a change in saved hook data in 13.05. Keep any sidecars and record the version. Changing the version string cannot perform these conversions.
- The [binary flags](https://github.com/OpenAnimationLibrary/amsdk2027/blob/ee3dd9fb82bf80de8cdd75e00273e2eeab925e33/Include/HashFile.h#L13-L15) identify useful constants. A binary decoder still needs type lengths, record framing, byte order and version-specific tests. The text inspector does not decode HAMR.

## Prove what a round trip preserves

Keep the original, the application’s own resave and the converter output separate. Start with a no-edit comparison, then change one property at a time.

1. **Byte capture.** Check `record_bytes_match`. The scanner hashes the raw physical records, including their line endings, and compares them with the input. This catches dropped bytes during scanning. It cannot verify a writer.
2. **Offsets.** In all five surveyed documents containing `FileInfoPos`, the value identified the zero-based byte offset of `<FileInfo>`. In a synthetic file starting with `<PROJECT>` and CRLF, that next tag starts at byte 11. With LF alone it starts at byte 10. Compute offsets from the final encoded bytes and preserve unknown data. The [compact Action writer](https://github.com/OpenAnimationLibrary/ot3d/blob/de044e76a3e62431efb57aaff623126ba1208f7f/toonz/sources/am/amaction.cpp#L307-L339) demonstrates this position calculation.
3. **Reference integrity.** Compare resolved model-local IDs, attachment heads, patch winding, group membership, bone parents, links and instance counts. A matching row count can hide a changed target.
4. **Animation and shading.** Sample the start, a midpoint, an exact key and the end. Compare local and world positions, orientation, timing, surface opacity and the same camera view. Include a shared junction, an asymmetric rig and a material with distinct branches.
5. **Host acceptance.** Open the output in the intended A:M build, save a fresh copy, close and reopen it, and compare again. Record warnings and any lost nodes. Report separately which structural, numerical and visual checks passed.

---

[Developer guide](index.md) · [Plug-ins](plugins.md) · [Modeling](modeling.md) · [Shaders](shaders.md) · [OT3D](../ot3d/index.md) · [Downloads](../downloads/index.md)
