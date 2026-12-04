# OpenGL SSGI — Real-time Screen-Space Global Illumination

A real-time deferred renderer in **C++ / OpenGL 4.6** with **screen-space global illumination (SSGI)**, emissive GI, temporal accumulation, an SVGF-style edge-aware à-trous denoiser and physically based bloom.

*Development started in 2025. This repository was created in November 2026 when the project was moved and cleaned up for release, so the history begins with an import commit.*

![GI off vs GI on](docs/images/hero_gi_compare.png)

▶ **Video:** [YouTube link](https://youtu.be/x6MQW1AD2Rc) · ⬇ **Download:** [Latest release](https://github.com/Saurav280191/OpenGL-SSGI/releases/latest)

---

## Highlights

- **SSGI:** half-resolution, cosine-weighted screen-space ray marching with first-hit radiance from the direct-lighting buffer
- **Emissive GI:** emissive surfaces light the scene through SSGI. The animated cyan sphere in Sponza Night spreads its colour onto the walls and floor through the GI; a small shadowed point light inside it adds direct light close by.
- **Denoising:** temporal reprojection with variance clipping and Karis-weighted blending, plus a variance-guided, edge-aware à-trous wavelet filter (luminance, normal and depth edge-stopping)
- **Lighting:** Cook-Torrance PBR (GGX, Smith, Schlick), directional sun with 4096² hardware-PCF shadows, point lights with soft cubemap shadows for up to two of them (Vogel-disk PCF + interleaved gradient noise), cached for static lights
- **Colour pipeline:** sRGB-correct albedo, HDR (RGBA16F) buffers, physically based bloom, exposure and ACES filmic tone mapping
- **Tools:** per-pass GPU timer queries, debug views (raw SSGI, history, final GI, variance, depth), RenderDoc debug groups, live ImGui tuning, scene presets with a "copy preset values" button, screenshot key
- **Scenes:** Cornell box, Sponza (day and night), Breakfast Room (day and night)

---

## Gallery

| | |
|---|---|
| ![Breakfast Room day](docs/images/breakfast_day.png) | ![Sponza night](docs/images/sponza_night.png) |
| *Sun through the blinds: the warm glow in the corners is indirect light only* | *Warm lamp and an emissive sphere: the soft cyan bleed on the arches comes from SSGI* |
| ![Sponza day](docs/images/sponza_day.png) | ![Cornell box](docs/images/cornell.png) |
| *Daylight: sun bounce into the arcades* | *Cornell box: colour bleeding onto the boxes* |
| ![Breakfast Room night](docs/images/breakfast_night.png) | ![Direct / Indirect / Combined](docs/images/direct_indirect_combined.png) |
| *Two shadowed pendant lamps* | *Direct only / Indirect only (×2) / Combined* |

---

## Pipeline

```mermaid
flowchart LR
    A[Sun shadow map] --> D
    B[Point shadow cubemaps x2] --> D
    C[G-Buffer<br/>normal, albedo, MR/AO,<br/>depth, emissive] --> D[Direct lighting<br/>PBR + shadows, HDR]
    C --> E
    D --> E[SSGI trace<br/>half-res]
    E --> F[Variance]
    F --> G[Temporal accumulation]
    G --> H[À-trous filter]
    H --> I[Composite<br/>HDR]
    D --> I
    I --> J[Bloom<br/>mip chain]
    I --> K[Tonemap<br/>exposure + ACES + gamma]
    J --> K
```

| Pass | What it does |
|---|---|
| **Shadows** | Sun: orthographic 4096² depth map, hardware PCF (`sampler2DShadow`). Point: one 6-face cubemap per shadow-casting light (up to 2), 32-sample Vogel-disk PCF with per-pixel interleaved gradient noise. Cubemaps are only re-rendered when the light moves or the scene changes. |
| **G-Buffer** | World-space normals, albedo (sRGB → linear on sampling), metallic/roughness/AO, depth and emissive. Alpha-cutout for foliage and chains. |
| **Direct lighting** | Cook-Torrance BRDF for the sun and point lights, sky ambient and emissive, written to an RGBA16F buffer. |
| **SSGI trace** | Half resolution. N cosine-weighted rays per pixel (blue noise + R2 low-discrepancy sequence, new directions every frame). Each ray marches in world space, projects to screen, and returns the radiance of the **first** surface it hits (back faces are skipped, bright hits are clamped to limit fireflies). With cosine-weighted sampling the estimator is simply `albedo × average(Li)`. When Emissive GI is on, emissive is part of the direct-lighting buffer, so emissive surfaces light the scene through the same rays. |
| **Variance** | Running mean / mean² of the raw SSGI (ping-pong buffers) to estimate per-pixel noise. |
| **Temporal** | Reprojects last frame's GI using depth and the previous view-projection matrix (half-res depth ping-pong). Rejects disocclusions with a plane-distance test along the normal, clips history to a variance box (mean ± γσ), blends with Karis weighting to suppress fireflies, and adapts the blend factor to camera motion. |
| **À-trous** | 3–4 passes of a 5×5 B3-spline wavelet filter. Edge-stopping on luminance (scaled by variance), normals (cosine power) and relative linear depth. |
| **Composite** | Direct + indirect + emissive into a full-resolution HDR buffer. |
| **Bloom** | 6-level downsample/upsample chain: 13-tap downsample with Karis average on the first mip, 3×3 tent upsample, mixed into the HDR image before tone mapping. |
| **Tonemap** | Exposure, ACES filmic curve, gamma. |

---

## Performance

1920×1080, SSGI at 960×540, V-Sync off — **GPU: NVIDIA GeForce RTX 3050 Laptop GPU**

| Pass | Cornell box | Sponza day | Sponza night | Breakfast Room day | Breakfast Room night |
|---|---|---|---|---|---|
| Rays / à-trous passes | 4 / 3 | 4 / 3 | 8 / 4 | 8 / 3 | 8 / 3 |
| Sun shadow | — | 1.2 ms | — | 0.8 ms | — |
| Point shadow ¹ | 0.0 ms | — | 1.6 ms | — | 0.0 ms |
| G-Buffer | 0.3 ms | 1.2 ms | 1.3 ms | 0.7 ms | 0.8 ms |
| Direct lighting | 0.9 ms | 0.4 ms | 1.4 ms | 0.4 ms | 2.4 ms |
| SSGI trace | 1.6 ms | 3.1 ms | 6.8 ms | 3.4 ms | 3.4 ms |
| Variance + temporal | 0.2 ms | 0.3 ms | 0.2 ms | 0.2 ms | 0.2 ms |
| À-trous | 1.4 ms | 3.6 ms | 4.7 ms | 2.9 ms | 2.9 ms |
| Composite + bloom + tonemap | 0.4 ms | 0.4 ms | 0.4 ms | 0.4 ms | 0.4 ms |
| **Total GPU** | **4.8 ms** | **10.3 ms** | **16.5 ms** | **8.8 ms** | **10.1 ms** |

¹ Shadow cubemaps for static lights are rendered once and cached, so they cost ~0 ms per frame. Sponza night's 1.6 ms is the moving sphere light, re-rendered every frame. Breakfast Room night's two pendant lamps are both cached.

---

## Controls

| Input | Action |
|---|---|
| Arrow keys | Move camera |
| Space / Left Shift | Up / down |
| Right mouse button | Rotate camera |
| `1` – `5` | Cornell box / Sponza day / Sponza night / Breakfast Room day / Breakfast Room night |
| `G` | Toggle GI |
| `B` | Toggle bloom |
| `K` / `L` | Set camera path start / end |
| `P` | Play camera path |
| `F1` | Hide UI (capture mode) |
| `F2` | Save screenshot without UI (`Screenshots/`) |
| ImGui panels | All SSGI, denoiser, light, sky, bloom and exposure settings live |

---

## Building

**Requirements:** Windows 10/11, Visual Studio 2022, a GPU with OpenGL 4.6 support.

1. Clone the repo.
2. Download **Sponza** and **Breakfast Room** from [Morgan McGuire's Computer Graphics Archive](https://casual-effects.com/data/) and extract them to `Resources/Models/sponza/` and `Resources/Models/breakfast_room/` *(not included in the repo because of their size — both are included in the release zip)*.
3. Open the `.sln`, choose **Release | x64**, build and run.

To run the release build you may need the [Microsoft Visual C++ Redistributable (x64)](https://aka.ms/vs/17/release/vc_redist.x64.exe).

---

## Limitations

Screen-space GI only knows what is on screen. Known limitations, shown honestly:

- **Off-screen light is lost:** when a bright surface or an emissive object leaves the screen, its bounce disappears.
- **Rays towards the camera miss:** surfaces facing the camera lose part of their hemisphere, so they are darker than a path-traced reference.
- **Thickness heuristic:** the depth buffer has no thickness information, so thin objects can block or leak light.
- **Moving lights lag slightly:** temporal reprojection only handles camera movement, so GI from the moving sphere trails behind it for a few frames.
- **At most two shadow-casting point lights:** each one needs its own cubemap. Further point lights are unshadowed.

---

## What I learned / bugs worth mentioning

- **NaN normals:** most of Sponza rendered black. Traced with an `isnan` debug view to missing tangents (`normalize(vec3(0))`) in the OBJ path; fixed the loader and made the G-buffer pass NaN-safe.
- **Double gamma:** colour textures were uploaded as linear and gamma-corrected again at the end, which washed out colours. Fixed with sRGB texture formats.
- **Texture unit conflict:** the sun shadow map was bound after the draw call; a later pass reused the unit, so the lighting pass sampled the wrong texture.
- **À-trous weights that did nothing:** raw (non-linear) depth and a normal sigma used as a divisor made all edge-stopping weights ≈ 1, so the filter was a plain blur. Rewrote with SVGF-style weights.
- **SSGI energy:** rays kept marching after the first hit and averaged surfaces behind it. Switched to first-hit radiance with a cosine-weighted estimator.
- **Depth blit format mismatch:** blitting 24-bit G-buffer depth into a 32-bit float history buffer made reprojection reject valid history, which showed up as jitter and fireflies. Matching the formats fixed it.
- **Triangle artifacts on curved surfaces:** the OBJ loader built flat face normals instead of reading the file's vertex normals.
- **Black textured materials:** Breakfast Room materials use `Kd 0` together with a `map_Kd`, so texture × 0 gave black. The loader now treats a black `Kd` with a texture as white.
- **One shadow map for two lights:** two shadow-casting lights wrote into the same cubemap, so one light sampled the other's shadows. Fixed with a cubemap slot per light.
- **O(n²) OBJ loading:** face offsets were recomputed from zero for every face. Precomputed once per shape and added a texture cache.

---

## Next steps

- Faster à-trous (half-resolution normal + linear-depth buffer, fewer texture reads)
- Motion vectors for moving objects, so GI from moving lights doesn't lag
- Cubemap-array texture for more shadow-casting point lights
- SSGI-based ambient occlusion for the sky term
- Fallback for missed rays (probe or environment map)
- **Vulkan port** with a render graph and compute-based passes

---

## References

- B. Karis, *Real Shading in Unreal Engine 4*, SIGGRAPH 2013 — PBR model
- B. Karis, *High-Quality Temporal Supersampling*, SIGGRAPH 2014 — Karis-weighted temporal blend
- M. Salvi, *An Excursion in Temporal Supersampling*, GDC 2016 — variance clipping
- C. Schied et al., *Spatiotemporal Variance-Guided Filtering (SVGF)*, HPG 2017 — denoiser design
- H. Dammertz et al., *Edge-Avoiding À-Trous Wavelet Transform*, HPG 2010
- J. Jimenez, *Next Generation Post Processing in Call of Duty: Advanced Warfare*, SIGGRAPH 2014 — bloom and interleaved gradient noise
- K. Narkowicz, *ACES Filmic Tone Mapping Curve*, 2016

## Credits

- **Crytek Sponza** by Frank Meinl (Crytek), based on the original Sponza by Marko Dabrovic. OBJ fixes by Morgan McGuire, from the [Computer Graphics Archive](https://casual-effects.com/data/).
- **Breakfast Room** by Wig42 ([Blend Swap](http://www.blendswap.com/blends/view/75431)), licensed under [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/). OBJ export and fixes by Morgan McGuire ([Computer Graphics Archive](https://casual-effects.com/data/)).
- **Cornell box** from the [Computer Graphics Archive](https://casual-effects.com/data/) by Morgan McGuire.
- **Libraries:** GLFW, GLEW, GLM, Dear ImGui, ImGuizmo, stb_image, stb_image_write, tinyobjloader, tinygltf

## Acknowledgements

This project began as my capstone research at Media Design School (Auckland), with guidance from Samah Hassan Aly Abd El Maksoud. I have since extended it independently with new scenes, denoising, bloom, and GPU profiling.

## License

MIT — see [LICENSE](LICENSE).

**Author:** Saurav Sikarwar · [LinkedIn](https://www.linkedin.com/in/sauravsikarwar/) · [Portfolio](https://www.sauravsikarwar.in)
