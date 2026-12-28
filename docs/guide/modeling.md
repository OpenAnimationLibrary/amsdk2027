# Modeling and animating with the A:M SDK

A modeling plug-in often needs three different views of a character. The model cache holds the shared geometry, an Action stores reusable motion, and a choreography applies that motion to an instance. Choose the level of the edit before acquiring control points or recording keys.

The linked class pages describe **A:M SDK 12.0**. Header references such as `SDK/HCP.h:21` give the path and line in the **19.5** SDK relative to `Include`. Older behavioral notes are useful for constructing tests. Verify them on the host version you intend to support. The C++ fragments assume the SDK types are already in scope.

## Which object should the plug-in change?

Suppose two robots share a model. Reshaping a claw changes the **model cache**. Animating a grasp for both robots creates a **reusable Action**. Delaying the grasp on only the second robot changes its **applied Action**. In the Project Workspace, A:M displays many of these relationships as shortcuts. [HObject](../classHObject.md) · `SDK/HObject.h:14`

| Job | Entry point and traversal | Watch for |
|---|---|---|
| Inspect the project | `GetHProject()` → `GetChildObjectCacheContainer()` → `GetChildModelCache()` | Check each result. The v12 [HModelCache](../classHModelCache__00.md) method `GetSiblingModelCache()` is commented out in `SDK/HModel.h:42`. For generic traversal, check object type before casting. |
| Enumerate models in one choreography | `HChor::GetChildModel()` → `HModel::GetNextModelInChor()` | This list has its own ordering. Avoid mixing it with Project Workspace tree traversal. [HChor](../classHChor__02.md) |
| Locate every use of a cache | `cache->GetHeadInstance()`, then `cache->GetNextInstance(previous)` | Open views and Action editors can also hold instances. [HHashObject](../classHHashObject__02.md) · `SDK/HHashobj.h:256` |
| Find reusable Actions | `GetChildActionCacheContainer()` → `GetChildActionCache()` → `GetSiblingActionCache()` | These helpers account for Actions temporarily moved during editing. `SDK/HProject.h:39` · `SDK/HAction.h:72` |

For a new scene instance, v12 shows `HModel *m = cache->NewInstance(chor)` followed by `chor->InsertChildAtTail(m, TRUE)`. It warns that an uninserted instance can disappear on plug-in exit. Both calls exist in 19.5. Confirm the new instance is valid and still needs insertion before linking it once. Save, close and reopen the choreography to prove persistence. [NewInstance](../classHModelCache__06.md) · `SDK/HModel.h:55` · `SDK/HHashobj.h:269`

## Traverse spline order and attachment order separately

A visible junction can contain several control points (CPs). Each CP occupies a place on a spline and carries that spline’s bias. The **stack head** stores their shared position. For a move tool, change each head once. For a bias tool, visit the individual CPs whose curves should change. To inspect an entire stack, start at `GetHead()` and follow `GetNextAttached()`. To follow the curve, use `GetNext()`. [stack head](../classHCP__03.md) · `SDK/HCP.h:21`

The v12 [HCP](../classHCP.md) entries for [GetNext](../classHCP__04.md) and [IsLoop](../classHCP__05.md) disagree about whether a closed spline ends with a null pointer or wraps. This read-only C++ visitor handles both cases and rejects unexpected cycles. Use a visitor that copies values without modifying topology.

```cpp
#include <unordered_set>

template<class Visit>
bool walkModel(HModelCache& model, Visit visit) {
    for (HSpline* s = model.GetHeadSpline(); s; s = s->GetNextSpline()) {
        HCP* first = s->GetHeadCP();
        std::unordered_set<HCP*> seen;
        for (HCP* p = first; p; ) {
            if (!seen.insert(p).second) return false;
            HCP* head = p->GetHead();
            if (!head) return false;
            visit(p, head);  // one call per spline CP
            if (p->IsLoop()) break;
            p = p->GetNext();
            if (p == first) break;
        }
    }
    return true;
}
```

On two three-CP splines welded at their middles, expect six visits and five distinct position heads. Record the pair `(p->GetID(), head->GetID())` per visit. Preserve spline order separately. Recheck IDs after rebuilding topology or reloading, since these declarations give no lifetime guarantee across edits. `SDK/HPatch.h:9` · `SDK/HCP.h:64`

## Build geometry without keeping stale handles

1. Create a spline with `HModelCache::CreateSpline()` and append at least two CPs with `CreateCPAtTail()`. Alternatively, `StartSpline(&a, &b)` creates the initial pair. On a newly built model, call `Update()` before relying on tangents or extruding. `SDK/HModel.h:55` · `SDK/HModel.h:76`
2. Choose the intended topology. `MakeLooped(TRUE)` adds a closing segment. `JoinSpline(cp1, cp2)` joins two splines at endpoints. `AttachCPs(cp1, cp2)` normally stacks CPs. **Its v12 return value reports loop creation**, so a false result can indicate a valid stack. Closing one spline through attachment can reverse the spline and delete the tail. Discard old references and rebuild selections afterward. [HSpline](../classHSpline__02.md) · [AttachCPs warning](../classHModelCache__03.md)
3. Treat a hook as a connection along a segment. Keep the base, hooked CP, direction and parameter `HHookCP::GetS()` together. Check `IsHookBase()`, `IsHook()`, `IsEndHook()` and per-corner patch flags. The 19.5 header at `SDK/HModel.h:81` declares `AttachHook(HCP*, HCP*, float s)` without a clear endpoint ordering or range contract. Reproduce an asymmetric hand-made hook before automating insertion. `SDK/HCP.h:68` · [patch traversal caveat](../classHPatch__04.md)
4. Run `FindPatches()` and inspect `GetPatchCount()` and `GetPatch(i)`. The v12 notes describe automatic three- and four-corner recognition. Five-point patches have explicit `Make5PointPatch`, `GetHeadPatch5` and `GetNextPatch5` paths. Check for overlapping results before combining lists. Mark actual edits with `SetChanged()` and refresh views as needed. [patch discovery](../classHSpline__01.md) · `SDK/HModel.h:92` · `SDK/HPatch.h:89` · `SDK/HProject.h:83`

## Diagnose bulging walls and inverted normals

For a straight wall, use `SetPeaked()` on the corners of the relevant splines. At a shared junction the roof curve can remain smooth. For a curved edge, use `SetSmooth()` and examine both incoming and outgoing **gamma** (in the neighboring CP plane), **alpha** (out of that plane at a junction) and **magnitude** (the scale of the calculated tangent). The v12 notes use degrees and a default magnitude of 1.0, with a UI magnitude of 150 corresponding to 1.5. Preserve the peaked flag separately. [bias notes](../classHCP__02.md) · `SDK/HCP.h:51`

The documentation labels its old default tangent formula obsolete since v8. It also warns that `ComputeInBias()` and `ComputeOutBias()` can fail at open ends. Compare the actual tangent vectors before and after editing the **neighboring** CPs. For a straight edge, measure the maximum distance of sampled points from the chord. A test of the endpoints alone will miss the bulge. [endpoint warning](../classHCP__03.md)

An ordinary four-corner patch has eight boundary tangents. `GetPatchPoints()` needs space for **12 vectors for four corners, 15 for five**. The v12 notes describe a subdivision heuristic without four independent interior twist vectors. A naive conversion to a 4 × 4 Bézier grid can change the surface. At intersections, a patch corner’s `GetIT1()` and `GetOT1()` can come from different splines. The v12 [HPatch](../classHPatch__02.md) entries for `GetCP1()` and `GetOT1()` give opposite cross-product orders. Compare winding against `GetPointNormalOnPatch(s, t, normal)` at a nondegenerate interior sample and check `IsFlipV1()` through `IsFlipV4()` before changing normals. `SDK/HPatch.h:50`

## Groups, ownership and skin weights

- A named `HGroup` exposes attributes, pivot matrix and membership. Iterate `GetGroupCP()` → `GetNext()`, reading `GetCP()` from each node. A temporary selection can disappear on deselection. Use `SetTempGroup(FALSE)` and a unique name to retain it. [HGroup](../classHGroup__02.md) · `SDK/HCP.h:109`
- For extrusion, `CopyExtrude(TRUE, source, &result)` creates connecting splines and initially coincident points. Move the new heads. The v12 notes assign cleanup of the returned list to the caller via `result->Delete()`. Passing it to `AddToTemporaryGroup()` transfers cleanup to the host. Avoid a second deletion. [CopyExtrude](../classHModelCache__04.md) · [AddToTemporaryGroup](../classHModelCache__03.md) · `SDK/HModel.h:95` · `SDK/HModel.h:104`
- Create a bone with `AddSegment(parent, after, name, color)` using a mutable `String` for the name. Set the rest pivot and end through `HBoneCache` properties. The spelling is **`HSegmentCache::AquireCP`**. Check primary ownership with `HCP::GetSegmentCache()`. `SDK/HModel.h:97` · `SDK/HBone.h:35` · `SDK/HSegment.h:19`
- Read `GetCPWeightHead()` only on stack heads. In 19.5, follow `HCPWeight::GetNext()` and record the segment and weight together. Before writing, inspect a known two-bone blend to establish units and handling of any implicit primary share. `RemoveCPWeight()` frees its handle. `SDK/HCPWeight.h:7` · `SDK/HCP.h:45`

## Key a bone or a surface without changing the rest model

| Accessor | Meaning in the SDK |
|---|---|
| `HCP::GetModelPosition()` | Raw model position. `HCP::SetPosition(Vector*)` edits this data. |
| `HCP::GetPosition()` | Includes muscle and pose motion, excludes skeletal motion. |
| `HCP::GetWorldPosition()` | Fully transformed. Applying the skeleton again would double the motion. |
| `HCP::GetScreenPosition()` | Camera-facing coordinates. Pixel projection still needs verification. |
| `HCPInstance::GetPosition()` | Animatable translation property used for muscle-style edits. |

`SDK/HCP.h:21` · `SDK/HCP.h:101` · [HCPInstance](../classHCPInstance.md)

The following C++ example takes the name of a bone on the chosen model, such as `"Claw"`, and writes a caller-supplied **local** bone transform into a reusable Action. The local guard closes a successful edit session on every exit, including when the bone lookup fails. A true result means the setter was called. Verify the key by reopening the Action.

```cpp
bool keyBone(HActionCache& action, HModelCache& model,
             const char* name, Time t, const Vector& shift,
             const Vector& scale, const Quaternion& rotation) {
    if (!name || !*name) return false;
    HModel* work = action.EditWithModelCache(&model);
    if (!work) return false;
    struct Finish {
        HActionCache& action;
        HModel* work;
        ~Finish() { action.EndEditWithModelCache(work); }
    } finish{action, work};

    HBone* bone = work->FindBone(name);
    if (!bone) return false;
    bone->SetLocalTSQ(t, shift, scale, rotation);
    return true;
}
```

Choose an unambiguous bone name. To change only translation, evaluate at the target time first and preserve the existing scale and quaternion with `GetLocalTSQ()`. The getter takes no time argument. For choreography sampling, save `GetTime()`, call `SetTime(t)` and `CreateFrame(t)`, and restore and re-evaluate the old time afterward. `SDK/HAction.h:89` · `SDK/HBone.h:76` · `SDK/HChor.h:38`

## Convert frame numbers to SDK time

At 24 fps, `Time(12.0, 24.0)` gives 67,500 ticks. In 19.5, `Time(12)` means twelve seconds and `Time(int64_t{12})` means twelve ticks. Compute each key from the frame index and positive project rate. The declared rate is 135,000 ticks per second. The separate `MAX_SECONDS` expression divides by 13,500, so use `Time::TICKSPERSECOND` for conversions. `HashTime.h:12` · `HashTime.h:83` · `SDK/HProject.h:74`

A 12-sample loop at 24 fps can use samples 0 through 11 and a repeat boundary at frame 12. If a duplicate closure key is needed, keep the repeated boundary out of the exported sample count. When checking a cycle, compare both the pose and the motion immediately before and after the boundary.

## Animate a surface and reuse an Action

For a surface key, enter the same Action editing context. Inspect `GetCPInstance()` first, then use `CreateCPInstance()` when a write is intended. Its position and two bias properties expose `StoreValue(time, vector, storeundo)`. Calibrate position offsets and bias vector component order with one known manual key before generating a sequence. Test a rotated parent and a weighted CP together. These accessors alone do not establish a post-skeleton sculpting stage. [CreateCPInstance](../classHCP__03.md) · `SDK/HPropert.h:449` · `SDK/HPropert.h:752` · `SDK/HPropert.h:889`

Apply a reusable Action with `HModel::ApplyAction(cache)`. Its returned `HAction` exposes crop, choreography range, repeat, hold, ease and blend controls. For a property-driven pose, explore `HRelationContainer::CreateRelation(drivingProperty)` and pair `StartEdit()` with `EndEdit(work)`. For baking, v12’s `CreateUncontrainedActionCache` spelling gives way to `BakeUnconstrainedAction(model, tolerance)` in 19.5. Compare the original and baked transforms at keys **and between keys**. `SDK/HModel.h:134` · `SDK/HAction.h:27` · `SDK/HRelatio.h:12` · [HActionCache](../classHActionCache__03.md) · `SDK/HAction.h:84`

## Where flocking fits

`Flock` derives from `DLLPlugin`. Its two pure virtual callbacks accept particle IDs and transforms. `InitParticlePos` receives a `Time&` Action offset. `UpdateParticlePos` receives a `Vector&` and a floating frame time. `FlockBuf` provides boid storage, a spatial grid, distribution, falloff and nearest-neighbor lookup. The declarations leave the steering equations and frame-time units unspecified. `FlockDLL.h:8` · `FlockBuf.h:11` · `FlockMan.h:8`

**Bone flocking is a design extension.** The inheritance runs from `HBone` to the more specialized `HObject`. A general bone cannot be assumed to be an object. Use a separate mapping from simulation IDs to selected bone paths. Sample all inputs first, advance the flock once, convert targets to each bone’s parent-local frame, then write an Action. Compare forward playback, scrubbing from a reset and reversed bone enumeration. These checks reveal hidden dependence on the previous frame or iteration order. `SDK/HObject.h:14` · `SDK/HConstra.h:6` · `SDK/HBone.h:87`

## Regression checks for a modeling plug-in

Work on disposable copies. Record the host version, project frame rate, active model, active Action and selected control points before each run. Capture the same information after undo and after a save and reload.

| Fixture | Operation | What to check |
|---|---|---|
| Two three-point splines with a shared middle | Move the junction, then change the bias of only one spline | Six CP visits and five distinct heads. Both splines move together. Only the selected spline’s stored bias changes. |
| One open and one closed spline | Walk each spline, close the open one, then walk both again | Traversal terminates. Rebuilt groups reference live CPs. |
| A four-point patch next to a five-point patch | Sample interior points and normals on both sides of the shared edge | Winding is consistent and neither patch is counted twice. |
| A rig with a rotated parent and a two-bone blend | Key one child translation and one surface change | The raw model position remains unchanged. A world-space sample incorporates the parent transform only once. |
| Two instances with the same Action | Offset the second placement, then save and reopen | Only the second instance starts later. The cache still contains the same original keys. |
| A missing bone name | Open an Action, attempt the edit and reopen the editor | No key is created and the edit session closes cleanly. |

---

[Developer guide](index.md) · [Plug-ins](plugins.md) · [Shaders](shaders.md) · [File formats](formats.md) · [OT3D](../ot3d/index.md) · [Downloads](../downloads/index.md)
