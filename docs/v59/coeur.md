# Cœur de Paris · 0.22.0-dev · phase 3

**Les Halles → fontaine des Innocents → Beaubourg → tour Saint-Jacques → Châtelet → Seine → Louvre → Tuileries**

Sur le ThinkPad de test, lance `./jouer.sh --vulkan --visite-coeur` pour voir les **3 min 50 en caméra FPV**, en plein écran. Le vol part du jardin Nelson-Mandela, au départ 21. Le clavier peut servir sur le deuxième écran. Garde la fenêtre du jeu visible. Pour interrompre la visite, clique dans le jeu et appuie sur Échap.

Pour piloter toi-même, choisis **Paris → Vol libre → 21 · Les Halles** ou **22 · Centre Pompidou**. Sous la tour, passe à gauche ou à droite de Pascal. Aux Tuileries, tu peux traverser les jets. La margelle, la vasque, les buses et la surface des bassins restent des obstacles.

## What to look for

| Flight time | Site | Changes and limits |
| --- | --- | --- |
| 0:00–0:26 | [Les Halles](../v57/halles.md) | The same departure and terrain as phase 1. The route crosses the Canopée and turns into rue Pierre-Lescot. |
| 0:26–0:39 | [Fontaine des Innocents](https://www.paris.fr/pages/la-fontaine-des-innocents-vestige-de-la-renaissance-va-etre-restauree-21120) | Open Renaissance arches, relief figures, pediments, dome, a bronze bowl, four stepped cascades, paving and terrace. The [restored fountain](https://commons.wikimedia.org/wiki/File:Fontaine_Innocents_-_Paris_I_%28FR75%29_-_2024-08-23_-_3.jpg) guided the silhouette. The small carvings are stylised. |
| 0:39–1:12 | [Beaubourg](../v58/beaubourg.md) | Pass along the Chenille and cross the place Igor-Stravinsky. The Centre retains its pre-renovation appearance. |
| 1:12–1:47 | [Tour Saint-Jacques](https://www.paris.fr/pages/sept-choses-a-savoir-sur-la-tour-saint-jacques-23432) | Grass beds, shrubs, a raised square, steps and railings. Fly through the vaulted passage beside [Blaise Pascal](https://commons.wikimedia.org/wiki/File:Blaise_Pascal,_Tour_Saint-Jacques,_2024_%281%29.jpg), climb beside the paired louvres and traceries, then pass the gargoyles, [four evangelist symbols](https://commons.wikimedia.org/wiki/File:%C3%89vang%C3%A9listes_de_la_Tour_Saint-Jacques_%C3%A0_Paris.JPG) and pilgrim. The stair door is closed. |
| 1:47–2:12 | [Fontaine du Palmier](https://www.napoleon.org/magazine/lieux/fontaine-du-chatelet-paris/) | Orbit the gilded [Victory](https://www.parismuseescollections.paris.fr/fr/musee-carnavalet/oeuvres/victoire-de-la-fontaine-du-palmier-place-du-chatelet), then descend along the ringed shaft towards the allegories and the four [water-spouting sphinxes](https://commons.wikimedia.org/wiki/File:Sphinx_de_la_fontaine_du_Palmier,_place_du_Ch%C3%A2telet,_Paris.jpg). The lettering and figure poses are approximate. |
| 2:12–2:52 | Seine and Louvre | A continuous transition with traffic and the usual Paris streaming and collision system active. |
| 2:52–3:12 | Place du Carrousel | Look for the skylight around 2:58, then the southern access by the arch around 3:05. |
| 3:12–3:50 | [Jardin des Tuileries](https://www.louvre.fr/decouvrir/les-parcours-de-visite/la-biodiversite-au-jardin-des-tuileries/le-heron-cendre) | A [stone bowl](https://commons.wikimedia.org/wiki/File:Grand_Bassin_Rond_Jardin_Tuileries_Paris_1.jpg) in the Grand Bassin rond. The [octagon seen from above](https://commons.wikimedia.org/wiki/File:Tuileries_Garden_seen_from_the_Grande_Roue_de_Paris.jpg) guided the eight perimeter jets and central spray. Green chairs, coping, pedestrian circuits and animated impact rings. Jet heights reflect one configuration. |

The five study areas share 21 new pedestrian circuits with 103 additional walkers. Six extra café tables seat 12 guests at the Innocents and Châtelet. Small ornaments have shorter draw distances than the structural meshes. Each fountain uses an animated water material. Its spray is permeable. The simulation does not solve fluid flow.

## Measurement and visual interpretation

The three [IGN LiDAR HD](https://geoservices.ign.fr/lidarhd) tiles [0650_6863](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0650_6863_PTS_LAMB93_IGN69.copc.laz), [0651_6863](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0651_6863_PTS_LAMB93_IGN69.copc.laz) and [0652_6863](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0652_6863_PTS_LAMB93_IGN69.copc.laz) are from the KE edition of 6 June 2025. The extractor verifies each tile digest before reading it. Coordinates are Lambert-93 with game X = east − 647900, Z = 6862100 − north and Y = IGN69 height − 26.9 m. Counts below describe the initial windows. Two windows overlap.

| Window | Returns | Constraints |
| --- | ---: | --- |
| Octagon | 280,269 | BD TOPO `SURF_EAU0000000000144737`, 3,225.6 m². A robust fit to 19,073 path returns gives Y = 5.312 at the centre. The water is set 0.141 m below that plane. |
| Round pond | 74,283 | BD TOPO `SURF_EAU0000000000144719`, 1,239.4 m². 15,958 path returns and 76 bowl returns constrain the coping and bowl. A few high spray returns are excluded. |
| Carrousel | 562,170 | The four cover facets, carriageway and two stair profiles are fitted independently. |
| Tower | 368,471 | BD TOPO `BATIMENT0000000245157308`, profile rotation and corner clusters. 480 returns in the terrace band give Y = 62.74. The parapet, figures and high north-west cluster are handled separately. |
| Innocents | 207,671 | 203 dome returns constrain the centre and top. Separate bands define five step levels and the entablature. |
| Palmier | 169,938 | A narrow profile fit uses 52 shaft returns. Local vegetation partly masks the column and the figures. |

The old height field raised the octagon's centre about **12.43 m** above the surrounding path. In the source point cloud even the class-2 centre median is Y = 18.01. The water polygon, path elevations and photographs take precedence within the basin. The 0.21 audit cleared only two of ten transects at five heights. The same ten clear in both directions in phase 3. A separate descent still hits water.

At Saint-Jacques, 89 returns above the deck describe a raised centre. [The terrace photographs](https://dynamic-seniors.eu/la-tour-saint-jacques-et-sa-vue-exceptionnelle-sur-paris/) resolve the metal cover, eight seams and a doorway below the eagle. The model uses a cap at Y = 63.905, a rim at 63.75 and a ledge at 63.445. The stair enclosure is higher than the other three plinths. The exact metal, joints, poses and concealed geometry remain interpretations.

Three [Panoramax IGN](https://panoramax.ign.fr/) panoramas supply four rectified architectural samples. The equirectangular view is projected onto local planes. Only derived material variations are packed. The game ships neither the panoramas nor photographs of pedestrians. See [credits and licences](../../assets/paris/NOTICE.txt). This is a geometric reconstruction with photographic references and material sampling, without a multi-view photographic mesh.

### Place du Carrousel · garden side of the Louvre

The original grid had a depression in the clipped hedges, plus two smaller ones at the ends of the garden front. At the one-metre cell containing the skylight centre, the original ground was at game Y = 0.92 m. The IGN cloud includes 1,844 returns below Y = 3 m within a 9 m radius, with a median of −1.78 m. They are consistent with the interior below the glass. They cannot represent the exterior surface.

The four upper facets share a peak at (3246.725, 8.477, −485.094) m. The fitted slope is 5.099%. The median absolute residual on 4,554 roof returns is 0.031 m. This describes the fit to those samples, not the accuracy of the entire reconstruction. A separate fit uses 18,548 returns on the roadway. The island, square and diagonal hedges follow the IGN orthophoto. The glass, stone surround, gutters and carriageway are part of the continuous terrain. Both renderers use a refracted pattern to suggest the suspended glass below. The diagonal joints are flush so they cannot catch the skids.

The two smaller depressions correspond to real stairs. The northern landing is 3.59 m below the path and the southern one 3.56 m below it. Each flight has 22 modelled treads. Step count, lower doors, handrails, lamp details and sculpture shapes are approximations. The playable space ends at the lower doors. The underground shopping centre is outside the model.

- [Musée du Louvre, aerial view of the garden](https://www.louvre.fr/decouvrir/le-palais/un-jardin-au-coeur-du-louvre) and [IGN orthophotography](https://www.data.gouv.fr/datasets/bd-ortho-r) for layout.
- [July 2026 view from the side](https://commons.wikimedia.org/wiki/File%3AArc_de_Triomphe_du_Carrousel_near_the_Louvre_Museum_in_Paris%2C_July_2026_01.jpg) and [front view](https://commons.wikimedia.org/wiki/File%3AArc_de_Triomphe_du_Carrousel_near_the_Louvre_Museum_in_Paris%2C_July_2026_02.jpg) by Dev Jadiya for the restored arch and adjoining gravel.
- [October 2025 view towards the glass pyramid](https://panoramax.ign.fr/#pic=07cca061-dfbe-4974-9101-d3f07f95f90f), [May 2025 view across the hedges](https://panoramax.ign.fr/#pic=8b9e7ee8-2087-47d8-bbfe-62232dc94f00) and [May 2025 view of the balustrades](https://panoramax.ign.fr/#pic=c1ba24a4-c055-4e5d-a9cd-0f056a642796) on Panoramax. The [older high view](https://commons.wikimedia.org/wiki/File%3AParis_75001_Place_du_Carrousel_Pyramide_invers%C3%A9e_exterior_01a.jpg) helps distinguish the cover hidden at street level.
- [Conservation report, pages 1–2](https://www.atland.fr/sites/default/files/2025-01/atland-reporting-la-conservation-restauration-des-statues-l-histoire-et-la-france-victorieuse-d-antoine-francois-gerard.pdf) for the positions, plinths and attributes of Gérard’s *L’Histoire* to the south and *La France victorieuse* to the north.

The offline builder clips three disjoint footprints before it replaces four shared 128 m terrain sectors (1768, 1769, 1832 and 1833). Rebuild both patches in order. The extra blocks shift the base index of `chatelet.ikh` from 49325 to 49338. All 46 earlier Châtelet payloads and all 19 previous Tuileries records are preserved byte for byte.


## Rebuilding the local patches

The base Paris city, `halles.ikh` and `beaubourg.ikh` are required. The stored control file suffices to rebuild both patches offline with the Paris preparation environment. A shared, previously cut 128 m terrain cell is read from the earlier patch. A second cut checks its ID, layer, length, compressed size and footprint before replacing it. This preserves the Halles side of the same cell.

```sh
python3 tools/paris_coeur.py --root assets/paris --output build/coeur
cmp assets/paris/tuileries.ikh build/coeur/tuileries.ikh
cmp assets/paris/chatelet.ikh build/coeur/chatelet.ikh
```

For optional source verification use the Paris IGN cache, its BD TOPO vector layers, NumPy, Shapely, SciPy, laspy, lazrs and the usual Paris readers. Place the original HD images [tour12.jpg](https://panoramax.ign.fr/api/pictures/c23a2ac0-3ae5-4b82-ab1a-0307f7847f2b/hd.jpg), [inn129.jpg](https://panoramax.ign.fr/api/pictures/af5eae70-b5df-4f28-a08d-b60eb8c709b1/hd.jpg) and [palm279.jpg](https://panoramax.ign.fr/api/pictures/ad91f66f-0cdf-42e2-999a-62d12480e6ec/hd.jpg) in a separate directory. The photo reader checks the source bytes and rejects changed images.

```sh
python3 tools/paris_coeur_survey.py --output build/coeur/survey.json.gz
python3 tools/paris_coeur_photometry.py /path/to/photographs --output build/coeur/coeur.ikf
cmp tools/paris_coeur.json.gz build/coeur/survey.json.gz
cmp assets/paris/coeur.ikf build/coeur/coeur.ikf
```

## Flight and checks

```sh
cmake --build build --parallel 4 --target coeur_test ikaros_gpu
./build/coeur_test --trace build/coeur-reference.csv
```

Use a new trace filename for each run. The controller produces Acro stick inputs at 60 Hz. Eight integration steps per frame keep physics at 480 Hz. The camera has a 78° field of view and 8° upward tilt. There are 13,800 frames, no teleports, clear weather, no wind and active city traffic. CPU checks cover 52 swept probes and the flight through all eight sectors. These checks do not time the GPU.

On the test machine the [Codex relay](../v16/relais-780m.md) accepts two separate requests. Wait for one to finish before sending the other.

```sh
python3 tools/codex_780m.py etat
python3 tools/codex_780m.py demander --attendre --passes 1 --sdl-gpu --medium --visite-coeur
python3 tools/codex_780m.py demander --attendre --passes 1 --sdl-gpu --medium --rendu-coeur
```

The first flight requires a visible fullscreen surface. It exports the positions, attitudes and pilot inputs without frame timings. The second runs the same flight on a Vulkan texture without display presentation. Both verify the selected physical device at startup, before the flight and after the final wait. Check a completed report with its own matching reference.

```sh
python3 tools/verifier_halles.py --visite-coeur runs/coeur-visite-TIMESTAMP.txt runs/reference-coeur-REQUEST.csv
python3 tools/verifier_halles.py --coeur runs/coeur-texture-TIMESTAMP.txt runs/reference-coeur-REQUEST.csv
```


## Initial validation before the Carrousel correction · 23 December 2026

All 58 CTest cases and 64 Python tests passed. The 34 SPIR-V files passed offline validation. The two geometry patches, the four-layer material archive and the control file rebuilt byte for byte. All 48 entries in the Linux asset manifest matched.

The 74 one-metre cells from the earlier tower audit were sampled at the same grid centres. The comparison takes the highest point of the terrain, principal building and resident monument layers, against the same IGN class-6 reference. Absolute vertical differences are in metres.

| Build | Median | 90th percentile | Mean | Cells above 8 m |
| --- | ---: | ---: | ---: | ---: |
| 0.21.0-rc.1 | 0.711 | 1.132 | 2.553 | 4 |
| 0.22.0-dev phase 3 | 0.134 | 3.099 | 1.515 | 3 |

The median and mean improve. The 90th percentile gets worse. Some class-6 samples exclude the figures above the deck. Near the outer edge a vertical ray can miss a ledge and reach a much lower surface. This small, in-sample check measures agreement in elevation only. It cannot certify the sculptures, outlines or façade positions. The earlier Halles terrain has a 9.3 mm difference on one west-edge seam. The new cut preserves those original triangles.

The ThinkPad's internal 1920 × 1200 panel displayed the 230 s Acro visit. The 13,800 rows match the CPU trace byte for byte, SHA-256 `84d0007f9fc8777e7bc0a04b342112c2951d3183f81a8c62f297f3ba5729c7a0`. The route covers 3,493.8 m in three dimensions. The metal cover and stair door were refined **after** this visible pass. The final CPU run retained the same trace. The following measurements and the replay include those refinements.

All three device checks on each district run identified **AMD Radeon 780M Graphics (RADV PHOENIX)** with RADV on Wayland. The figures below are individual host frame intervals with a 60 Hz cap, Medium dynamic settings, MSAA 4× and TAA enabled. The intervals include simulation, limiting and the final wait. They are not GPU timestamps.

| Route | Output | Frames | Mean FPS | P99 ms | Maximum ms | Above 20 ms | Minimum scene / reflection |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Cœur de Paris | Vulkan texture | 13,800 | 59.57 | 19.09 | 24.10 | 65 | 90% / 90% |
| Rivoli | Fullscreen | 1,800 | 59.99 | 16.68 | 16.91 | 0 | 100% / 100% |
| Seine | Fullscreen | 1,800 | 59.99 | 16.69 | 16.82 | 0 | 100% / 100% |

The long run used 100% scene scale for 8,566 frames and 90% for 5,234. A total of 26 intervals exceeded 20.83 ms, at most three in a row. The largest interval occurred over the Louvre at 168.35 s. Its host wait was 20.17 ms and control plus physics took 0.09 ms. Timestamped GPU passes would be needed to isolate the rendering cost. Beaubourg had 24 intervals over 20 ms and the Louvre had 17. The Tuileries had none. Fullscreen presentation of the long route was not timed.

The local evidence directory is `captures/coeur-022/`. Its `index.html` includes the 12-chapter replay, a synchronised route map, 14 camera-matched comparisons with 0.21 and 32 detail views. The fixed-resolution replay uses the same FPV trace and simulated sound. The downloadable game assets contain neither the film nor this local evidence directory.

## Carrousel correction · 23 December 2026

On the CPU the map test checks 25 points on the glazed roof, 72 on the roundabout and all 44 modelled steps, both landings and obstacle sweeps in both directions. The original 13,800-frame Acro trace is unchanged. The Python tests check projected area, matching elevations and every shared edge of the four sectors. All 58 CTest cases and 65 Python tests passed, with 34 offline SPIR-V validations and 48 matching Linux asset hashes.

The local evidence in `captures/carrousel-022/index.html` compares ten selected pairs from 34 matched cameras, with additional close views of the stairs. The 1,200-frame excerpt covers [172 s, 192 s) from the same Acro run. It was rendered offscreen in Vulkan on AMD Radeon 780M Graphics (RADV PHOENIX) at 1920 × 1200, 100% scale, 4× MSAA and TAA. Encoding at 60 fps does not measure live frame rate. The long replay and timing table above predate this change. A final inventory correction classified the decorative lights separately from municipal light sources. It preserved the geometry and the baked illumination. Thirteen additional static views checked the final day and night rendering.
