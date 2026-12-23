# Du Luxembourg au Palais-Royal · 0.22.0-dev · phase 5

Le vol commence au bord du grand bassin du Luxembourg. Après un tour des voiliers, le drone descend le Quartier latin, approche l’archange de la fontaine Saint-Michel et suit la Seine jusqu’au Louvre. Il passe sous le porche de Saint-Germain-l’Auxerrois, remonte vers l’horloge et rejoint les colonnes de Buren. La dernière traversée de la galerie d’Orléans débouche sur le jardin du Palais-Royal.

Sur le ThinkPad de test, lance `./jouer.sh --vulkan --visite-rives`. La visite FPV dure **4 min 55**. Laisse la fenêtre du jeu visible. Pour interrompre la visite, clique dans le jeu et appuie sur **Échap**.

Pour piloter, ouvre **Vol → Paris → Vol libre** puis la carte avec **M**. Les départs 1 à 25 conservent leurs numéros. La commande `./jouer.sh --vulkan --medium --paris 26` démarre directement à la fontaine. Remplace 26 par le numéro de ton choix.

| Départ | Repère dans la visite | À essayer en vol libre |
| --- | --- | --- |
| **30 · Jardin du Luxembourg** | 0 min 00 | Suis la margelle octogonale depuis le sud. Franchis le jet au-dessus de la vasque. |
| **26 · Fontaine Saint-Michel** | 1 min 22 | Longe les deux chimères et les cascades, puis remonte face à la niche jusqu’aux quatre Vertus. |
| **27 · Saint-Germain-l’Auxerrois** | 2 min 44 | Entre sous l’arc central et ressors sur le côté au-dessus de la grille. Les portes restent closes. |
| **28 · Palais-Royal · Colonnes** | 3 min 59 | Vise un intervalle entre les hautes colonnes, puis traverse le péristyle. |
| **29 · Palais-Royal · Bassin** | 4 min 29 | Repère les fontaines de Pol Bury dans la galerie et contourne le bassin rond, côté jardin. |

![Au même cadrage, le Luxembourg, la fontaine, l’église et le Palais-Royal avant et après les travaux](comparaison.webp)

> The comparisons, probe counts and timings below document the original district build. See the [subsequent sculpture work and new hardware checks](sculptures.md) for the current figures.

## Survey and visual references

The [survey reader](../../tools/paris_rives_survey.py) verifies the four source hashes before processing IGN LiDAR HD points in Lambert-93 / IGN69. Download the original strips [0651_6861](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0651_6861_PTS_LAMB93_IGN69.copc.laz), [0651_6862](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0651_6862_PTS_LAMB93_IGN69.copc.laz), [0651_6863](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0651_6863_PTS_LAMB93_IGN69.copc.laz), [0651_6864](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0651_6864_PTS_LAMB93_IGN69.copc.laz) from the IGN distribution. The game uses X = E − 647900, Z = 6862100 − N and Y = H − 26.9, in metres. The [saved controls](../../tools/paris_rives.json) include the BD TOPO polygons and local fits. The counts below refer to entire site windows, including neighbours, roads and vegetation. They are not counts of samples on each sculpture.

| Survey window | Returns | How the observations were used |
| --- | ---: | --- |
| Luxembourg | 747,284 | The 2,273.45 m² BD TOPO outline defines the eight sides. The apron fit uses 10,699 ground returns. Only 39 returns fall within 21 m of the centre. Eleven high returns constrain the bowl rim at Y = 19.999 m. The water surface is inferred from the apron. |
| Saint-Michel | 238,096 | A ground plane from 1,948 samples sets the steps. The opening, crest and two separate chimera positions guide the façade and its collision surfaces. |
| Saint-Germain-l’Auxerrois and former town hall | 706,924 | The nave ridge fit uses 3,131 points with 77 mm median absolute residual. The former town hall ridge uses a separate 819-point fit at Y = 36.29 m. The bell tower on the square reaches Y = 47.686 m. |
| Palais-Royal | 2,138,010 | The garden basin is circular. A fit to 362 rim returns yields a 12.786 m radius. The BD TOPO water outline is generalised. The 3.19 m grid and two height profiles position 20 × 13 columns in the cour d’honneur. |

The four windows contain **3,830,314 returns** in total. Photographs informed hand-built models and materials. The small figures and decorations are interpretations. The archives contain no source photographs or image-derived dense mesh.

- **Luxembourg** · The [July 2026 garden view](https://commons.wikimedia.org/wiki/File%3AJardin_du_Luxembourg%2C_Paris_%2820260719-P1270410%29.jpg), [pool and palms](https://commons.wikimedia.org/wiki/File%3ALuxembourg_Garden_Pool.jpg) and [2011 detail of the central group](https://commons.wikimedia.org/wiki/File:Enfants_supportant_une_vasque,_Jardin_du_Luxembourg,_Paris_2011.jpg) support the layout of the basin, chairs, planters and nine model sailboats. The boats are fixed. Water and jets animate. The existing palace remains in place.
- **Fontaine Saint-Michel** · The [City of Paris restoration account](https://www.paris.fr/pages/la-fontaine-saint-michel-comme-neuve-36203), [front elevation](https://commons.wikimedia.org/wiki/File%3AFontaine_Saint-Michel_in_Paris.jpg), [archangel](https://commons.wikimedia.org/wiki/File%3AP1080345_France%2C_Paris%2C_d%C3%A9tail_de_la_fontaine_de_la_Place_Saint-Michel%3B_on_y_voit_la_statue_de_saint_Michel_terrassant_le_Diable_%C5%93uvre_de_Francisque-Joseph_Duret%2C_encadr%C3%A9e_de_deux_dragons_cracheurs_d%27eau._%285629734484%29.jpg) and [chimera](https://commons.wikimedia.org/wiki/File%3AFountainstmichel.jpg) guided the niche, inscription, wings, four virtues, tiers and bronze. Fine carving is simplified.
- **Place du Louvre** · The [parish guide](https://saintgermainlauxerrois.fr/plan-1/), [2025 exterior](https://commons.wikimedia.org/wiki/File%3A%C3%89glise_Saint_Germain_Auxerrois_-_Paris_I_%28FR75%29_-_2025-03-08_-_1.jpg), [vaults](https://commons.wikimedia.org/wiki/File%3AVo%C3%BBtes_du_porche_de_l%27%C3%A9glise_Saint-Germain-l%27Auxerrois_de_Paris.jpg), [street panorama](https://panoramax.ign.fr/api/pictures/e9016244-6d59-42b4-a5bd-5cef3a95f8a8/hd.jpg) and [municipal history](https://www.paris.fr/pages/a-l-ex-mairie-du-1er-une-histoire-tourmentee-et-un-resultat-conteste-32220) informed the open porch, portal and six jamb figures, rose, clock and former town hall. The church interior and rear municipal wings are outside this reconstruction.
- **Palais-Royal** · The [2024 view of Les Deux Plateaux](https://commons.wikimedia.org/wiki/File%3AParis_-_Palais-Royal_-_colonnes_de_Buren_2024.jpg), [galerie d’Orléans](https://commons.wikimedia.org/wiki/File%3AParis_Palais_Royal_Galerie_d%27Orl%C3%A9ans_181.jpg), [peristyle](https://commons.wikimedia.org/wiki/File%3ADOMAINE_NATIONAL_DU_PALAIS-ROYAL-Pierre-Fran%C3%A7ois-L%C3%A9onard_Fontaine-_la_galerie_d%E2%80%99Orl%C3%A9ans.jpg) and [garden basin](https://commons.wikimedia.org/wiki/File%3ABassin_du_jardin_du_Palais_Royal_%C3%A0_Paris.JPG) informed the columns, paired arcades and two groups of nine spheres. The steel uses approximate sky reflections. Stripe filtering preserves the black and white pattern at close range and averages it in the distance.

## Reproducing the geometry

Use the [Paris preparation environment](../v59/coeur.md), including NumPy, Shapely, SciPy, Pillow, laspy, lazrs and the Paris vector readers. The installation order is the four earlier districts, the three [phase 4 patches](../v60/cite.md), then Saint-Michel, Auxerrois, Palais-Royal and Luxembourg. The [builder](../../tools/paris_rives.py) stages all four archives before installation. It replaces 11 complete 128 m terrain tiles and adds 87 blocks. Graphics and collision queries load the same patch sequence. Rebuild the indirect lighting after changing the geometry.

```sh
python3 tools/paris_rives.py --root assets/paris --output build/rives
for site in michel auxerrois royal luxembourg
do
    cmp assets/paris/$site.ikh build/rives/$site.ikh
done
cmake --build build --target ikaros_indirect ikaros_gpu rives_test
build/rives_test --trace build/rives/flight.csv
python3 -m unittest discover -s tests -p 'test_paris_*.py'
```

The previous commands use the saved controls. To reproduce the fit, place the named original COPC LAZ files in the [Paris data cache](../../tools/paris_fetch.py) under `lidar/`. The BD TOPO building and water layers must be available. The photo references are not required to run the builder.

```sh
python3 tools/paris_rives_survey.py --output build/rives/paris_rives.json
cmp tools/paris_rives.json build/rives/paris_rives.json
```

## Validation · 23 December 2026

The [Acro controller](../../src/rives_course.hpp) commands thrust and rates. It advances the physics model at 480 Hz for **141,600 ticks**, covering **3,191.67 m** in 17,700 samples. The [installed-tile checks](../../tests/rives.cpp) include 39 transects in both directions. The three centre lines from the 0.21 Luxembourg audit were clear. In phase 5 the line at Y = 20 m hits the stone bowl. Lines at 20.18, 23 and 26 m pass through clear air or spray. Both garden pools report water and reject landing.

The Paris population now includes 164 additional pedestrians on 18 paths. Checks sampled 57,175 positions across Paris and found less than 18 mm of vertical mismatch to the walking surface. The launch map separates neighbouring pins at overview scale while retaining the actual launch positions at both zoom levels.

The second survey run and all four rebuilt archives matched byte for byte. All 60 CTest checks, 79 Python tests, 34 offline SPIR-V validations and 56 package checksums passed. CPU and offline checks do not measure Radeon performance.

The [Codex relay](../v16/relais-780m.md) accepts separate requests for a visible tour and a timed offscreen pass. Use the resulting filenames to verify the two reports independently.

```sh
python3 tools/verifier_halles.py --visite-rives runs/rives-visite-TIMESTAMP.txt runs/reference-rives-REQUEST.csv
python3 tools/verifier_halles.py --rives runs/rives-texture-TIMESTAMP.txt runs/reference-rives-REQUEST.csv
```

### Radeon 780M · Vulkan / RADV · 1920 × 1200

The game checked the active **AMD Radeon 780M Graphics (RADV PHOENIX)** at startup, before the flight and after submission on Wayland. The two flights used the Medium profile with a 60 fps cap, 4× MSAA, temporal AA and live traffic. The same 17,700 samples were checked against the Acro reference. The verification reads the selected device and rejects software renderers.

- **Visible tour** `254a1ffa68f6c46523831707` ran in full screen with focus on 17,700 frames. No timing data was collected on this pass.
- **Timed pass** `859a046328c1c5d4097e247b` rendered the same route to a Vulkan texture without screen presentation or recording. Intervals include simulation, rendering work, waiting and the limiter. They are host frame intervals and do not measure display latency or isolated GPU time.

| Sector | Frames | Mean fps | p99 ms | Maximum ms | Over 20 ms | Minimum scene / reflections |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Full flight | 17,700 | 59.26 | 19.76 | 25.13 | 136 | 90% / 90% |
| Luxembourg | 2,421 | 59.62 | 18.87 | 21.89 | 11 | 100% / 100% |
| Latin Quarter | 2,515 | 58.53 | 20.62 | 25.13 | 42 | 90% / 90% |
| Saint-Michel | 1,869 | 59.92 | 17.03 | 19.31 | 0 | 90% / 90% |
| Seine and Louvre | 3,029 | 58.77 | 20.08 | 23.92 | 34 | 90% / 90% |
| Saint-Germain-l’Auxerrois | 2,906 | 59.17 | 19.58 | 21.63 | 16 | 90% / 90% |
| Rue de Rivoli | 1,609 | 59.38 | 19.94 | 22.16 | 15 | 90% / 90% |
| Courtyard and gallery | 1,776 | 59.92 | 17.39 | 18.86 | 0 | 90% / 90% |
| Palais-Royal garden | 1,575 | 59.41 | 20.07 | 21.61 | 18 | 100% / 100% |

The longest interval occurred at 75.13 s in `latin`. The per-frame scene scales were 8,705 at 100%, 8,995 at 90%. The reflection scales were 6,205 at 100%, 11,495 at 90%. The 90% scene scale was used in three intervals, approximately 63–92 s, 123–138 s and 151–258 s. The longest sequence over 20 ms lasted ten frames. Saint-Michel and the courtyard with the gallery had no frames over that threshold. A single run describes that flight, without establishing a performance change against a different itinerary.

### Full-screen regression routes

Request `75215674b425c8b80b1a13be` ran each established route once with the same renderer, profile and resolution. Mean fps is 1,000 divided by the mean frame interval. The 99th percentile uses linear interpolation.

| Route | Frames | Mean fps | p99 ms | Maximum ms | Over 17 ms | Over 20 ms | Minimum scene / reflections |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Rivoli | 1,800 | 59.99 | 16.70 | 17.55 | 1 | 0 | 100% / 100% |
| Seine | 1,800 | 59.99 | 16.72 | 16.92 | 0 | 0 | 100% / 100% |

### Images and scope

The stills include 39 before/after pairs and 38 additional views. Each pair uses the same camera, simulation time, field of view, lighting and 100% resolution. The comparison above uses four of those pairs. The local video is an untimed 60 fps replay with simulated aircraft audio. It uses the same flight trace at fixed full resolution. The time series in the local viewer comes from the separate timed pass.
