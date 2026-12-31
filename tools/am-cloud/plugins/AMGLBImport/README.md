# AMGLBImport 0.1.12 — Animation:Master GLB importer

Developed for Rodney Baker / OpenAnimationLibrary with OpenAI Codex assistance.
Windows x64, A:M 19.5 SDK, native C++ command HXT. This is an updated host-test
candidate: successful CI builds do not certify behavior inside A:M.

## Save an MDL without modifying the project in 0.1.12

The owner reported further crashes. The failing operation is still unknown.
Use **Save MDL...**, the default command, to write an A:M 19.5 model to a
new file. The writer uses the preview's selected parts, world positions,
scale, Mirror Z, density, omission, spline turns and material settings.
It writes explicit patch corners and spline directions, including individual
smooth and peaked CPs at the same junction. It never creates or opens a model
in the project and never calls native patch discovery. Existing files cannot
be overwritten. After saving, open the MDL separately in a disposable A:M
project. The preview and writer run inside the plugin. File output isolates
the model-editing stage and does not isolate the whole process.

**Import directly...** remains experimental. Its confirmation always defaults
to **No**. Avoid this command while testing the file path. On the direct path
the plugin completes a spline before assigning turns, stops on marked loop
tails before reading the next point, checks for a ready project, and leaves
the model view closed by default. It no longer zooms a newly opened view.

The input dialog and preview are destroyed before either output path begins.
The plugin prevents nested invocations, traces command entry through cleanup
and retains only referenced positions from shared source buffers. A test of
24 indexed instances retained 96 positions instead of 393,216. All motorcycle
positions were referenced, so this particular memory issue does not account
for the reported motorcycle crash.

## Low-density splines in 0.1.11

For models with more than 10,000 source triangles the dialog starts at
**7,000 target patches** with **Fit smooth splines to pipes and rings** on.
Smaller models start at 0. Turn fitting on for a small pipe to suggest
7,000 automatically. The budget applies to the current selection. A part
imported by itself can receive more detail than in the whole model.

- Enable fitting to simplify supported surfaces even if they are already
  below the target. Smooth CPs follow curves. Sharp changes and cap joins
  can stay peaked independently at the same attachment. The shape is an
  approximation and can bulge or lose detail. Inspect silhouettes and bends.
- Uncheck fitting to use ordinary triangle reduction with a nonzero target.
  Enter **0** and update the preview for the original full-density peaked
  conversion. This also clears the fitting checkbox.
- Check actual patch and spline CP counts. The target is approximate.
  There is no established crash threshold for the host.

The fitter checks connectivity, winding, materials, complete rings and
compatible caps before replacing a strip. It measures chord deviation along
all parallel curves to retain changes of direction and diameter, and keeps
each shell's axis extrema. It can follow reordered triangles on a single
open tube. A regularly sampled open circular pipe with quarter turns aligned
to its extrema can use just four smooth CPs around each end and four side
patches. Omission mode keeps wider openings. Matching cap strips retain
extra CPs so every cap patch can span multiple splines. Arbitrary triangulation,
branches or incompatible material changes can send a whole part through
ordinary conversion. Check the reported fitted counts. Fitting does not
transfer UV seams, custom shading normals or fitted bias magnitudes.

The original motorcycle at 1 cm/unit, all parts and omission off gives
the following portable results.

| Conversion | Patches | Spline CPs | Unwelded seam edges |
| --- | ---: | ---: | ---: |
| Full density | 48,370 | 105,552 | 4,304 |
| Fit, target 7,000 | 6,752 | 14,108 | 0 |

All 56 parts, 166 shells and ten colors remain. In the whole model, the front
tire uses 64 patches. Tested alone at the same target it uses 270. The owner
reported that an individual tire loaded after the earlier crash. The effect
of total density on the host failure is still unconfirmed.

## Isolating native imports in 0.1.10

A:M closed after **Import** and before displaying the motorcycle with 0.1.9.
The exact failing call is unknown. Do not retry that build on this model.
The old converter would have joined control points on the same spline at
61 locations. The new routing separates these loops before creating any
model, preserving all 48,370 quads. The importer also checks SDK results,
checks patch size before reading corners, looks up control points again
after patch discovery and avoids opening a failed import during recovery.

**Import** defaults to **All parts**. Choose a single named part to preview
and import it into its own model in the original world position. For the first motorcycle test, use **Save MDL...**.
See [the host checklist](HOST-TEST-GLB.md) before testing the full model.

At command entry the importer tries to write a local diagnostic trace
to `%TEMP%\AMGLBImport-0.1.12-<process>-<tick>.log`. Each line records
elapsed system ticks in milliseconds, the operation and two numeric values
such as a part number and a count. The trace contains no paths, part names,
geometry or pointer values. Nothing is uploaded. It can be deleted after
testing. An unwritable temp folder disables logging without blocking import.

## Touching parts and centimeter exports in 0.1.9

One named mesh can contain separate solids. On a motorcycle, the centers
of two fender stay caps can round to the same position when the importer
subdivides the caps and converts them to A:M coordinates. The importer now
keeps those control points independent, so the bars can be edited separately.
It still rejects precision loss within a connected surface, even across a
fallback seam, and rejects coincident four-corner patches in the same part.
This change leaves the original source mesh checks and patch limits in place.

For files named `*_cm.glb` (case insensitive), the dialog suggests **1 cm
per unit**. All other files start at **100 cm per unit** for standard glTF
meters. The suffix is a hint. Edit the scale to override it and check the
live X, Y, Z dimensions before importing. Scale edits reuse the preview.

The original motorcycle passes portable conversion at full density with
56 named parts, 48,370 quads, 56 material groups and ten colors. No triangles
are omitted. The 4,304 unwelded seam edges mean some surfaces can separate
when edited. See the host checklist for native verification. Automated tests
generate small fixtures, including two differently colored capped bars.

## Sparse vertex attributes in 0.1.8

A GLB can store several attributes in the same vertex record and supply
replacements for selected vertices in a separate, tightly packed array.
The importer now reads each base record at its declared stride and each
replacement at its own element size. This preserves small sets of position,
normal and UV edits without introducing false seams. Missing base data starts
at zero. Sparse triangle index buffers remain unsupported.

The native tests compare an interleaved square with its dense equivalent, check
8-, 16- and 32-bit sparse indices, and verify that genuine normal and UV seams
survive. The pinned cgltf and meshoptimizer sources are unchanged.

## Fix in 0.1.7: missing box faces prevented colors

The owner supplied an A:M 19.5 saved sunglasses model and a **0.1.5** error
popup. Comparing CP attachments and patch corners with the unchanged source GLB
found 404 of 406 planned patches, no extra patches, and exactly two missing faces:
the backs of the brass hinges. Each missing face was bounded by one closed spline.
All 404 saved patches used two or more distinct boundary splines. The file had
only the 11 neutral part groups, no material groups and no hidden material entries:
native patch verification stopped the import before its color-assignment stage.
The default 0.1.6 routing had the same issue; its density options did not fix it.

The router now verifies that each planned quad spans at least two spline paths.
For an offending face it tries alternative through-pairs at two existing
three-edge junctions, retaining only a reduction in the number of offending faces.
Each trial preserves positions, edges, face corners, materials and the maximum of
two CP records per attachment. Regular four-edge continuation is unchanged.
Disconnected surfaces are processed separately; repair is limited to 20 million
candidate edge visits per connected surface. An unresolved routing fails before
creating an A:M model. This is a focused correction, not a complete simulation
of A:M's patch finder. The native patch/edge/color gates remain mandatory.

The sunglasses retain 406 quads, 424 mesh vertices, 11 named parts, five colors
and 25 planned material groups, with no subdivision or fallback seams. The
regression driver independently checks boundary spline ownership for every quad,
including the original sword, isolated boxes and rotated/shuffled box arrays.
A native mismatch now states expected/actual counts, missing/unexpected counts,
and the first part with a missing patch; it explicitly explains why colors were
not assigned. Host acceptance of the new binary remains pending. Full-density imports keep peaked control points.

## Options added in 0.1.6

- **Target patches:** enter a desired maximum final patch count, up to 100,000.
  `0` preserves the full-density conversion. This is a reduction budget, not an
  instruction to add subdivisions when the source is already below the target.
- **Leave unpaired triangles empty:** retain reconstructed quads and omit the
  remaining triangles instead of filling them with three subdivided quads.
  Empty parts are omitted too. Default is off, retaining the 0.1.5 behavior.
- **Update preview:** recalculate after changing either option. The preview
  reports target versus actual patches, reduced/omitted triangle counts, omitted
  parts and seam counts. Import is disabled while the preview is stale or empty.
  A preview error leaves the options available for adjustment; no model exists yet.

With fitting disabled, density reduction preserves named parts, material regions, sharp geometric
edges, boundary corners and extrema. Intermediate points on straight boundary
runs may be removed. It uses up to six candidate reductions and retains the best
valid final quad count, so reducing source triangles cannot silently increase
the delivered patch count. Topology checks reject unsafe candidates; an invalid
reduced part falls back to its original geometry. Some targets are unreachable,
particularly on small, sharply faceted parts. The actual count remains visible.

The edge-collapse solver is pinned [meshoptimizer v1.2](https://github.com/zeux/meshoptimizer/tree/9d9890c73011d75920af614485296d1e03e95448),
used with a relative error threshold of 0.05. That is its approximate shape-error
metric, not a certified maximum pointwise distance. Remaining vertices use source
positions; reduction changes tessellation and can lose detail. Reduced parts
discard source UV/normal seams, which the native importer does not transfer as
decals/custom shading normals. Full-density pairing retains its earlier seam
protections. Basic material colors remain assigned to their retained surfaces.

Omission leaves real holes. A:M can discover small patch loops automatically,
so the converter separates attachments around unintended small boundary loops
while preserving their neighboring quads. Disconnected vertex fans are separated
too. These points appear in the existing neutral `Seam points` groups. Cutouts
can therefore introduce additional unwelded seams. The cleanup is bounded to
eight scans; a pathological remaining case separates its remaining quads rather
than inventing triangle/five-point fills. Every retained patch still has four
distinct corners and each attachment uses at most two spline CP records.

Portable examples: the mixed quad/triangle retains one quad with omission on;
the enclosed-triangle regression retains all three surrounding quads and its hole;
the original sword retains 1,398 quads and omits 932 triangles/two empty parts.
The 320-triangle icosphere reduces from 642 to 194 patches for a budget of 200;
a lower budget can stop above target at the shape/topology limit. A two-color
grid reduces from 64 to 25 patches for a budget of 32 with both colored areas intact.

## Changes in 0.1.5

Fixes the 0.1.4 refusal to import otherwise valid models with unresolved crowded
junctions, including the original sword. Triangle pairing and local reconstruction
still run first. Remaining crowded regions use a seam fallback: keep four-sided
faces, but separate CP attachments along selected matching boundaries. Every
attachment has at most two spline CP records. No triangular/five-point patches
or three-spline attachments are enabled.

**Fallback seams are unwelded.** Their two sides have matching positions, but
are separate CPs and can move apart during editing or deformation. Multiple
independent attachments can occupy the same position. The two-spline limit is
per attachment, not a claim of at most two spline paths at each spatial position.
This retains surface coverage and color assignments, but sacrifices some welded
continuity; it is not global retopology or a watertight deformation mesh. Dense
unstructured input may need many seams. Welding their sides back together can
recreate the crowded junction. Quad-compatible regions do not acquire seams.

The preview and completion message report seam counts. Neutral `Part / Seam points`
groups select all copies of the separated points for inspection. They have no
surface override. The fallback leaves the converted quad corner positions and
materials unchanged; curved patch interiors and shading still need a host check.
The original sword is again a successful portable conversion regression: 2,324
triangles become 5,544 quads with 13 material groups. Native A:M acceptance is pending.

The 0.1.3 group-color and normalized surface-percentage fixes are retained. The
owner reported that version working; the report did not identify an exact HXT
hash. Host acceptance of this new binary remains pending.

## Install and import

1. Close A:M. Extract the whole kit. In `plugin`, run
   `pwsh -NoProfile -File .\Verify-Package.ps1` and preserve the receipt/PDB.
2. Back up any previous AMGLBImport binary, then copy only `AMGLBImport_64.hxt`
   into the same HXT folder used by the working MakeaBone/cloud test plugin.
   Do not copy SDK libraries or Debug `.hxtd` files into an ordinary A:M host.
3. Start A:M and use a disposable project. Right-click **Objects**, a **Model**,
   or a **Group inside a model** → **Import → GLB as Quad Patches...**
4. Choose a GLB. Set target patches and omission if desired, then click **Update
   preview**. Review actual part, quad, omission and unwelded seam counts. Check
   the dimensions and scale (1 cm/unit for `*_cm.glb`, 100 otherwise).
   Mirror Z is an explicit orientation option.
5. Click **Save MDL...** and choose a new filename. After the command
   completes, open the file separately. Check wireframe, shading, dimensions,
   groups and colors. Preserve the original for comparison on save/reload.

The chosen Model/Group supplies menu context only. Save MDL leaves the project
unchanged. Direct import creates a new embedded model. Cancellation is available
before conversion. Once direct creation begins,
the native conversion itself has no mid-import cancellation. If the host conversion
fails, a visibly named `GLB INCOMPLETE - ...` model can remain. Discard the
test project without saving. Automatic rollback and one-step Undo are not promised.

## Quad conversion

- Weld exactly coincident positions within each mesh node; keep separate nodes
  separate. Material, UV0 and normal discontinuities prevent triangle pairing.
- Candidate quads must retain winding, projected convexity, 10–170 degree corner
  angles and at most 25:1 edge ratio. Adjacent triangle normals may differ by up
  to 30 degrees; deviation from their average plane is limited to 15% of the
  longest boundary edge. Corners remain at their original positions.
- Start with shape-quality ordering. Bounded alternating paths/cycles revise
  local pairs to reduce junctions exceeding four edges and recover unmatched
  triangles. Up to eight deterministic orderings share a file-wide budget of
  one million search steps; each local search is limited to 12 pairs/1,024 steps.
  The search is not guaranteed to find every possible valid reconstruction.
- If a connected region retains triangles or crowded vertices, subdivide the
  whole region to avoid T-junctions: a triangle becomes three quads and a quad
  becomes four. This separates old crowded poles by regular midpoints/centers.
- Around each remaining crowded pole, separate a bounded neighborhood into
  sectors of at most three incident faces, each bounded by at most four edges.
  Reconnect whole seam paths when both ends still satisfy the limit. Four cleanup
  passes share one million fan-corner checks per part; minimum seam count is not
  guaranteed. Only remaining cut fans receive coincident, unwelded vertex copies.
  No converted face is removed, duplicated or reassigned to a different material.
  Native float preparation permits these explicitly tracked copies and contact
  between independent solids. It rejects distinct vertices that collapse within
  the same connected surface.
- Route each mesh edge once. Four-edge junctions use two through-splines;
  three-edge junctions use one through-spline and one ending spline. Unfitted
  paths stay peaked. Every attachment has at most two spline CP records, including seam sides.
- Verify native positions, edges, junction counts and each patch's four distinct
  CP heads. Reject missing, duplicate, triangular, five-point or unintended
  patches. Align normals to source winding and Mirror Z. Native failure can still
  leave an incomplete model. Discard the test project without saving.

Four-sided faces alone do not establish good deformation or ideal spline flow.
This version provides usable fallback surfaces under the attachment limit; it
does not provide global field-guided retopology or fitted smooth spline biases.

## Supported inputs and limits

GLB 2.0 with a single embedded, uncompressed geometry buffer. Indexed or
non-indexed triangles, strips and fans; float positions; sparse vertex attributes;
node transforms and repeated ordinary mesh nodes. The default scene is used,
or the first scene if none is marked default. Node hierarchy is flattened into
named groups in one model. Positions are converted to native float precision.

Basic material base colors and alpha are assigned through native material groups.
Part selection groups retain Surface = Not Set. Separate groups named
`Part / Material [number]` carry the actual surface settings. A group may cover
only faces with its source material, so overlapping CP sets cannot override
another color. A single-material part needs only one material group; the sword
uses 13. Native checks verify group coverage, stored diffuse RGB and material percentages.
Metallic/roughness factors receive an approximate legacy mapping: specular size
5–80%, intensity 20–80%, reflectivity 0–35%, and transparency from base-color
alpha (0–100%). These properties use 0–1 fractions at the SDK boundary; this is
not PBR parity.
Texture images/UV decals, vertex colors, animations, cameras and lights are omitted
with preview notices. UV0/normals are read to protect pairing seams but are not
transferred as texture coordinates or custom native shading normals. Density
reduction discards those pairing seams in parts whose geometry is reduced.

Skins, morph targets, Draco, meshopt, GPU instancing and any required glTF extension
are rejected. External buffers are never opened. Optional extensions may be omitted;
core attributes are used. Empty, duplicate, non-manifold or inconsistently wound
surfaces are rejected; degenerate source triangles are skipped with a notice.
Names are sanitized to bounded ASCII for the legacy MultiByte host interface.

Limits: 32 MiB GLB; 50,000 source triangles; 100,000 output quads; 250,000 output
mesh vertices; 256 parts; 4,096 nodes/primitives; 8,192 accessors/buffer views;
128 MiB parser allocation budget. Native CP count can exceed mesh vertex count.
All parsing, quad conversion and native input preparation occur before creating
the model. A:M SDK internal allocation/exception behavior remains host-dependent.

## Included geometry checks

- `curved_quad_sphere.glb`: 192 non-coplanar triangles reconstruct into 96 quads,
  without subdivision or crowded vertices. Eight three-edge junctions remain;
  each uses two splines. This tests recovery of a triangulated cube-sphere layout,
  not arbitrary sphere remeshing.
- `shallow_fan.glb`: six triangles at a common center reconstruct into three
  quads, reducing the center from six edges to three without subdivision.
- `crowded_pole.glb`: a twelve-edge source pole now produces 24 quads with
  unwelded seams. It must reach the preview/import instead of the 0.1.4 refusal.
- `simple_sword.glb`: the original 2,324-triangle sword now produces 5,544 quads,
  with seams in nine parts and all 13 material groups covered. It deliberately
  remains the original input; no replacement sword hides the regression.
- The square, single triangle, mixed region and cube isolate basic conversion.
  `two_color_parts.glb` tests red/blue groups; `color_boundary.glb` tests a blue
  patch surrounded by red patches sharing CPs.

## Build in Visual Studio

Install VS 2022 C++ desktop tools, dynamic MFC, MSVC 14.44.35207 and Windows SDK
10.0.26100.0. The included `toolchain.lock.json` records the exact compiler patch.
Extract the included checksum-verified `sdk195.zip` into a sibling `sdk` directory,
so `sdk/SDK/V19_5/Include/SDK/Entry.h` exists next to `source`.
Open `source/AMGLBImport.sln`, select Release | x64, and build. Override `AMSdkRoot`
if the SDK is elsewhere. Output: `source/bin/x64/Release/AMGLBImport_64.hxt`.
Debug requires the matching debug A:M host and CRT.

The repository's audited route is:

```
python -m unittest discover -s tools/am-cloud/tests -v
python tools/am-cloud/build.py --configuration Release --project tools/am-cloud/plugins/AMGLBImport/AMGLBImport.vcxproj
```

The dedicated `AMGLBImport Windows Build` workflow builds Release and Debug,
checks PE architecture/exports/dependencies/symbols/warnings, tests the packaged
hash verifier including tamper rejection, and assembles this kit. Its unchanged
`plugin/build-receipt.json` records exact checkout, PR head, CI run/attempt, SDK,
compiler and binary identity. `runtime_tested` remains false. `KIT-SHA256SUMS.txt`
covers all kit members except itself. Source dependencies: pinned MIT cgltf,
with origin, commit and hashes in `source/third_party/provenance.json`, and pinned
MIT meshoptimizer with the same metadata in `source/third_party/meshoptimizer/`.

Read `HOST-TEST-GLB.md` before treating a binary as ready for regular use.
