# AMGLBImport 0.1.11 native host acceptance — pending

Record the exact HXT SHA-256 from the original receipt, A:M version, Release/Debug
host type, OS, menu context and results. Keep `runtime_tested: false` in the
build-generated receipt; append independent host evidence in a reviewed update.

### Isolate the reported motorcycle crash first

The owner reported that 0.1.9 closed A:M after clicking **Import**, before
any model appeared. The failing operation is unknown. Do not repeat the
0.1.9 test. Use the 0.1.11 Release HXT in a fresh disposable project.
Stop at the first failure. Keep the last lines of the newest
`%TEMP%\AMGLBImport-0.1.11-*.log` if present, the dialog settings and
any error message. A stage marks the start of an operation, so the final
line alone cannot prove the cause. Discard any incomplete test project.

The owner subsequently reported that a tire loaded individually. That
makes density worth testing. It does not identify the fault or establish
a host CP limit. The earlier HXT hash and settings are unconfirmed.

1. Choose `motorcycle_cm.glb`. Check 1 cm/unit, target **7000**, fitting
   enabled, omission and Mirror Z off. Clear **Open the model view when
   finished**. Select **Front_Tire_1**. Expect 270 patches and 540 smooth
   CPs. After completion, open it manually and check the profile and tread.
2. In another disposable project, use **All parts** and the same settings.
   Expect 6,752 patches and 14,108 CP records (9,633 smooth), 1,954 splines
   and 112 groups. Check ten colors and 56 parts. No seam groups or omitted
   triangles are expected. The budget is shared, so the front tire now
   uses 64 patches. Check the wheels, springs, tank, seat, handlebars,
   exhaust, fender stays and cooling fins for distortion and missing caps.
   Run Find Patches and check counts, smooth and peaked CPs, save/reopen,
   render and Mirror Z. Test automatic opening after manual opening succeeds.
3. Check an open straight tube with 32 evenly spaced samples per ring,
   axis-aligned and no caps. At 7,000 with fitting on and omission off,
   expect four side patches and two four-CP smooth rim splines. The four
   lengthwise splines should stay straight. Verify neither opening fills
   when A:M discovers patches. Inspect a bent and a capped example too.
4. Enter target 0 and update the motorcycle preview. Fitting must switch
   off. Expect 48,370 patches and 105,552 spline CPs. Click Import only to
   check the high-density warning. Choose **No** (default). Confirm no model
   was created. Do not run a full-density host import for this check.

### Motorcycle and scale check

Use the original motorcycle with default fitting. Expect dimensions of
about 82 × 125 × 209.9 cm. Change scale to 2 and back. Dimensions should
follow immediately and counts should stay fixed. A copy without the `_cm`
suffix should start at 100 and accept a manual override of 1. Check blank,
zero and excessive scales disable Import. Cancel without edits.

### Sparse attribute check

Compare an interleaved GLB with sparse position, normal or UV replacements
against a copy with the same values baked into the vertex buffer. Use identical
import settings. Check the preview bounds, resulting CP positions and patch
counts. Inspect shared edges for unintended splits, then save and reopen.

### Routing regression

- Confirm the popup/dialog version is **0.1.11**, then reimport the unchanged
  `Low_Poly_Quad_Sunglasses.glb` at target 0. Test omission both off and on.
  Expected: 406 patches, 424 mesh vertices / 848 spline CP records, 11 part
  selection groups and 25 colored material groups. Both brass hinge backs must
  exist. Import must complete, remove the `GLB INCOMPLETE` prefix and assign
  the five source colors. Part groups must remain Surface = Not Set.
- Save/reload and run Find Patches: both hinge backs, counts and colors must
  remain. Change Peaked to Smooth manually and record shape separately; it
  must not be required to make the initial import finish.
- Recheck the original sword and cube/color fixtures, including Mirror Z.
  Every quad must span at least two distinct spline paths while every
  attachment still contains at most two spline CP records on distinct splines.
- If native verification fails, retain the popup's version, expected/actual
  counts, missing/unexpected counts and first missing part, plus the last
  trace lines. Avoid saving a failed import.

New option checks, in addition to the default-behavior checks below:

- Verify the dialog title is 0.1.11. Target `0` and omission off preserve 0.1.5
  conversion counts. Changing either option disables Import until Update preview.
  Enter/Import must never use stale results. Reject invalid/out-of-range targets.
- Set a lower patch budget on a dense curved mesh. Review target versus actual,
  inspect shape/detail and color boundaries, then import. A protected cube at a
  target of 1 should stay at 6 patches and explicitly report the target was not
  reached. A larger budget should not add density. Test lower-density inputs
  with sharp edges, multiple material regions, Mirror Z and a changed scale.
- Enable omission for `triangle.glb`: zero patches, Import disabled, no new model.
  `mixed_region.glb`: one quad, the triangle area empty. Original sword: 1,398
  quads, 932 omitted triangles, two omitted parts. Check actual counts and holes.
  Test a triangle enclosed by quads: the surrounding quads must remain and the
  hole must stay empty after Find Patches, save/reload and rendering.
- Combine a lower target with omission. Toggle options back to full density;
  the original source must be reused, without cumulative simplification/deletion.
  Cancel after preview, including after a preview error, and confirm no edits.
  Inspect neutral Seam points groups and independent attachments at cutouts.

1. With A:M closed, back up the old binary. Verify and install the Release HXT
   in the known working HXT folder. Keep the previous file available for rollback.
2. Registration: Objects, Model and model Group show Import → GLB as Quad Patches.
   Action/Chor instances and invalid/null contexts must not redirect edits into a
   source model. Repeat opening menus, launching, closing and reopening the plugin.
3. Cancel the file chooser and preview separately; no model, group or dirty flag
   should be added. A malformed, external-buffer or oversized file should fail
   before creating a new model. Test a missing/unreadable file.
4. `square.glb`: one four-sided patch. `triangle.glb`: three quads.
   `mixed_region.glb`: seven quads, no cracks. `cube.glb`: six patches, correct
   inside/outside normals and no internal accidental patches. Inspect both shaded
   and wireframe views. At target 0, check peaked CPs and move a shared CP to verify connectivity.
5. Color regression: `two_color_parts.glb` must show one red square and one blue
   square. Both part selection groups must show Surface as Not Set. The separate material
   groups must show their red/blue surface colors. Check specular size **80%**,
   intensity **20%**, reflectivity **0%** and transparency **0%**. In the saved
   MDL, the first two must be `SpecularSize=80` and `SpecularIntensity=20`, not
   the 0.1.2 values 8000 and 2000. Inspect both shaded appearance and a render.
   For an alpha-blended source at alpha 0.25, verify transparency **75%**;
   an opaque source must remain at **0%**, regardless of its alpha factor.
   Selecting, renaming or reordering groups must not turn either patch white. Verify
   these colors after saving/reloading. No unused Default/catch-all color group
   should appear. `color_boundary.glb` must show eight red squares around a blue
   center; the blue center must stay blue after group reordering and save/reload.
   Import must finish without the 0.1.1 “missing patch surface” error.
6. `curved_quad_sphere.glb`: 96 four-sided patches, no subdivision, no junction
   with more than two spline CPs. Inspect eight three-edge junctions and curved
   patch interiors. Default scale gives bounds -100..100 cm on each axis.
   Repeat with Mirror Z and changed scale. `shallow_fan.glb` must produce three
   quads from six triangles; its center must have only two spline CP records.
   `crowded_pole.glb` must reach the preview and import 24 quads. The original
   `simple_sword.glb` must reach the preview and import 5,544 quads, 13 material
   groups, and seams in nine parts. Neither should show the 0.1.4 crowded-junction
   refusal. Check matching seam sides in shaded/wireframe views, preserved colors,
   and the reported seam counts. `Part / Seam points` selection groups must remain
   Surface = Not Set and include every copy of each separated point. Move only one
   seam-side CP to demonstrate its independent attachment, then undo that edit.
   Seams may open under deformation; do not interpret them as welded continuity.
   Repeat with Mirror Z and changed scale, and with an existing model selected;
   existing work must remain intact. Cancel at the seam preview and verify no edits.
7. Confirm four distinct native corner CP heads per patch; no three/five-point
   patches, orphan geometry, unintended patches, missing surfaces or merged parts.
   At each generated three-way center, check one through-spline plus one ending
   spline, with only two attached CP records. Check continuous grid lines and
   closed paths. The plugin verifies native positions, edges and CP counts, but
   this cannot certify shading, patch interiors or interactive editing.
   Three/four-edge attachments are allowed; five or more edges on one attachment
   are not. Separate attachments may share a spatial position along fallback seams.
8. Save the new model, close/reopen it and the project; counts, groups, appearance
   and dimensions should survive. Render a frame. Repeated import should create
   separate models without changing earlier models or corrupting lifetime/ownership.
9. Test Undo/Redo and deletion of the new model. Record actual behavior: this
   version creates a new model and does not promise a single atomic Undo entry.
   Existing models must remain unchanged. If conversion fails, a named incomplete
   model may remain. Do not open it. Discard the test project without saving.
10. Close A:M, restore the prior binary (or remove this new HXT), restart and verify
   the rollback. Do not install the Debug artifact in ordinary A:M.

Release and Debug CI results alone leave all these runtime checks pending.

## Earlier owner evidence

The owner supplied two saved A:M 19.5 PC models after reporting white imports.
Both have empty `<MATERIALS>` lists and correct red/blue group diffuse values
and CP lists. Both also retain specular size 8000 and intensity 2000; a newly
added working group sets only green diffuse color. This establishes a percentage
unit error in the imported groups, not a missing color assignment. The exact
installed HXT hash is unknown. The owner subsequently reported the 0.1.3 fix
working. The owner then reported 0.1.4 rejecting the original sword at its
two-spline topology preflight. This is the regression addressed by 0.1.5; acceptance
of the new binary, including its unwelded seams, remains pending.
The owner subsequently described 0.1.5 as "Much improved" and requested density
and omission options. That feedback does not establish acceptance of this new
0.1.6 HXT or its option-specific behavior; its exact host test remains pending.

The later sunglasses report identifies the running plugin as **0.1.5**, not
0.1.6. The untouched MDL contains 118 splines, 848 CP records, 424 attachment
heads and 404 patches. The only missing planned faces are the two hinge backs;
both have a single closed boundary spline. There are 11 neutral selection
groups, no color groups and an empty MATERIALS section. This establishes the
native mismatch and the reason coloring was skipped. It does not establish
host acceptance of the 0.1.7 rerouting fix. The uploaded model and its personal
file metadata are not published in the repository.
