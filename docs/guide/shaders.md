# Shaders, textures and materials in Animation:Master

These examples target A:M 19.5 on Windows. Header references point into the repository’s `Include` directory at revision `ee3dd9f`. Paths starting with `SDK/` refer to the full 19.5 SDK’s `Include/SDK` directory. The linked v12 notes explain historical callback behavior.

## Choose a rendering callback

To tint a glass pane, start with a material attribute. To paint a moving frost pattern, change transparency with a texture. To give the remaining highlights a graphic edge, use a specular shader. A depth-based outline across the finished frame belongs in a post effect.

| Desired result | 19.5 entry point | What to implement |
|---|---|---|
| Blend two existing attributes | `Turbulence` (`Turbulen.h:11`) | Return a scalar from `float Evaluate(const Vector &evalp)`. |
| Change surface properties or bump a normal | `Texture` (`Texture.h:16`) | Implement both `bool Evaluate(const Vector &, HTexInfo *)` and `bool EvaluateTransparency(const Vector &, HTexInfo *)`. |
| Change the diffuse or specular response to light | `Shader` (`ShadeDll.h:22`) | Supply both filter methods and both shading callbacks, even if you advertise just one channel. |
| Add a light-independent contribution | `Shader2` (`ShadeDll.h:53`) | Implement the inherited methods plus `GetShaderAmbianceFilters()` and `void GetAmbiance(HShading *)`. Preserve the SDK spelling *Ambiance*. |
| Shape volumetric opacity | `Volumetric` (`Volume.h:9`) | Implement `float GetOpacity(float falloff)`. `VolBuf` (`VolBuf.h:10`) exposes sample positions, falloff and turbulence queries. |
| Process buffers after rendering | `PostPlugin` (`PostPlug.h:12`) | Declare input styles, override `Process`, and request depth via `GetInfo()` when needed. The default `Process` returns true without doing any work. |

The [v12 texture notes](../classTexture__03.md), [shader notes](../classShader.md) and [ambiance notes](../classShader2.md) describe the older renderer’s scheduling. Check timing, visibility and coordinate conventions in your target host.

## Match the factory to the plug-in family

These Windows samples export a factory and `int GetDLLVersion()` with C linkage and `__declspec(dllexport)`. Each factory accepts an `HTreeObject *` owner. It forwards that owner to the instance, which passes it to its base constructor. Follow the sample’s `AFX_MANAGE_STATE(AfxGetStaticModuleState())` pattern inside the exported functions.

| Sample factory | Return type | Value returned by `GetDLLVersion()` | Release / Debug extensions |
|---|---|---|---|
| [CreateShader](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Lambert/Construc.cpp#L9-L19) | `Shader *` | `SHADERDLLVERSION` | [`.shd` / `.shdd`](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Lambert/Lambert-Shader.vcxproj#L73-L78) |
| [CreateTexture](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Textures/Grid/Construc.cpp#L9-L20) | `Texture *` | `TEXTUREDLLVERSION` | [`.atx` / `.atxd`](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Textures/Grid/Grid.vcxproj#L70-L73) |
| [CreateTurbulence](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Turb/Sine/Construc.cpp#L9-L19) | `Turbulence *` | `TURBULENCEDLLVERSION` | [`.trb` / `.trbd`](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Turb/Sine/Sine.vcxproj#L72-L75) |
| [CreateVolumetric](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Volume/Dust/Construc.cpp#L6-L16) | `Volumetric *` | `VOLUMETRICDLLVERSION` | [`.vfx` / `.vfxd`](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Volume/Dust/Dust.vcxproj#L72-L75) |
| [CreatePostPlugin](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Post/Tint/Construc.cpp#L9-L20) | `PostPlugin *` | `POSTDLLVERSION` | [`.pfx` / `.pfxd`](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Post/Tint/Tint.vcxproj#L72-L75) |

The [Ambiance sample](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Ambiance/Construc.cpp#L9-L21) also exports `CreateShader` returning `Shader *`. Its implementation derives from `Shader2`. Adding ambiance requires the extra virtual methods and the corresponding filter. It does not require a new factory name.

## Port a v12 shader safely

| What to check | v12 archive | 19.5 target |
|---|---|---|
| Read and write lighting colors | [Getters return pointers](../HPropert_8h-source__02.md). | Getters return values (`SDK/HPropert.h:1010`). Write back with `SetDCol`, `SetSCol` or `SetACol`. Changing a temporary loses the result. |
| Override return types | [Shader](../ShadeDll_8h-source.md) and [Texture](../Texture_8h-source.md) use `BOOL` for specular and texture evaluation. | `Shader` (`ShadeDll.h:29`) and `Texture` (`Texture.h:23`) use `bool`. Use `override` to catch an obsolete signature at compile time. |
| Build an object picker | [Texture::GetPointerList](../Texture_8h-source.md) takes a single property pointer. | `Texture::GetPointerList` (`Texture.h:26`) adds `bool ignoreinvisible = false`. `Shader` (`ShadeDll.h:31`) takes only the pointer. |
| Identify the shaded object | [GetObject()](../HPropert_8h-source__02.md) and [FIGUREOBJ = 25](../RType_8h-source.md). | `GetHObject()` (`SDK/HPropert.h:1021`) and `FIGUREOBJ = 10` (`RType.h:9`). Compare named render constants before interpreting `GetSubObject()`. The Project Workspace object identifiers are a separate set. |
| Choose the interface version | [The archived shader macro is 1](../ShadeDll_8h-source.md), despite the later header's historical comment. | `SHADERDLLVERSION` (`ShadeDll.h:19`) resolves to `PLUGINVERSION` (`DllPlugi.h:11`), or **195** for 19.50 (`HashFile.h:75`). `Texture` (`Texture.h:13`) and `Turbulence` (`Turbulen.h:6`) each specify **2**. Use the symbol for the actual family. |

The 19.5 x64 import library `Plugin_64.lib` contains all six color accessors on `HShading`. Inspect the incoming values in a test scene to determine which channels the renderer has already scaled.

## Follow a material from the model to the pixel

1. **Find the authored value.** `HModelCache` (`SDK/HModel.h:35`), `HModel` (`SDK/HModel.h:130`) and `HGroup` (`SDK/HCP.h:125`) expose `GetAttr()`. On a group, [GetBaseAttr()](../classHAttrProperty__02.md) retrieves the model-cache attribute according to v12. A property object can exist even when its value is unset. Test `IsNull()` (`SDK/HPropert.h:89`) before deciding whether an explicit zero overrides inheritance.
2. **Inspect the patch.** `HPatch` (`SDK/HPatch.h:91`) has two views. [GetAttr()](../classHPatch__02.md) accesses the source model or group attribute. The v12 [GetCompositedAttr()](../classHPatch__02.md) description identifies a real-time sample evaluated at the origin. A single sample can flatten a gradient, checker or procedural mask. Preserve the material graph or bake spatial samples for export.
3. **Identify the graph.** `HMaterialCache` and `HMaterial` (`SDK/HMaterial.h:11`) expose transform, bump, displacement and Global Axis. Node types (`SDK/HMaterial.h:34`) include texture, gradient, spherical and checker. `HTextureNode::GetTexture()` reaches a plug-in instance. Start at `HChor::GetChildMatFX()` (`SDK/HChor.h:60`) and use `HMatFX::GetNextMatFXInChor()` (`SDK/HMatFX.h:18`) to walk choreography effects. To access an attribute’s material, use `HAttrProperty::GetMaterialHead()` (`SDK/HPropert.h:253`).
4. **Evaluate at a hit.** `HTexInfo::GetAttr()` (`SDK/HPropert.h:979`) exposes surface attributes. The [historical evaluation notes](../classHAttrProperty__01.md) say earlier textures can already have changed them. Choose whether to combine or overwrite. Both [GetAmbianceColorForRead()](../classHAttrProperty__02.md) and [GetSpecularColorForRead()](../classHAttrProperty__03.md) may resolve to diffuse when unset. Writing through these aliases can recolor the base surface.
5. **Change the light contribution.** Read the current `HShading` (`SDK/HPropert.h:1005`) color and write only the intended channel. The v12 [GetSpecular paragraph](../classShader.md) mentions the diffuse accessor. The [GetSCol entry](../classHShading__02.md) identifies the specular channel. In 19.5 the corresponding setter is `SetSCol`.

**Test transparency during export.** Create a material with explicit transparency and apply it to a group. Inspect the exported value alongside the runtime property. If the exported field stores a percentage, 75 means a transparency of 0.75 and an opacity of 0.25. The [v12 runtime notes](../classHAttrProperty__03.md) give the normalized endpoints. The Grid texture [defines a 0–100 control](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Textures/Grid/TexApp.cpp#L44-L49) and [divides by 100 before setting transparency](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Textures/Grid/Evaluate.cpp#L61-L66). For other controls, check the factor in the 19.5 property metadata (`SDK/HPropert.h:306`) and log actual values for 0, 50, 75 and 100 percent. Avoid converting a value twice or applying the conversion to unrelated fields.

## Build a two-band diffuse diagnostic

Use the repository’s Lambert project as a starting point. Its [diffuse calculation](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Lambert/EvaluateLambert.cpp#L22-L37) reads the incoming color, accounts for material falloff, then calls `SetDCol`. The exercise below replaces that falloff calculation with a two-band gain.

1. **Prepare a copy.** Copy `Plugin/Shaders/Lambert` to a sibling directory and give the project a unique name and GUID. The [project name](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Lambert/Lambert-Shader.vcxproj#L21-L25) and [x64 target rules](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Lambert/Lambert-Shader.vcxproj#L63-L78) determine the output. A project named `DiagnosticBands` produces `x64\Release\DiagnosticBands_64.shd` with those rules.
2. **Match the build inputs.** The [Release x64 configuration](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Lambert/Lambert-Shader.vcxproj#L48-L53) uses MSVC v143, dynamic MFC and multibyte strings. Its [compiler and linker settings](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Lambert/Lambert-Shader.vcxproj#L119-L158) specify C++20 and `FileIO_64.lib`, `Plugin_64.lib` and `Matrix_64.lib`. At revision `ee3dd9f`, the repository has these libraries directly under `Lib/PC`, whereas the project searches platform and configuration subdirectories. Set the library search path to the directory containing the matching libraries. The sample also includes [`SDK/HPropert.h`](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Lambert/Custom.h#L4-L7) and [`SDK/Misc.h`](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Lambert/Shader.h#L5-L10), absent from that repository snapshot. Point the include path to a complete matching SDK before building. Use headers and import libraries from the same distribution. For example, `ShaderType` in `ShadeDll.h:37` uses `UINT` in this repository and `uint8_t` in another 19.5 distribution. Matching product numbers alone cannot establish binary compatibility.
3. **Give the shader its own identity.** Set a unique stable `GetClassName()` in [Custom.h](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Lambert/Custom.h#L20-L39), for example the C++ literal `"Example\\DiagnosticBands"`. Set `IDS_SHADERNAME` to `Diagnostic Bands` and `IDS_MENUFILTER` to `Diagnostic Bands|` in [Shader.rc](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Lambert/Shader.rc#L120-L124). Keep the trailing vertical bar in the single-entry filter. The loader version comes from `GetDLLVersion()`, independently of the Windows file version in the resource.
4. **Expose just the diffuse option.** [Lambert’s filters](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Lambert/EvaluateLambert.cpp#L11-L20) load the diffuse filter into a static `CString` with MFC module state active and return `nullptr` for the unused specular channel. Retain the one-argument constructor and [factory](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Lambert/Construc.cpp#L9-L19) in your copy. The [application initialization](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Lambert/Shader.cpp#L32-L40) delegates to `CPluginApp::InitInstance()`.
5. **Replace only the diffuse function.** In `EvaluateLambert.cpp`, replace the original `CustomShader::GetDiffuse` definition with the following helper and method. Keep the existing includes, property enumeration, filters and specular stub.

```cpp
constexpr float bandGain(float lightDot) noexcept {
    return lightDot >= 0.55f ? 1.0f : 0.35f;
}

void CustomShader::GetDiffuse(HShading *s) {
    if (s) s->SetDCol(s->GetDCol() * bandGain(s->GetLDot()));
}
```

If the project file retains the original name, run these commands in a Visual Studio Developer Command Prompt from the copied project directory.

```bat
msbuild Lambert-Shader.vcxproj /p:Configuration=Release /p:Platform=x64
dumpbin /exports x64\Release\DiagnosticBands_64.shd
```

Check for `CreateShader` and `GetDLLVersion`. With the host closed, place the uniquely named build alongside the other shaders for the matching host. Restart and check the diffuse shader menu.

The code scales the incoming diffuse color, preserving any gradient inside each band. On a sphere under one white light, first test a gain of 1 throughout. Then test the threshold. If the whole sphere goes dark, inspect the signed `GetLDot()` values and incoming color at a few pixels before changing the equation.

The [Phong sample](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Phong/EvaluatePhong.cpp#L24-L51) shows the specular convention. It returns false for zero exponent, zero intensity or a negative reflection alignment. Otherwise, it computes a highlight using the light color, intensity, surface response and optional Fresnel term, calls `SetSCol` and returns true. Use a rendering test to check what the host does when a shader returns false.

`RGBFloat` (`RGBFloat.h:26`) accepts red, green, blue in the constructor, stores blue first, and indexes from blue (`RGBFloat.h:236`). Prefer channel names and scalar multiplication (`RGBFloat.h:224`). Avoid a conversion through an 8-bit display color in a floating-point shader. `HColorProperty` (`SDK/HPropert.h:822`) offers factored and normalized getters, so measure the required range at each boundary.

To make the threshold animatable, create a stable property with `HFloatPropertyInfo` (`SDK/HPropert.h:298`), set its factor before its bounds and default, and create the `HFloatProperty` (`SDK/HPropert.h:319`). Expose it through `GetPropertyAt` (`DllPlugi.h:60`), returning null after the final entry. Keep the [class identifier](../classDLLPlugin__03.md) stable on save and reload. Use [Copy](../classDLLPlugin__03.md) for additional per-instance state. Avoid storing borrowed hit pointers across callbacks.

For a concrete property lifecycle, follow Ambiance through [application-level metadata](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Ambiance/Shader.cpp#L34-L52), [instance allocation and cleanup](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Ambiance/Construc.cpp#L19-L25), then [enumeration, routing and evaluation](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Ambiance/EvaluateAmbiance.cpp#L7-L36). It exposes one color property at index zero, advertises only ambiance and sends a normalized color to `SetACol`.

## Add a surface pattern

**Two-attribute ramp.** Put the following override in a `Turbulence` (`Turbulen.h:11`) subclass. For a test patch spanning sample coordinates −1 to +1, the left edge uses the second attribute, the middle mixes both equally, and the right edge uses the first. [The v12 formula](../classTurbulence.md) weights the first by the returned value. It also describes taking the absolute value of negative returns, so clamp explicitly. The [Sine sample](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Turb/Sine/Evaluate.cpp#L6-L14) illustrates how to map a sine wave to a 0–1 weight.

```cpp
float Evaluate(const Vector &p) override {
    const float x = p.x;
    return x <= -1.f ? 0.f : x >= 1.f ? 1.f : 0.5f * (x + 1.f);
}
```

**Transparency mask.** For a `Texture` (`Texture.h:23`), isolate a deterministic function of the sample and any animated controls. The [v12 visibility pass](../classTexture__03.md) asks for transparency alone. The second callback can change the whole surface. Both callbacks should derive the same mask for identical input. A texture that never affects visibility can immediately return true from `EvaluateTransparency` under the v12 convention. [Grid](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Textures/Grid/Evaluate.cpp#L26-L45) returns true immediately in that callback even though it updates transparency during full evaluation. To decide how a new cutout should behave, record which callbacks run for the intended render mode. The pseudocode below covers both paths.

```text
Pseudocode for a cutout that owns surface transparency
    evaluateTransparency(p, info)
        assign mask(p, time) to the hit's transparency in verified host units
        report success
    evaluate(p, info)
        assign the same mask(p, time) to the hit's transparency
        update only the other surface channels the effect owns
        report success
```

For an overlay, combine with the incoming attribute by a stated rule. Ensure a second evaluation cannot inadvertently apply the mask twice. Compare the result over black and white backdrops, with a colored card seen through the cutout.

## Check coordinate spaces and render passes

| Quantity | Evidence and practical use |
|---|---|
| Texture or turbulence `evalp` | [v12 texture evaluation](../classTexture__03.md) uses the cached surface so a pattern follows deformation. Check by bending a bone while the camera stays fixed. |
| World point and shader hit | [GetGlobalP](../classHTexInfo__02.md) requires Global Axis in v12. The [shader overview](../classShader.md) describes a world hit, while [GetHitP](../classHShading__02.md) says screen space. The 19.5 declaration (`SDK/HPropert.h:1023`) leaves the space unlabeled. [Shadertest](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Shadertest/EvaluateTest.cpp#L102-L116) treats the point and normal as view-space data. Move only the camera while following a known marked point to identify the space. |
| Normal and direction | [GetN](../classHTexInfo__02.md) is in screen space. Normalize a modified bump normal. [GetL](../classHShading__02.md) is the historical incoming light direction, so negate it for surface-to-light. [GetEye](../classHTexInfo__02.md) can be the prior reflection point. |
| Scale, time and pass | `HTexInfo` (`SDK/HPropert.h:983`) supplies pixel width in cm, time, FPS, pixel coordinates and pass counters. Use `GetSeconds()` (`HashTime.h:191`) for a time-based effect. Match texture scale to the pixel footprint before filtering. Measure pass numbering on the host. |
| Surface identity and secondary rays | `HShading::GetHit()` (`SDK/HPropert.h:1029`) leads to `HHit` (`SDK/HThreadInfo.h:45`) with position and U/V. `HThreadInfo` (`SDK/HThreadInfo.h:55`) declares intersection, screen and secondary rays. The shader callback supplies no thread-info argument. [Shadertest](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Shadertest/EvaluateTest.cpp#L123-L132) instead brackets a batch of choreography intersections with `MultIntersect_Init` and `MultIntersect_Exit` (`SDK/HChor.h:75`). |

**Hair shading.** `Shader::GetShaderType()` (`ShadeDll.h:37`) defaults to `ST_NORMAL`. The other enumerators are `ST_BRDF` and `ST_HAIR`. Treat these as alternatives because the first value is zero despite the nearby powers-of-two comment. Hair-specific accessors (`SDK/HPropert.h:1025`) include radius, tangent, center and root normal. Compare [Kajiya-Kay’s hair routing](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Kajiya-Kay/Custom.h#L42-L44) with [Ward’s BRDF switch](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Shaders/Ward/EvaluateWard.cpp#L10-L14). Verify hair context before accessing the hair data.

**Depth outlines.** `PostPlugin` (`PostPlug.h:12`) exposes `USES_ZBUFFER`, input styles and input count. `HBufferShortcut` (`SDK/HBitmap.h:180`) walks inputs with `GetNextBufferShortcut()`. On a depth input, `GetRGBAFloatBuffer(time, FALSE)` requests raw data. Reject the documented `hash_constants::max_float` sentinel before comparing adjacent depths. Inspect buffer format, dimensions, gamma and premultiplication (`SDK/HBitmap.h:12`) before accessing RGBA float data (`SDK/HBitmap.h:99`). A background pixel next to an object is a useful sentinel test.

For a one-input RGBA effect, [Tint](https://github.com/OpenAnimationLibrary/amsdk2027/blob/main/Plugin/Post/Tint/Process.cpp#L18-L76) retrieves the float buffer, creates a blank copy, writes color, preserves alpha and sends the result to `output->SetBuffer`. If you parallelize a similar loop, declare temporary luminance and color values inside the loop so each iteration has private values.

## Validate before tuning the look

The repository example `examples/sdk-guide/shader_math.cpp` runs 12 portable C++17 checks, including the exact band boundary, the ramp direction and a percentage conversion. Run these commands from the repository root in a Visual Studio Developer Command Prompt.

```bat
cl /std:c++17 /EHsc /W4 examples\sdk-guide\shader_math.cpp
shader_math.exe
```

The checks exercise arithmetic only. Use these small scenes in Animation:Master to verify host behavior.

| Scene change | What to record |
|---|---|
| One light, then two, then no lights | Compare per-light diffuse and specular contributions with ambiance. [v12 describes ambiance once per scene pixel](../classShader2.md). Check multipass separately. |
| Rotate the light behind the surface, then move an occluder in front | [v12 distinguishes back-facing samples and blocked specular](../classShader.md). Compare callback counts and final highlights. |
| Apply to a material, a group and two choreography instances | Check owner and group availability (`ShadeDll.h:48`), separate per-instance values and save/reload. [Texture's historical model notes](../classTexture__03.md) allow a null model in a material, despite the header comment (`Texture.h:34`). Guard both pointers. |
| Change camera distance, animate the model, then revisit a frame | Check for pattern drift, aliasing and changes caused by evaluation order. Compare a single pass with multiple passes at the same frame. |
| Render the glass pane over a checker card with highlights disabled and enabled | Compare holes, tint and edge opacity independently of specular highlights. Keep the original file field, observed property value and rendered alpha in separate columns in your test log. |

---

[Developer guide](index.md) · [Plug-ins](plugins.md) · [Modeling](modeling.md) · [File formats](formats.md) · [OT3D](../ot3d/index.md) · [Downloads](../downloads/index.md)
