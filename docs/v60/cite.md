# De la Cité à République · 0.22.0-dev · phase 4

**Sainte-Chapelle → Seine → Rivoli → colonne Médicis → Bourse de Commerce → jardin Nelson-Mandela → rue de Turbigo → place de la République**

Sur le ThinkPad de test, lance `./jouer.sh --vulkan --visite-cite`. Le vol en caméra FPV dure **4 min 15**. Laisse la fenêtre visible. Tu peux conserver le clavier sur le deuxième écran. Pour interrompre la visite, clique dans le jeu et appuie sur Échap.

Pour piloter toi-même, ouvre **Paris → Vol libre**. Les trois nouveaux départs sont au sol. Les numéros 1 à 22 restent inchangés.

| Départ | Repère dans le vol | À essayer |
| --- | --- | --- |
| **23 · Sainte-Chapelle** | 0 min 00 à 0 min 51 | Entre sous le porche, recule devant la rosace, puis longe les verrières et remonte jusqu’à la flèche. Les portes restent fermées. |
| **25 · Bourse de Commerce** | 1 min 31 à 2 min 35 | Suis la colonne Médicis jusqu’à la cage métallique. Contourne les baies, le fronton et la coupole avant de revenir vers le jardin. |
| **24 · République** | 3 min 34 à 4 min 15 | Passe entre les rangées d’arbres, approche le lion côté urne puis tourne autour des trois allégories et de Marianne. |

![Les trois sites avant et après la phase 4, à cadrage identique](comparaison.webp)

La rangée supérieure montre l’état de la phase 3 après la correction du Carrousel. Les prises de vue utilisent les mêmes coordonnées, orientation, focale, lumière et instant simulé sur les deux versions.

> The comparisons, probe counts and timings below document the original district build. See the [subsequent sculpture work and new hardware checks](../v61/sculptures.md) for the current figures.

## Geometry and photographic evidence

The three [IGN LiDAR HD](https://geoservices.ign.fr/lidarhd) crops contain **1,523,267 returns**. These counts include ground, vegetation and adjacent buildings. They are not counts of points on the individual sculptures. The [survey](../../tools/paris_cite_survey.py) works in the existing Paris frame, using the BD TOPO outlines, Lambert-93 horizontal coordinates and a 26.9 m offset below IGN69. The Paris LiDAR campaign predates the 2025 and 2026 photographs. The [control file](../../tools/paris_cite.json) records the fits, counts, profiles and residuals. The reported medians describe the selected samples. Whole-building accuracy has not been measured against a second survey.

| IGN square | Crop | Controls used by the game |
| --- | ---: | --- |
| [0651_6862](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0651_6862_PTS_LAMB93_IGN69.copc.laz) | 208,251 | Chapel ridge, slopes, west porch, gallery and adjacent palace wings. The roof fit uses 1,650 returns with a median absolute residual of 46 mm. |
| [0651_6863](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0651_6863_PTS_LAMB93_IGN69.copc.laz) | 542,261 | The Bourse wall radius is 33.227 m. The 16 radial samples describe the dome. The cornice and Médicis platform use separate height estimates. The garden join uses 406 ground samples. |
| [0653_6864](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0653_6864_PTS_LAMB93_IGN69.copc.laz) | 772,755 | The raised hand and branch reach approximately 24.9 m above the square. Separate fits use 18,331 samples on the main pavement and 18,306 on the north ramp. |

- **Sainte-Chapelle.** The [November 2025 exterior](https://commons.wikimedia.org/wiki/File:Sainte-Chapelle,_novembre_2025_4.jpg), [older west elevation](https://commons.wikimedia.org/wiki/File:West_facade_of_Sainte-Chapelle,_14_August_2013.jpg) and [monument guide](https://www.sainte-chapelle.fr/content/download/9873214/file/Fiche%20de%20visite%20pour%20groupe%20autonome.pdf?version=1) informed the double porch, tracery, rose, 15 upper windows, turret and finial. The glass patterns are procedural. The Palais de Justice and Conciergerie work covers the immediate joins and the courtyard visible from the flight.
- **Bourse.** The [heritage register](https://pop.culture.gouv.fr/notice/merimee/PA00085784) and [restoration account](https://www.pinaultcollection.com/fr/boursedecommerce/un-patrimoine-sauvegarde-qui-reprend-vie) informed the 25 bays, portico and glass roof. The [shaft](https://commons.wikimedia.org/wiki/File:Bourse_de_commerce._Colonne_M%C3%A9dicis_01.jpg) and [crown](https://commons.wikimedia.org/wiki/File:Bourse_de_commerce._Colonne_M%C3%A9dicis_06.jpg) views dated 21 July 2026 helped resolve the column.
- **République.** The [City of Paris history](https://www.paris.fr/pages/1-lieu-3-histoires-la-place-de-la-republique-33595), [August 2025 elevation](https://commons.wikimedia.org/wiki/File:Paris,_Place_de_la_R%C3%A9publique,_Monument_%C3%A0_la_R%C3%A9publique.jpg) and [lion detail](https://commons.wikimedia.org/wiki/File:Lion_R%C3%A9publique.jpg) guided the pose, the olive branch, the three seated figures, the lion, ballot box and twelve panels. Faces, folds and relief scenes are modelled interpretations. The square retains the mapped tree positions.

[Photometric preparation](../../tools/paris_cite_photometry.py) corrects the perspective of small architectural samples. The four 768 × 768 layers in `cite.ikf` store derived lightness variations and slopes. They come from the [chapel stone, October 2025](https://panoramax.ign.fr/#pic=6fb35b34-7b01-4568-95eb-b63954343ea3), [bronze, July 2025](https://panoramax.ign.fr/#pic=b24709b5-08cd-4eca-ab52-f28c92b53a9c) and [two portico details, May 2025](https://panoramax.ign.fr/#pic=55db77bd-afc3-43ff-92e7-42546f48251d). The game contains no full panoramas. See the [credits and licences](../../assets/paris/NOTICE.txt). The reconstruction combines measured profiles with parametric geometry. It does not claim to be a complete photogrammetric survey of the buildings or their interiors.

## Rebuild and verify

The offline builder only needs the stored controls, the Paris preparation environment and the previous four district patches in order. The three new patches replace seven 128 m ground tiles. Two Halles tiles and two blocks of the old rotunda require the immediately preceding payload counts and lengths. Grounds retain their footprint and the two structure blocks replace the whole former building.

```sh
python3 tools/paris_cite.py --root assets/paris --output build/cite
for site in chapelle republique bourse
do
    cmp assets/paris/$site.ikh build/cite/$site.ikh
done
```

To repeat the source fits, use the [Paris data cache](../../tools/paris_fetch.py) with the three named LiDAR tiles in its `lidar` directory and the BD TOPO building layer. Use the same NumPy, Shapely, SciPy, laspy, lazrs, Pillow and Paris readers as for [phase 3](../v59/coeur.md). Place the original Panoramax images [sc41.jpg](https://panoramax.ign.fr/api/pictures/6fb35b34-7b01-4568-95eb-b63954343ea3/hd.jpg), [rep167.jpg](https://panoramax.ign.fr/api/pictures/b24709b5-08cd-4eca-ab52-f28c92b53a9c/hd.jpg) and [bourse322.jpg](https://panoramax.ign.fr/api/pictures/55db77bd-afc3-43ff-92e7-42546f48251d/hd.jpg) in `build/cite/photos`. The two readers verify their input hashes.

```sh
python3 tools/paris_cite_survey.py --output build/cite/paris_cite.json
cmp tools/paris_cite.json build/cite/paris_cite.json
python3 tools/paris_cite_photometry.py build/cite/photos --output build/cite/cite.ikf
cmp assets/paris/cite.ikf build/cite/cite.ikf
```

The [flight controller](../../src/cite_course.hpp) commands the Acro model at 480 Hz with eight ticks per frame. The camera follows the aircraft at an 8° mount angle and 78° field of view. Full input, position, velocity and attitude traces can be checked against the [CPU flight](../../tests/cite.cpp). Contacts, traffic and pedestrian activity stay enabled throughout the 3,175 m route.

```sh
cmake --build build --target cite_test
build/cite_test --trace build/cite/flight.csv
python3 -m unittest discover -s tests -p 'test_paris_*.py'
```

For the hardware pass, see the [Codex relay](../v16/relais-780m.md). The visible tour and timed offscreen flight are separate requests. To inspect an existing pair, substitute the timestamp and request ID from each report.

```sh
python3 tools/verifier_halles.py --visite-cite runs/cite-visite-TIMESTAMP.txt runs/reference-cite-REQUEST.csv
python3 tools/verifier_halles.py --cite runs/cite-texture-TIMESTAMP.txt runs/reference-cite-REQUEST.csv
```

## Validation · 23 December 2026

The 0.21 audit had one hit in thirteen transects across the chapel roof, spire and the Republic monument. All thirteen now hit the rebuilt obstacles. The 80 original transects were replayed. Exactly twelve contact decisions changed relative to the build after the Carrousel repair. The new tests also cover both open porches, the doors, the palace passage, the column, the lion, the olive branch, all three starts and 100 radial samples across the annular gutter. The pedestrian check covers 46,606 positions on the Paris loops with a maximum vertical error of 17.53 mm. The three forecourts add 154 walkers on 21 loops.

A first full run found an outdated launch count and coincident triangles on the central stone of the Republic garland. The final archive uses one central stone and continuous modillions. The recorded full-screen tour preceded this small decorative correction. Its input and position trace matches the final build byte for byte. All 59 CTest cases and 72 Python tests passed on the corrected build. The four materials, three geometry archives and fitted controls were rebuilt and compared byte for byte. The 34 SPIR-V modules validated offline and the 52 Linux asset hashes matched.

### ThinkPad · AMD Radeon 780M Graphics (RADV PHOENIX)

The game checked the active Vulkan physical device on Wayland at startup, before the run and after the final wait. Both passes used 1920 × 1200, the Medium dynamic preset, 4× MSAA, TAA, traffic, daytime and clear weather, with a 60 fps cap. A 72-frame warm-up precedes the flight.

- **Visible tour** `9d5d2f6502f0e481022e9d8b`. The game was full-screen and had keyboard focus for 15,300 of 15,300 frames. Timing was disabled.
- **Timed offscreen pass** `246c726f8746ff1a4ac4ef17`. The same 15,300 samples matched the CPU flight. Host intervals include simulation, command submission, waits and the limiter. There is no swapchain presentation or hardware timestamp query in this result.

| Segment | Frames | Mean fps | p99 ms | Max ms | Over 20 ms | Minimum scene / reflections |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Entire flight | 15,300 | 59.64 | 18.79 | 24.20 | 48 | 90% / 90% |
| Sainte-Chapelle | 3,075 | 59.47 | 19.30 | 22.58 | 12 | 90% / 90% |
| Seine and Rivoli | 2,391 | 59.54 | 19.28 | 24.20 | 17 | 90% / 90% |
| Bourse and Médicis | 3,293 | 59.40 | 19.23 | 23.60 | 16 | 100% / 90% |
| Nelson-Mandela | 535 | 59.70 | 19.12 | 21.10 | 1 | 100% / 90% |
| Rue de Turbigo | 3,572 | 59.96 | 16.79 | 18.00 | 0 | 100% / 90% |
| République | 2,434 | 59.78 | 17.88 | 20.84 | 2 | 100% / 100% |

The scene rendered at full resolution for 13,696 frames and at 90% for 1,604 frames, in two intervals around the spire and river crossing. The two longest sequences above 20 ms span ten frames each, at 67.82–67.97 s near the Seine and 137.15–137.30 s over the glass roof. Frame 4076 at 67.95 s took 24.203 ms. The host spent 5.437 ms preparing and submitting the frame, including 0.136 ms for the flight update, then 18.765 ms waiting for completion. These counters cannot identify an individual shader or isolate its cost. Twenty-three intervals exceeded 1000/48 ms.

### Full-screen regression routes

Request `cd16973f5147aaf21b2d6fcb` ran each of the two established Paris routes once on the same Radeon, in Vulkan with TAA, 4× MSAA, variable weather and the dynamic Medium profile. The scene and reflections stayed at 100% in both runs.

| Route | Frames | Mean fps | p99 ms | Max ms | Over 17 ms | Over 20 ms | Median work ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Rivoli | 1,800 | 59.99 | 16.70 | 16.81 | 0 | 0 | 13.34 |
| Seine | 1,800 | 59.99 | 16.72 | 17.43 | 2 | 0 | 12.44 |

The worst interval on the new Acro route did not occur on the existing Seine route. Camera paths, frame counts and presentation modes differ. These single passes cannot establish the cause of the spike or a sustained speed change across releases.

### Local replay and comparison

Open `captures/cite-022/index.html` in the development workspace. The local page includes the 16-chapter flight, a moving map from BD TOPO, 27 pairs of matched views, 37 additional angles and a plot of the slowest frame in each quarter of a second. The map uses the projected path for its highlighted section and the full 3D distance for the counter. The reported height uses the Paris IGN69 offset. Links at 67.95 and 137.15 s include two seconds of lead-in.

The replay uses the checked Acro samples and the in-game motor sound. It was rendered separately on the Radeon 780M under Vulkan, at a fixed 1920 × 1200 with 4× MSAA and TAA on the corrected scene. Its 60 fps encoding describes playback only. A 1280 × 800 copy retains the same chapters and audio. The comparison plate in this note uses the same camera and light for each pair. The two films, full gallery and instrumented traces stay in the local evidence directory.
