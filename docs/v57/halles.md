# Les Halles · Paris · 0.22.0-dev

**Vol → Paris → Vol libre → 21 · Les Halles**. Le départ est sur la grande promenade du jardin Nelson-Mandela. La Canopée est droit devant, Saint-Eustache à gauche. Monte de 3 à 5 m au-dessus du jardin pour passer sous la verrière. Garde de la marge autour des passerelles, des arbres, des poteaux et des passants.

```sh
./jouer.sh --vulkan --medium --paris 21
```

This is a source build. The 0.21 release keeps its 20 Paris departures. The additional site preserves all previous indices.

## Scope of the first pass

| Site | Rebuilt | Remaining limits |
| --- | --- | --- |
| [Forum des Halles](https://www.patrickberger.fr/Reamenagement-des-Halles-la-Canopee-Paris) | The two wings, the louvred central span, access from the garden and rue Pierre-Lescot, a sunken patio, stairs, escalators and two crossing walkways | The roof simulates light transmission with a two-sided opaque material. The shops use recessed facades. Only the visible part of the lower galleries is represented. No underground station or retail network. |
| [Saint-Eustache](https://www.paris.fr/pages/restauration-de-la-facade-occidentale-de-l-eglise-saint-eustache-26163) | Nave and transept, asymmetric western front, tower, open lantern, two orders of flying buttresses, south portal, roses, sundial, stained glass and side chapels | Exterior only. Fine sculpture, stonework and the east chapel are approximations. The ends of narrow flying buttresses are especially sensitive to the sampling grid. |
| [Jardin Nelson-Mandela](https://www.paris.fr/pages/venez-decouvrir-le-jardin-nelson-mandela-poumon-vert-des-halles-5819/) | Twin lawns, intersecting paths, four low roof lights, two recessed entrances, wooded edges, seats, children's play areas, stepped forecourt and a simplified interpretation of [Écoute](https://parismuseescollections.paris.fr/en/node/835391) | Paths, furnishings and the underside of the sculpture are photo-guided. Existing tree species and positions remain tied to the city inventory. |

The urban simulation adds 81 people across seven walking loops including the lower patio. The obsolete service circuit that crossed the pedestrian zone is excluded from the road index for both drawing and contact queries.

## Survey

The [IGN LiDAR HD](https://geoservices.ign.fr/lidarhd) point tiles for block KE are [0651_6863](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0651_6863_PTS_LAMB93_IGN69.copc.laz) and [0652_6863](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0652_6863_PTS_LAMB93_IGN69.copc.laz). The extraction checks their hashes in [paris_lidar.py](../../tools/paris_lidar.py). It uses eleven BD TOPO footprints, IGN orthophotos, the [Halles public plans](https://cdn.paris.fr/paris/2020/02/26/dd69320734da50ec548ac9023fafb002.pdf#page=4), the [city project overview](https://cdn.paris.fr/presse/2020/03/23/f99dd23164868c3bec5c3af6abef42d3.pdf#page=4) and the [church plan](https://www.saint-eustache.org/wp-content/uploads/2012/09/plan-interieur-st-eustache.pdf).

* World coordinates in metres follow the existing Paris datum. X = Lambert-93 east − 647900, Z = 6862100 − Lambert-93 north, Y = IGN69 elevation − 26.9. Y is neither height above local ground nor sea level.
* The Canopée control grid uses 177,042 class 6 returns in its search area. Each supported 1 m node records the 35th and 84th percentiles within 1.7 m using up to 12 nearest returns. Missing cells are interpolated in the roof profiles. The openings follow the plan. The patio floor is limited to game Y = 1.12 m to stay above the river plane. Its depth and hidden geometry are approximate.
* Separate robust fits to 6,534 nave and 2,988 transept returns give median absolute residuals of 7.2 and 8.0 cm **only on these two selected roof surfaces**. The crossing lantern also uses 893 unclassified high returns inside a narrow octagonal envelope. The section measurements constrain fourteen lateral supports and eight transverse braces. The stone group on the forecourt uses 308 unclassified returns to constrain the crown and height. Relief facing the street is inferred from photographs.
* Ground returns constrain eight local levels and three forecourt treads. The 96th percentile of class 5 returns within 2.72 m constrains 323 of 326 existing crowns. Sparse or implausible samples leave the existing scale in place.

## Photographs and materials

The four files below are required only to regenerate the material archive. Use the specified resolution because the sample coordinates are in pixels. The [photometry step](../../tools/paris_halles_photometry.py) checks each file against a SHA-256 digest and isolates architectural regions. High-pass luminance and two local gradients form four 768 × 768 layers in `halles.ikf`. They affect apparent reflectance and normals. This is photo-guided modelling with measured heights. There is no multi-view reconstruction or measured depth from a single photo.

| Local input | Region | Attribution |
| --- | --- | --- |
| [southscale.jpg](https://upload.wikimedia.org/wikipedia/commons/1/18/South_fa%C3%A7ade_of_%C3%89glise_Saint-Eustache_seen_from_Les_Halles%2C_Paris.jpg) | South gable and sundial | [Wilfredor, CC0, Wikimedia Commons](https://commons.wikimedia.org/wiki/File:South_fa%C3%A7ade_of_%C3%89glise_Saint-Eustache_seen_from_Les_Halles%2C_Paris.jpg) |
| [sud.jpg](https://panoramax.ign.fr/api/pictures/ed4280d2-a2be-4725-997e-2a5c2f35a0c4/hd.jpg) | South portal | Immergis pour la Ville de Paris, Panoramax IGN, 8 May 2025, Licence Ouverte 2.0 |
| [eustache15.jpg](https://panoramax.ign.fr/api/pictures/75acccfd-4307-4e28-aad7-7c5ca19e6ab5/hd.jpg) | Lateral windows | Immergis pour la Ville de Paris, Panoramax IGN, 8 May 2025, Licence Ouverte 2.0 |
| [halles6.jpg](https://panoramax.ign.fr/api/pictures/e7a14ea9-dd2c-46a6-a666-bb6cc0c60111/sd.jpg) | Upper glazing | [Panoramax IGN contributor](https://panoramax.ign.fr/#pic=e7a14ea9-dd2c-46a6-a666-bb6cc0c60111), 3 September 2025, Licence Ouverte 2.0 |

Additional visual checks used [the garden](https://panoramax.ign.fr/#pic=94dcc8d6-96c9-4fd1-be83-549d66d444a1), [the patio](https://panoramax.ign.fr/#pic=468662d9-a029-4229-8565-065f4a961b76) and [the church](https://panoramax.ign.fr/#pic=29fd65c0-17cd-440b-b79a-4d740f1c65db). Full photographs are excluded from the game. See [asset credits](../../assets/paris/NOTICE.txt).

## Flight inspection

![South transept of Saint-Eustache and the rebuilt gardens, rendered in the game](mandela.webp)

Run the site-specific flight from the root of the source tree on the test machine.

```sh
./jouer.sh --vulkan --benchmark-halles
```

This command uses a 1920 × 1200 fullscreen surface under Wayland. Leave it in focus. Escape stops the flight. The explicit `--offscreen` option after `--benchmark-halles` selects a separate Vulkan target without presentation. Timing and reports distinguish the two paths. Both require the selected Radeon 780M and RADV. The usual Paris free-flight mode has no such benchmark requirement.

[The controller](../../src/halles_course.hpp) starts from site 21 on its skids and sends sticks through the Acro mixer, motors and collision solver at 480 Hz. At each frame the [Vulkan test](../../src/gpu/halles_benchmark.hpp) advances eight ticks, checks the FPV lens and draws the scene. The flight uses the default reference aircraft, unlimited battery, an 8° camera mount, 78° vertical field of view, clear daylight and active city traffic. The 60 FPS limit applies to Medium with MSAA 4× and temporal AA. The CSV records host intervals including simulation, renderer, GPU fence, frame limiter and final queue drain. It also reports work without the limiter and acquisition. These intervals include CPU time.

| Simulated time | Inspection |
| --- | --- |
| 0–11 s | Take-off and low pass along the garden promenade |
| 11–17.8 s | Approach below the western lip and descent into the patio |
| 17.8–25.5 s | Under the longitudinal footbridge, past the columns, under the crosswalk |
| 25.5–37 s | Climb along the steps, clear the garden trees, turn across the lawn |
| 37–46 s | René-Cassin forecourt, rose window and south portal |
| 46–73 s | Apse, roof lantern, north tower and western facade |
| 73–80 s | Return to the garden facing the Canopée |

![Open entrance to the Canopée from Jardin Nelson-Mandela](canopee.webp)

## Rebuilding and verifying

The release tree only needs the baked data. To check a rebuild of the geometry from the saved survey, use Python 3.11 or newer, NumPy, Shapely 2.1 or newer and GEOS with constrained Delaunay triangulation. For the optional photo step, add Pillow and SciPy. A complete extraction from the source point clouds also requires the Paris preparation environment, the original IGN and BD TOPO caches, and laspy with LAZ support.

```sh
mkdir -p .work/check-halles
python3 tools/paris_halles.py --output .work/check-halles/halles.ikh
cmp .work/check-halles/halles.ikh assets/paris/halles.ikh

# Optional, with the four JPG inputs from the table above in PHOTOS
python3 tools/paris_halles_photometry.py "$PHOTOS" --output .work/check-halles/halles.ikf
cmp .work/check-halles/halles.ikf assets/paris/halles.ikf

# Optional, with the original Paris survey caches
python3 tools/paris_halles_survey.py --output .work/check-halles/halles.json.gz
cmp .work/check-halles/halles.json.gz tools/paris_halles.json.gz
```

Use the ordinary build and unit tests for an offline check. The CPU test also accepts `--trace` followed by a new output file. Compare the first 19 CSV columns with the corresponding simulation samples in the GPU trace.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 5 --target all ikaros_gpu
ctest --test-dir build --output-on-failure
python3 -m unittest discover -s tests -p 'test_*.py'
sha256sum --quiet -c packaging/linux/SHA256SUMS
```

[The offline test](../../tests/halles.cpp) checks 114 swept segments in both directions combined. During the 80 s flight it also checks the actual surface above and below the drone under **each** bridge. Contacts and visibility use the same local replacement blocks. The data file replaces 34 blocks and adds 43, leaving unrelated city geometry and all previous departure indices in place. The indirect-light bake depends on this file.

The park, the bottom of the patio and the two recessed entrances are cut into ten 128 m terrain tiles. A first version left gaps in the terrain layer even though the visible floor was present as building geometry. The reflection pass treated the gaps as possible water. The generator now checks tile area, overlaps and shared edges after packing. The renderer preserves the clipped terrain on these tiles.

## Height check

![South elevation of Saint-Eustache in the game](saint-eustache.webp)

The comparison reuses the 0.21 audit mask, a metre inside the footprints. Each cell compares the height of the highest class 6 return to the top of the main game geometry at the cell centre. The same optional fine-detail layer is excluded in both versions. The tower is a subset of the church, so there are 19,035 distinct paired cells. The survey was also used for fitting. The figures describe calibration on these roofs and do not establish an independent accuracy for the site.

| Region | Cells | Median absolute difference, 0.21 → 0.22 | 90th percentile, 0.21 → 0.22 |
| --- | ---: | ---: | ---: |
| Canopée | 15,760 | 1.47 → 0.20 m | 5.16 → 0.91 m |
| Saint-Eustache | 3,275 | 1.34 → 0.85 m | 11.81 → 7.13 m |
| North tower | 68 | 27.59 → 0.36 m | 28.06 → 1.06 m |

On the church, 275 cells still differ by over 8 m, down from 608. The edge of a steep roof, a narrow arch, and a return over a void can occupy different parts of the same cell. The lantern tip is classified separately and is outside this class 6 test. The next geometry checks should concentrate on the east chapel and roof junctions.


## On-screen checks on 23 December 2026

The selected Vulkan renderer reported `AMD Radeon 780M Graphics (RADV PHOENIX)` at startup and in the completed reports. Wayland presentation was immediate, the output was 1920 × 1200, and the Medium profile used a 60 FPS cap. Recording ran separately at 100% in Standard. The encoded frame rate is independent of the measurements below.

| Flight | Frames | Mean FPS | 99th percentile | Maximum | Frames over 20 ms | Minimum scene / reflection |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Acro before background contact preparation | 4,800 | 59.65 | 18.45 ms | 21.41 ms | 6 | 100% / 90% |
| Acro with background contact preparation | 4,800 | 59.67 | 18.35 ms | 20.76 ms | 2 | 90% / 90% |
| Garden and forecourt, final Acro | 1,836 | 59.66 | 18.72 ms | 20.76 ms | 2 | 90% / 90% |
| Canopée and Forum, final Acro | 1,140 | 59.94 | 16.92 ms | 18.14 ms | 0 | 100% / 100% |
| Saint-Eustache, final Acro | 1,824 | 59.52 | 18.36 ms | 19.59 ms | 0 | 90% / 90% |
| Stabilised camera, separate route before the CPU change | 2,520 | 59.99 | 16.72 ms | 17.08 ms | 0 | 100% / 100% |

One fullscreen run per configuration. On the final Acro run the scene rendered at 1728 × 1080 for 1,929 frames, including 1,509 around Saint-Eustache. Reflection scale was 90% for 2,267 frames. The first run kept the scene at full size. The small change in mean FPS cannot be assigned to the contact cache. The remaining longest interval occurred over the René-Cassin forecourt at 42.17 s.

The local contact meshes are now prepared once on a worker when the aircraft enters the area. A synchronous fallback uses the same geometry if needed. The 19 flight columns match the CPU reference on all 4,800 frames in both runs. The CPU test observes 32 and 46 frames under the walkways. Time spent in the eight physics ticks exceeded 1 ms on 16 frames before the change and on zero afterwards. At 49.10 s the physics portion dropped from 3.32 to 0.09 ms. The full frame went from 21.41 to 16.73 ms. In a separate set of eight CPU-only runs (ABBA twice), the median maximum for the eight ticks dropped from 2.96 to 0.38 ms. These isolated times exclude rendering.

The earlier Codex relay check used the same rebuilt geometry before the new course and contact cache were added. It covered Rivoli and the Seine three times each, with 1,800 frames per run. Both median frame rates were 59.99 FPS. The maximum intervals were 17.35 ms and 17.65 ms respectively.

To compare a fresh report with the simulated reference, run the commands below from the source root. The test refuses to overwrite an existing trace. Supply the actual report path printed at the end of the on-screen flight.

```sh
mkdir -p .work/check-halles
build/halles_test --trace .work/check-halles/cpu.csv
python3 tools/verifier_halles.py "$REPORT" .work/check-halles/cpu.csv
```

The [verifier](../../tools/verifier_halles.py) checks the selected renderer, the flight profile, timing consistency, sample count and trajectory. The 56 CTest cases and 54 Python cases passed. The 34 SPIR-V files passed offline validation. A separate CPU run with AddressSanitizer and UndefinedBehaviorSanitizer reproduced the same trace without diagnostics.
