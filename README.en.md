# IKAROS · Last train

[Français](README.md) · **English** &nbsp; | &nbsp; [Quick start](#quick-start) · [Time trials](#time-trials-in-paris-and-perth) · [Vulkan](#vulkan-controls) · [FPV & Acro](#fpv-freestyle--acro) · [Steam Deck](#steam-deck) · [Linux compatibility](#linux-compatibility) · [Controls](#controls) · [Xbox](#experimental-xbox-support) · [Credits](#credits-and-licenses)

**FPV drone simulator for Linux** · C++20 · SDL3 · Vulkan and OpenGL · Paris, Perth and Val d’Or

**[0.70.0-rc.1 · Linux x86-64 preview](https://github.com/Nide96/IKAROS/releases/tag/v0.70.0-rc.1)** · [**Free preview on itch.io**](https://nide25.itch.io/ikaros) · [Install](#play-without-compiling) · [Build](#build-from-source) · [Stable release](https://github.com/Nide96/IKAROS/releases/latest)

[![A Line 2 train on the elevated tracks above Barbès at sunset](docs/metro/images/viaduc.jpg)](docs/metro/README.en.md)

**Six metres behind the train, from Barbès to La Chapelle.** Keep the rear cab in frame as another train rounds the bend. Start braking before the gap closes at the next station. You have 83 seconds to hold the shot.

| From the home screen | First move |
| --- | --- |
| **M** · Follow line 2 | Fly above the viaduct in Sport mode with Vulkan. Press **Space** on the results screen to replay your best run. |
| **I** · Discover Iéna | Learn to fly under the bridge in GPS mode. |
| **V** · Plan my flight | Look up your street, pick a launch point and check clearance. |

Paris grows from **53.81 to 62.85 km²**. Visit Cirque d’Hiver, the main hall at Gare de Lyon, Place Gambetta and the streets around Jules Joffrin. Search 5,358 streets and 90 landmarks or pick one of **95 numbered launch sites**. The pilot passport tracks **74 challenges** across the game.

[**Flight guide · Four districts, scoring and replay**](docs/metro/README.en.md) · [Measurements and limitations](docs/metro/README.en.md#performance-and-limitations) · [Changes since 0.67.0](docs/metro/CHANGES.md#english)

*Game screenshot from 0.69.2-dev. © IGN · Ville de Paris / Immergis · © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) · ODbL 1.0 · © 2026 Codriver / 9570-6198 Québec inc. ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). [Credits](CREDITS.md).*

<details>
<summary>0.67.0 · In the drone’s wake</summary>

## [0.67.0 · In the drone’s wake](docs/v154/README.en.md)

**Linux x86-64** · [Flight guide](docs/v154/README.en.md) · [Performance and limitations](docs/v154/README.en.md#performance-and-limitations) · [FPV replay](docs/v154/README.en.md#see-why-you-missed-a-gate)

Line up with either arch at Pont d’Iéna in GPS mode. Switch to Sport FPV and aim for **8.2 seconds** to earn gold. Miss a gate? Step back through the flight a quarter of a second at a time to check your inputs. At the finish, the results compare your run with your personal best and suggest a sector to practise.

| Iéna · Following a barge’s wake | Vert-Galant · Banking in FPV |
| :---: | :---: |
| [![A barge trails two lines of foam below the Eiffel Tower](docs/v154/images/sillage.jpg)](docs/v154/images/sillage.jpg) | [![The drone banks towards a blue ring at Vert-Galant](docs/v154/images/vert-galant.jpg)](docs/v154/images/vert-galant.jpg) |

- **First flight** · Press **I** on the home screen for **Discover Iéna**. Press **Space**, climb to 2 m and follow the guide. **F4** starts the time trial at the bridge.
- **Vulkan free flight** · In an external view, hover low over the river, slide sideways and climb. The wash from all four rotors follows the drone and fades out above 3.5 m.
- **Full course** · Press **C** on the home screen for the time trials. Select **Paris → Tuileries to Notre-Dame**, then press **Enter** and **Space**. Keep the instruments visible to read **ALT. SEINE** and press **F9** to show FPS in Vulkan.

*The 0.67 footage and performance measurements come from development build 0.67.0-dev. Performance depends on the route and hardware.*

© IGN · Immergis / Ville de Paris · © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) · © 2026 Codriver / 9570-6198 Québec inc. ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). [Map credits](CREDITS.md) · [Adapted data](assets/paris/NOTICE.txt) · [ODbL](assets/paris/)

</details>

<details>
<summary>0.62.1 film and guide · Tuileries to Notre-Dame</summary>

## Tuileries to Notre-Dame · 0.62.1

**2,021 m · 12 gates · 3 sectors**. Follow the murals through the tunnel, brake at the Louvre and turn right over the Seine. Stay low under three bridges, then climb through the gold ring in front of Notre-Dame.

| Tuileries Tunnel · Free flight | Notre-Dame · Final gate |
| :---: | :---: |
| [![A runner passes the colourful murals in the Tuileries Tunnel](docs/v147/images/tunnel.jpg)](docs/v147/images/tunnel.jpg) | [![FPV approach to the final ring above the square outside Notre-Dame](docs/v147/images/arrivee.jpg)](docs/v147/images/arrivee.jpg) |

From the home screen, press **C** and select **Paris → Tuileries to Notre-Dame**. Confirm with **Enter**, then press **Space** to fly. From source, `./jouer.sh --cathedrale` opens the flight plan with the full course selected.

[**0.62.1 film · Assisted flight · 2 min 04 · 720p60**](https://github.com/Nide96/IKAROS/releases/download/v0.62.1/IKAROS-Tuileries-Notre-Dame.mp4) · [Assemble the film from source](docs/v147/film/README.md) · [**Flight guide and six screenshots**](docs/v147/README.en.md) · [Practice in the tunnel](docs/v147/README.en.md#practice-in-the-tunnel)

© IGN · Immergis / Ville de Paris · © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) · © 2026 Codriver / 9570-6198 Québec inc. ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). [Map credits](CREDITS.md) · [Adapted data](assets/paris/NOTICE.txt) · [ODbL](assets/paris/)

</details>

<details>
<summary>Earlier development builds · 0.62 and 0.61</summary>

**0.62-dev · The Seine** · [Low flight over the river (FR)](docs/v146/README.md). Try Discover Iéna at blue hour to see the lit portholes and reflections, then fly the Tuileries tunnel and approach Notre-Dame’s three portals in Vulkan.

**0.61-dev · Paris** · [21,021 façades on 2,916 streets](docs/v145/README.md). Of 11,021 additions, 8,057 have their midpoint inside the flight boundary. In My street, press **N** and search for Boulevard Pereire, Rue Legendre or Rue Jouffroy d’Abbans.

</details>

## Along the Seine · What’s new in 0.54

Version 0.54 added 35 sites, bringing the Paris total to **94 launch sites**. Start at **60 · Port des Invalides** to skim past the barges, **73 · Pont Neuf** for the lower path or **92 · Pont Cardinet** to chase a train. The first-person camera is steadier in GPS and reflections hold their shape under bridges.

[![Riverside walks, boats, tunnels and birds on the Seine](docs/after-050/quais.webp)](docs/after-050/README.en.md)

[All 35 new launch sites, map fixes and performance notes](docs/after-050/README.en.md) · [DJI controller setup](docs/after-050/README.en.md#flying-with-a-dji-controller-on-linux) · [Credits](CREDITS.md#paris-et-radiocommandes-051-à-054)

**Flying with a DJI RC-N3?** Open **Radio → USB diagnostics** in the launcher. The first flight was verified with a physical RC-N3 on Linux from a source build. RC-N1, RC-N2 and FPV 2/3 support is experimental. Flatpak does not expose RC-N serial ports by default.

## Opening cinematic · 1 min 18 s

https://github.com/user-attachments/assets/aea7eb09-86b1-412f-b3ef-9453e422402b

**[Download the film in 720p](https://github.com/Nide96/IKAROS/releases/download/v0.50.0-rc.1/IKAROS-The-First-Flight-720p.mp4)** · MP4 · 53.3 MB · [Film credits](docs/v116/CREDITS.md)

Fly from the lake at Val d’Or to Galerie Colbert in Paris via Elizabeth Quay in Perth. Press **F7** or **L1 / LB** on the home screen to replay the cinematic.

**Could you find Passage du Grand-Cerf from a single photo?** Press **D** for **Photo challenges**, then choose **Paris Mystery**. You can also take off from a street of your choice, follow a train out of Saint-Lazare or race under the glass roofs of Paris. The [pilot passport](#choose-an-activity) tracks **74 challenges**, including 50 locations to photograph.

## Paris, entre ciel et verre · IKAROS 0.40.0

<p align="center">
  <a href="https://github.com/Nide96/IKAROS/releases/download/v0.40.0/IKAROS-Paris-Entre-ciel-et-verre.mp4">
    <picture>
      <source media="(prefers-reduced-motion: reduce)" srcset="docs/media/paris-040/entre-ciel-et-verre.jpg">
      <img src="docs/media/paris-040/vol.webp" width="100%" alt="Paris, entre ciel et verre. Fly from the Eiffel Tower into the covered arcades. Download the full film.">
    </picture>
  </a>
  <br>
  <a href="https://github.com/Nide96/IKAROS/releases/download/v0.40.0/IKAROS-Paris-Entre-ciel-et-verre.mp4"><strong>↓ Download the gameplay trailer</strong></a> &nbsp;·&nbsp; 5 min · MP4 · 720p · 97.4 MB
</p>

Cruise above Paris in GPS mode, chase the 2 CV in Sport and switch to Acro for a roll in front of the Eiffel Tower. At **02:32**, fly through seven covered arcades, from Grand-Cerf to Prado.

Scripted flights in IKAROS · Radeon 780M · Vulkan · [Credits](CREDITS.md)

### Inside the covered passages of Paris

Launch at **47 · Panoramas**. Fly past Stern, cross Boulevard Montmartre and enter **Jouffroy**. Turn left at the Hôtel Chopin, descend over the stairs and turn right by the bookshop. Cross Rue de la Grange-Batelière to reach **Verdeau**.

In 0.54, Paris had **94 preset sites** across **53.81 km²** and **17 time trials**. The [11 arcade sprints](#time-trials-in-paris-and-perth) take you under glass roofs, past shop windows and around the sharp turn beneath the Prado dome.

- **Plan a flight.** From the flight plan (**P**), click the [map thumbnail](docs/v103/plan-de-vol.png) on the right or press **M**. On the [full map](docs/v103/carte-de-vol.png), use **Ctrl + F** to find a site or trial, then choose a free flight or a timed run. Press **Space** to take off.
- **Explore on your own.** Start at **44 · Canal Saint-Martin** to follow the locks or **56 · Montorgueil** to explore the shopping district. At **21 · Les Halles**, fly down into the courtyard under the Canopée.
- **Follow a train.** Twelve trains now leave and return to platforms at Gare du Nord, Gare de l’Est, Saint-Lazare, Montparnasse and Austerlitz. Each follows a local route. At Saint-Lazare, the tracks have been extended by up to 460 m.

| 48 · Jouffroy | 51 · Colbert | 55 · Prado |
| :---: | :---: | :---: |
| [![48 · Passage Jouffroy · Beneath the clock and the glass roof](docs/media/paris-040/jouffroy-nef.webp)](docs/media/paris-040/jouffroy-nef.webp) | [![51 · Galerie Colbert · The statue in the centre of the rotunda](docs/media/paris-040/colbert-rotonde.webp)](docs/media/paris-040/colbert-rotonde.webp) | [![55 · Passage du Prado · The turn beneath the dome](docs/media/paris-040/prado-rotonde.webp)](docs/media/paris-040/prado-rotonde.webp) |

[45 · Grand-Cerf](docs/media/paris-040/cerf-nef.webp) · **[15 in-game screenshots with launch numbers](docs/media/paris-040/README.en.md)**

<details>
<summary>Explore the 0.31.0 gallery · Paris at street level</summary>

## Paris at street level · IKAROS 0.31.0

[![Châtelet at sunset with the theatre and the Fontaine du Palmier](docs/media/paris-031/chatelet.webp)](docs/media/paris-031/README.md)

Take off at **Les Halles** and glide beneath the Canopée. On Rue de Bretagne, shoppers stop by the market stalls. Follow the cyclists towards Saint-Paul, then look for the narrow gateways into the village courtyards.

| Rue François-Miron | Place des Vosges | Morland and the Seine |
| :---: | :---: | :---: |
| [![Half-timbered houses](docs/media/paris-031/miron.webp)](docs/media/paris-031/miron.webp) | [![Arcades and the gardens of Square Louis-XIII](docs/media/paris-031/vosges.webp)](docs/media/paris-031/vosges.webp) | [![Morland tower and courtyards](docs/media/paris-031/morland.webp)](docs/media/paris-031/morland.webp) |

Fly across **Place des Vosges** from Rue des Francs-Bourgeois to Rue du Pas-de-la-Mule. Both ends are open again. You can also follow Rue Éginhard through the arch between Rue Saint-Paul and Rue Charlemagne.

**[12 in-game screenshots](docs/media/paris-031/README.md)** · [Les Halles and Châtelet](docs/v79/README.md) · [Le Marais](docs/v80/README.md) · [Rivoli to the Seine](docs/v81/README.md)

</details>

<details>
<summary>Watch the 0.30.0 film · Paris at three speeds</summary>

## Paris at three speeds · IKAROS 0.30.0

Fly from Place du Tertre to the Austerlitz viaduct. Climb above Montmartre in GPS mode, follow a cyclist in Sport, then thread the Louvre arches in FPV Acro.

<p align="center">
  <a href="docs/media/paris-030/README.en.md">
    <picture>
      <source media="(prefers-reduced-motion: reduce)" srcset="docs/media/paris-030/images/sacre-coeur.webp">
      <img src="docs/media/paris-030/vol.webp" width="100%" alt="Ten clips from Paris at three speeds, from Montmartre to the Louvre arches and the Seine">
    </picture>
  </a>
</p>

**[Five-minute film · 1080p60](https://github.com/Nide96/IKAROS/releases/download/v0.30.0/IKAROS-030-Paris-a-trois-vitesses-1080p60.mp4)** · [Smaller download · 720p30](https://github.com/Nide96/IKAROS/releases/download/v0.30.0/IKAROS-030-Paris-a-trois-vitesses-720p30.mp4) · [20-second preview](docs/media/paris-030/IKAROS-030-Paris-a-trois-vitesses-20s.mp4?raw=1) · [34 screenshots and timecodes](docs/media/paris-030/README.en.md) · [Credits](CREDITS.md)

| 00:00 · GPS | 01:40 · Sport | 03:20 · FPV Acro |
| :---: | :---: | :---: |
| [![Sunset over Montmartre](docs/media/paris-030/vignettes/sacre-coeur.webp)](docs/media/paris-030/images/sacre-coeur.webp) | [![The tricolour 2 CV on the Champs-Élysées](docs/media/paris-030/vignettes/deuche.webp)](docs/media/paris-030/images/deuche.webp) | [![Approaching the Louvre arches](docs/media/paris-030/vignettes/guichets.webp)](docs/media/paris-030/images/guichets.webp) |

</details>

### Where to take off

- **[Paris](#flying-in-paris)** · 95 launch sites and about **62.85 km²** of free flight. Start at **42 · Sacré-Cœur** for the skyline, **43 · Place du Tertre** for sidewalk cafés or **40 · Nation** to explore the [extension from Bastille](docs/v63/paris-est.md).
- **[Perth](#flying-in-perth)** · Take off at Elizabeth Quay, fly under the [rebuilt pedestrian bridge](docs/v76/README.md) and follow walkers along the waterfront.
- **[Val d’Or](#free-flight)** · Return to the lake, both docks and the three rings. [Start-up](docs/v75/README.md) has been improved on all three maps.

### Since 0.22

[91,124 roofs](docs/v63/toitures.md) have been reworked, including distant scenery. IGN LiDAR HD and photographs guided reconstruction of the [landmarks](docs/v73/sommets.md), [22 crossings on the Seine](docs/v76/README.md), the [Champs-Élysées](docs/v77/README.md) and [eleven passages at the Louvre](docs/v78/README.md).

At street level, look for the [tricolour 2 CV](docs/v65/trajet.md), follow [traffic at the lights](docs/v69/README.md) and watch passengers board [trains and the metro](docs/v65/rail.md). The [launcher](#bilingual-launcher) defaults to clear skies and offers three Extreme presets at **110, 125 or 150%** with an independent frame rate limit. All [21 urban time trials](#time-trials-in-paris-and-perth) are also available under Vulkan.

<details>
<summary>Films and screenshots from releases 0.22 and 0.21</summary>

## Paris in one flight · IKAROS 0.22

Fly **9.89 km in 11 min 30 s** from the Luxembourg pond to the top of the République monument. Slip under the porch of the Sainte-Chapelle, skim the Carrousel skylight and dive beneath the Canopée at Les Halles. One take-off, in first-person view throughout.

<p align="center">
  <a href="docs/media/paris-022/README.en.md">
    <picture>
      <source media="(prefers-reduced-motion: reduce)" srcset="https://raw.githubusercontent.com/Nide96/IKAROS/715e7b5182d4021b3fbfe596bc866fef3d77fdc5/docs/media/paris-022/images/marianne.webp">
      <img src="docs/media/paris-022/vol-fpv.webp" width="100%" alt="Six glimpses of the FPV flight from the Saint-Michel fountain to Marianne, past the Sainte-Chapelle, the Bourse, Saint-Eustache and the Centre Pompidou">
    </picture>
  </a>
</p>

*Six moments from the 11 min 30 s flight in a 12-second preview. Open the preview to follow the route on the map.*

| Saint-Eustache | Centre Pompidou | Place de la République |
| :---: | :---: | :---: |
| [![The south façade of Saint-Eustache from the Nelson Mandela Garden](docs/media/paris-022/images/saint-eustache.webp)](docs/media/paris-022/README.en.md) | [![The red escalator above the Piazza at the Centre Pompidou](docs/media/paris-022/images/pompidou.webp)](docs/media/paris-022/README.en.md) | [![Marianne holding an olive branch at sunset](docs/media/paris-022/images/marianne.webp)](docs/media/paris-022/README.en.md) |

**[Route map, 40 game screenshots and reference photographs](docs/media/paris-022/README.en.md)** &nbsp; · &nbsp; [Before and after the sculpture update](docs/v61/sculptures.md)

**Fly it yourself.** In the launcher, choose **Paris → Free flight → 30 · Jardin du Luxembourg** to start by the pond. The ten sites added in 0.22, numbered **21–30**, let you explore the route in short hops.

## Paris à fleur de pierre · IKAROS 0.21

<p align="center">
  <a href="https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/paris-021/IKAROS-Paris-720p.mp4">
    <picture>
      <source media="(prefers-reduced-motion: reduce)" srcset="https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/paris-021/images/arc.webp">
      <img src="docs/media/paris-021/paris.webp" width="100%" alt="Simulated flight through the Arc de Triomphe, past the Louvre and Palais Garnier and on to the Eiffel Tower">
    </picture>
  </a>
</p>

**[Watch the film · 1 min 18 s](https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/paris-021/IKAROS-Paris-720p.mp4)** · MP4 720p · [All 18 stills](docs/media/paris-021/README.en.md) · [Reconstructing the Arc (FR)](docs/v54/README.md)

Fly under Pont d’Iéna, skim the Louvre Pyramid and follow the Rivoli arcades. At **00:40**, the camera turns towards the Arc de Triomphe for a close look at the four sculptural groups, friezes and winged figures.

| [![Le Départ des volontaires](docs/media/paris-021/images/volontaires.webp)](docs/media/paris-021/images/volontaires.webp) | [![Palais Garnier façade](docs/media/paris-021/images/garnier.webp)](docs/media/paris-021/images/garnier.webp) |
|:---|:---|
| `00:49` · Le Départ des volontaires | `00:27` · Palais Garnier façade |
| [![Arc de Triomphe from the Champs-Élysées](docs/media/paris-021/images/arc.webp)](docs/media/paris-021/images/arc.webp) | [![Eiffel Tower at blue hour](docs/media/paris-021/images/crepuscule.webp)](docs/media/paris-021/images/crepuscule.webp) |
| `00:42` · Arc de Triomphe from the Champs-Élysées | `01:09` · Eiffel Tower at blue hour |

**Fly the central arch yourself** in the launcher. Choose **Flight → Auto → Paris → Time trials → Triumphal dive**. To explore the sculptures at your own pace, choose **Free flight → 20 · Arc de Triomphe**. [Paris and Perth time trials](#time-trials-in-paris-and-perth).

<details>
<summary>Paris and Perth · 0.20 freestyle film and stills</summary>

<p align="center">
  <a href="https://github.com/Nide96/IKAROS/releases/download/v0.20.0-rc.1/IKAROS-0.20.0-rc.1-FPV-Paris-Perth.mp4">
    <picture>
      <source media="(prefers-reduced-motion: reduce)" srcset="https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/freestyle-020/images/perth-01-quay.webp">
      <img src="docs/media/freestyle-020/freestyle.webp" width="100%" alt="FPV at dusk. From a split-S over the Seine to a Matty flip at Elizabeth Quay. Download the film.">
    </picture>
  </a>
</p>

<p align="center">
  <strong>Paris → Perth &nbsp;·&nbsp; FPV Freestyle</strong><br>
  <a href="https://github.com/Nide96/IKAROS/releases/download/v0.20.0-rc.1/IKAROS-0.20.0-rc.1-FPV-Paris-Perth.mp4"><strong>↓ Download the film · 2 min 38 s</strong></a> <sub>MP4 · 1920 × 1200 · 60 fps · 301 MB</sub><br>
  <a href="docs/media/freestyle-020/README.en.md">All 16 stills</a> &nbsp;·&nbsp; <a href="https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/freestyle-020/freestyle.webp">Animated preview · 12 s</a> &nbsp;·&nbsp; <a href="#fpv-freestyle--acro">Replay the flight</a>
</p>

The flight opens with a half roll over the Seine, loops around Pont d’Iéna and dives to street level. In Perth, the drone flips in front of Elizabeth Quay Bridge and drops between the towers. The camera stays on board throughout.

| **Paris** | **Perth** |
|:---:|:---:|
| [![The Eiffel Tower at water level](docs/media/freestyle-020/images/paris-05-eiffel.webp)](docs/media/freestyle-020/images/paris-05-eiffel.webp) | [![Elizabeth Quay Bridge](docs/media/freestyle-020/images/perth-01-quay.webp)](docs/media/freestyle-020/images/perth-01-quay.webp) |
| `00:37` · The Eiffel Tower at water level | `01:14` · Elizabeth Quay Bridge |
| [![Pulling out at street level](docs/media/freestyle-020/images/paris-08-street.webp)](docs/media/freestyle-020/images/paris-08-street.webp) | [![Diving between the towers](docs/media/freestyle-020/images/perth-06-dive.webp)](docs/media/freestyle-020/images/perth-06-dive.webp) |
| `00:57` · Pulling out at street level | `02:04` · Diving between the towers |

</details>

<details>
<summary>From Val d’Or lake to the Eiffel Tower · 0.19 film</summary>

<p align="center">
  <strong>From Val d’Or to the Eiffel Tower</strong> &nbsp;·&nbsp; FPV / Acro / Sport<br>
  <a href="https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/flight-019/IKAROS-720p.mp4"><strong>↓ Download the film · 2 min 58 sec</strong></a> <sub>720p · 23.2 MB</sub> &nbsp;·&nbsp; <a href="docs/media/flight-019/README.en.md">25 Full HD screenshots</a> &nbsp;·&nbsp; <a href="https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/flight-019/vol.webp">Animated preview</a>
</p>

</details>

Fly the gates over Val d’Or, skim the water under Elizabeth Quay Bridge in Perth or follow the Seine to the Louvre. All three maps run offline with a keyboard or controller. The simulator is experimental, especially the Paris map.

</details>

## Paris and Perth streets in 0.21

Fly across the Louvre courtyard or follow the Elizabeth Quay footbridge. Pedestrians pick a place to stop, slow behind a group and make room for oncoming walkers. Pairs fall into single file through turns. Hover nearby to catch someone’s eye, then fly past fast and low to see them duck and raise an arm.

Cars follow closed circuits. Watch them turn around near East Terrace in Perth, or follow a van along Rue de Rivoli in Paris. Traffic stays in range as the game adjusts the level of detail.

Watch a crossing on Rue de Rivoli or just north of East Terrace. One car brakes at the light, the driver behind leaves a gap and both pull away once the pedestrian is across. Drivers on selected side roads also yield to through traffic. [Replay both crossings from above](docs/v47/priorites.html).

In Paris, choose **17 · Rivoli · Tuileries** with the Medium Vulkan preset. Drone collisions now follow each rider’s elbows, knees and moving pedals. In busy areas the game can split work on pedestrians, bicycles and scenery across up to five CPU threads. [Rivoli collision tests and measurements (FR)](docs/v49/README.md).

Follow the **58 riders on Rue de Rivoli**. They adjust their pace behind slower bikes and duck as the drone approaches. Watch drivers and pedestrians at unsignalled crossings, then visit the cafés by the Tuileries and at Elizabeth Quay. At the lake, hover over the grass and tilt the drone to see the downwash move. [Phase 6 locations and tests (FR)](docs/v50/README.md).

At **Elizabeth Quay**, cross the footbridge to the east bank. Eighteen people now walk between the trees and benches, shifting their weight and gesturing when they stop. The street view 26 seconds into the Perth demo also benefits from tighter culling of reflections and hidden façades. [Bridge checks and Radeon 780M results (FR)](docs/v50/perth.md).

On Rue de Rivoli, all 16 arcade ends now open onto the side streets. With **Vulkan**, fly beneath the arches, along the paths at Elizabeth Quay and over the jetties at Val d’Or. Stone, zinc and wood catch the sun differently. At low altitude, shadows follow cyclists, pedestrians and cars. A lighting pass at build time accounts for sky visibility and diffuse bounce from buildings and terrain. [PBR materials, shadows and lighting on all three maps (FR)](docs/v51/README.md).

In **FPV**, follow the balcony railings along Rue de Rivoli, then approach the trees in Perth and the chalet at Val d’Or. The temporal filter responds to thin lines and tree silhouettes blend between levels of detail. Medium uses a lighter reflection pass and prepares scenery in parallel. [Phase 9 flight stability and Seine cinema camera checks (FR)](docs/v52/README.md).

In **Paris**, fly under the Meurice arcades, turn out into a side street and climb past the balconies. The railings, shopfronts and roof windows now have depth. IGN LiDAR surveys and photographs guided the work on the rooftops, the Arc de Triomphe and La Madeleine. [Paris architecture, sources and checks (FR)](docs/v53/README.md).

To fly up to the **Arc de Triomphe**, choose **Paris → Free flight → 20 · Arc de Triomphe** in the launcher or, from a source checkout, run `./jouer.sh --vulkan --medium --paris 20`. Take off facing the arch, fly along the right pier and climb to the frieze. The two main façades combine photographs with IGN LiDAR. [Reconstruction, limitations and Radeon 780M tests (FR)](docs/v54/README.md).

Read the French reports on [parallel processing](docs/v44/README.md), [pedestrian reactions](docs/v45/README.md), [road traffic](docs/v46/README.md) and [signals and right of way](docs/v47/README.md).

## FPV physics in the launcher

Choose a map, open **FPV physics**, pick **Training**, **Freestyle**, **Racing** or **Expert**, then press **3** and **Space**. These profiles apply to Acro free flight on all three maps. **Original** keeps your existing settings.

In **Expert**, tune the stick curve, motor response, peak thrust, all nine PID gains and aerodynamic effects. The motor and propwash charts update as you adjust the settings. [Profile guide and charts (FR)](docs/v48/README.md).

[![Racing profile and motor response in Perth](docs/v48/racing.png)](docs/v48/README.md)

## Flying Acro in 0.20

The drone responds more gradually as you add throttle after a vertical descent. Across [96 simulated rolls (FR)](docs/v43/README.md), median peak unintended yaw fell **26.1%** compared with phase 4.

Press **3** in the launcher’s **Flight** tab to set up a free Acro flight in FPV. Compare a vertical descent with one at forward speed, then roll with a landmark ahead. OpenGL and Vulkan share the same flight model. Your usual stick profile stays active.

<details>
<summary>Compare the five tuning phases</summary>

**Flight model 0.20** · [Rotor physics (FR)](docs/v38/README.md) · [Stick response and heading control (FR)](docs/v39/README.md) · [Motor response and thrust (FR)](docs/v40/README.md) · [Translational lift and Paris flips (FR)](docs/v42/README.md) · [Propwash and rolls (FR)](docs/v43/README.md)

In the launcher, choose **Original** for this comparison. In [flight.cfg](flight.cfg), set `acro_wash = 0` and `acro_roll = 0` to restore phase 4. You can try either change independently. Set `acro_lift = 0` for phase 3 or `acro_drive = 0` for phase 2. The [TII curves (FR)](docs/v39/README.md#essayer-les-réglages) are optional. Restart the game after editing.

</details>

In the [bilingual launcher](#bilingual-launcher), keep **Auto**, choose a map and press **Space** to fly. From a source checkout, open the launcher with `./jouer.sh`.

## Choose a renderer

Since 0.19, the launcher has offered a choice between [OpenGL](docs/v21/README.md) and [SDL3 GPU / Vulkan](docs/v36/README.md). Both renderers share three maps, five flight modes and the same 480 Hz simulation.

| What you want to do | Which renderer to choose |
|---|---|
| Fly FPV through traffic, change the weather or switch on the Christmas lights | **Vulkan · Balanced** adjusts the scene resolution in flight. |
| Enter the [21 urban time trials](#time-trials-in-paris-and-perth) on desktop | **Auto** selects Vulkan when available. OpenGL also supports these races. |
| Train in flight school, race at the lake or replay a flight in Blackbox | Choose **OpenGL** for the lake course and **Tools**. |

- **Launcher 0.19** · The launch button shows the active renderer and quality. Pick a preset with the mouse, keyboard or controller.
- **Vulkan 0.18** · Medium preloads nearby streets along the flight path and tracks nearby vehicles to reduce ghosting. Sustained load lowers reflection resolution first. The HUD stays at native resolution.
- **Paris** · Updates to [25 landmark groups and eight bridges](docs/v17/README.md) include [terrain and underpass fixes](docs/v18/README.md). Take a closer look at [Bastille](docs/v24/bastille.md), [Sacré-Cœur and the Christmas lights](docs/v25/README.md) and [the new trees](docs/v26/README.md). [Temporal antialiasing](docs/v19/README.md) reduces road shimmer in Paris and Perth.
- **Perth and Val d’Or** · At [Elizabeth Quay](docs/v27/README.md#perth), follow the ferry under the bridge or head downtown. At the [lake](docs/v27/README.md#lac-alpin), start at the south pier for the slalom, then look for kayaks by the chalet.
- **Low flight** · [Collisions](#collisions) account for moving pedestrians, vehicles and boats. [Rotor wash](docs/v28/README.md) ripples the reflections as you approach the water on all three maps.
- **Sound** · Motors, wind, rain and nearby traffic blend with eight electronic adaptations of public-domain scores. [Preview all eight tracks](docs/v29/IKAROS-Selection.mp3) · [Hear the in-flight mix](docs/v29/IKAROS-Vol.mp3)

### Explore the three maps

[Five Perth districts, Val d’Or and reflection stability tests (French)](docs/v34/README.md)

| [Val d’Or](#your-first-15-minutes) | [Perth](#flying-in-perth) | [Paris](#flying-in-paris) |
|:---:|:---:|:---:|
| [![Drone over Val d’Or lake between two wooded shores](docs/media/flight-019/images/val-or.webp)](docs/media/flight-019/images/val-or.webp) | [![The Swan River and Perth skyline at sunset](docs/media/flight-019/images/perth.webp)](docs/media/flight-019/images/perth.webp) | [![The façade and dome of the Palais Garnier](docs/media/flight-019/images/garnier.webp)](docs/media/flight-019/images/garnier.webp) |
| [![A slalom gate framed by the FPV camera](docs/media/flight-019/images/slalom.webp)](docs/media/flight-019/images/slalom.webp) | [![Low approach to the illuminated Elizabeth Quay Bridge](docs/media/flight-019/images/sport.webp)](docs/media/flight-019/images/sport.webp) | [![Banking past the Eiffel Tower at blue hour](docs/media/flight-019/images/tour-eiffel.webp)](docs/media/flight-019/images/tour-eiffel.webp) |
| [![Kayak and wake by the chalet](docs/v27/lac-kayak.webp)](docs/v27/lac-kayak.webp) | [![Ferry approaching Elizabeth Quay Bridge](docs/v27/perth-ferry.webp)](docs/v27/perth-ferry.webp) | [![Sacré-Cœur at blue hour in the snow](docs/v25/montmartre.webp)](docs/v25/montmartre.webp) |
| 2 piers and 3 gates | 113 km² and 6 launch sites | About 62.85 km² and 95 launch sites |

The table lists flight areas and launch sites for 0.70.0-rc.1. Select a screenshot for the full-size image. The first two rows come from the [original OpenGL footage](docs/media/flight-019/README.en.md). The last row shows all three maps in Vulkan at 1920 × 1200.

<details>
<summary>Six flights to try from the terminal</summary>

| Flight | Command from the project root |
|---|---|
| Paris, Rue de Rivoli near Châtelet | `./jouer.sh --vulkan --balanced --paris 19` |
| Paris, Saint-Gervais and Rue François-Miron | `./jouer.sh --vulkan --balanced --paris 32` |
| Paris, from Bastille towards Boulevard Morland | `./jouer.sh --vulkan --balanced --paris 41` |
| Perth, take off at Elizabeth Quay | `./jouer.sh --vulkan --balanced --perth 1` |
| Val d’Or, take off at the lake | `./jouer.sh --vulkan --balanced --lac 1` |
| OpenGL time trial under the Rivoli arcades | `./jouer.sh --rivoli` |

The first five commands start a free flight. To race at Rivoli in Vulkan, choose **Flight → Time trials** in the launcher.

The `--vulkan` and `--sdl-gpu` flags are equivalent. `--balanced` enables adaptive resolution and temporal antialiasing with no software frame cap. The legacy `--medium` option keeps temporal antialiasing and a 60 FPS cap. Both start with clear skies in free flight and demos. Benchmark routes retain their own weather settings. `--noel` starts at blue hour with snow in Paris and the Alps or clear skies in Perth. [Vulkan guide](docs/v24/README.md) · [Paris in motion with OpenGL](docs/v21/README.md) · [Local gallery](docs/v21/paris.html)

</details>

## Quick start

### Bilingual launcher

From a [source checkout](#build-from-source), run **`./jouer.sh --menu`** or **`./jouer.sh --deck`** on Steam Deck. The script builds the game on first launch. The [AppImage and Flatpak](#play-without-compiling) include the launcher. Press **L** to switch between English and French.

> **First launch** · Building from source can take a few minutes, depending on your hardware. The first flight may also take longer while the driver builds its shader cache, including on AppImage and Flatpak.

**The First Flight** plays during long builds. On a first launch from source the terminal shows the player being built, then the strip below the 720p film tracks completed tasks. The menu takes over as soon as it is ready. Skip the film with **Esc**, **Space**, **Circle** or **B**. On the home screen, replay with **F7** or **L1 / LB** and toggle autoplay with **F8** or **R1 / RB**. If the menu opens immediately, use **F7** to watch the full 78 seconds.

**Renderer.** On desktop, **Auto** prefers **Vulkan** on the **Balanced** preset. Standard free flight can fall back to OpenGL if Vulkan fails before the first frame. On Steam Deck, **Auto** prefers OpenGL. **My street, photo challenges and train tracking require Vulkan.** If your profile forces OpenGL, change the renderer on the flight plan.

**First flight under Pont d’Iéna.** Press **I** on the home screen to open **Discover Iéna**, then **Space** to start the flight. At Paris site 1, climb to 2 m in GPS mode. Aim for an arch on either side of the pier facing the pontoon. In Vulkan, four amber corners mark the opening. Toggle the guide with **G**, **L1 + Circle** or **LB + B**. Once through, press **F4**, **L1 + Square** or **LB + X** to try the time trial.

### Choose an activity

Click a card on the home screen or use the D-pad and confirm with **Enter**, **Cross** on DualSense or **A** on Xbox. From a source checkout, run `./jouer.sh --menu` followed by one option from the table to open a preset. Press **Space**, **Options** or **Start** on the flight plan to fly.

| Home screen | Activity | Option after `--menu` |
| --- | --- | --- |
| **M** or **L3** · Follow line 2 | [Last train](docs/metro/README.en.md), from Barbès to La Chapelle in Sport | `--last-train` |
| **I** · Discover Iéna | Guided GPS flight under Pont d’Iéna from site 01 | From home |
| **U** · Enter the tunnel | Press **G** for free flight from site 95 or **S** for the eight-gate sprint | `--tuileries` for the sprint |
| **V** · Plan my flight | Pick a launch site and a destination in Paris | `--navigation` or `--ma-rue` |
| **C** · Time trials | [19 in Paris and 2 in Perth](#time-trials-in-paris-and-perth) | `--verrieres`, `--ventre`, `--sentier`, `--tuileries` or `--cathedrale` |
| **D** · Photo challenges | **J** opens Paris Mystery, **H** selects Blue Hour | `--paris-mystere` or `--heure-bleue` |
| **T** · Train tracking | Follow a train leaving Saint-Lazare | `--saint-lazare` |
| **K** · Pilot passport | Profile, records, album and Paris map | `--passeport` |
| **P** · Flight plan and settings | Revisit your last activity and adjust settings | From home |

**Paris Mystery.** Use the arrow keys to select one of 50 thumbnails. **Page Up / Down**, **Square** or **X** changes pages. Press **Enter**, then choose the guidance level with **← / →**. **Tourist** gives you the name and a heading, **Explorer** a riddle and distance, and **Photographer** just the reference photo. A hint (**I**, **Triangle** or **Y**) costs one star. Photo scores are independent of hints.

In flight, **B**, **L1 + Up** or **LB + Up** switches between GPS and Sport. Switching back to GPS near the target is optional. Fly into the target area and keep the center of the subject visible. A green ring and “Ready to shoot” confirm the shot can count. Use **Enter**, **F12** or **Cross / A** to take the picture. Steady, accurate framing earns more points. You can also save a picture outside the challenge area. Press **M** or click the left stick to open the journal in flight. After a successful shot, try another unsolved location with **N** or **R1 / RB**.

**Blue Hour.** Take off from Trocadéro in GPS mode. Aim for 150 m above the Seine, fit the whole Eiffel Tower in frame and hold steady for three seconds. Press **Enter**, **F12** or **Cross / A** to save a PNG without the HUD.

**Last train.** Press **M** on the flight plan to inspect the curve and braking profile. Keep about 6 m between the drone and the rear cab. [Tracking, scoring and replay](docs/metro/README.en.md#your-first-run).

**Leaving Saint-Lazare.** In flight, press **Enter** or **Cross / A** to cue the train. After three seconds at the platform, keep the rear cab in frame from about six meters away for 25 seconds in Sport. The score reflects tracking, framing, distance and smoothness.

**Pilot passport.** Press **K**, **Triangle** or **Y** on the home screen. Switch tabs with **Tab** or **L1 / R1** (**LB / RB** on Xbox). In Records, select one of **74 challenges** and press **Enter** or **Cross / A** to set it up. Completing the same location on multiple difficulty levels counts as one discovery. Rank never locks a challenge. Progress is stored offline.

The profile suggests a challenge for your renderer. **21 time trials** work with both OpenGL and Vulkan. **50 photo locations**, **Blue Hour** and **both train challenges** require Vulkan. After all 21 time trials in OpenGL, the passport suggests a personal best to beat. Switching renderers keeps all your records visible.

Use `./jouer.sh --passeport` to open your profile directly. If a Vulkan-only mission fails to start, press **V** to set up an OpenGL free flight, **C** for a time trial or **P** to review your plan. The launcher keeps your renderer preference.

### Set a launch point and navigate

**My street.** Try `./jouer.sh --menu --ma-rue` to start on Rue Montorgueil. Press **N** to find another street, pick a spot on the map, then choose a heading and a height between 2 and 30 m above the ground. Press **Space** to start in a GPS hover if the spot is clear. If blocked, press **F** or **R3** to preview a nearby point. **Enter** keeps it and **Esc** cancels. If a numbered site is suggested, **F** selects it directly. Search by street name and use the map to pinpoint the exact location.

**Changing destinations during free flight.** Open the map with **M**, then search with **N**. On DualSense, use **L1 + Create**, then **Square**. On Xbox, use **LB + View**, then **X**. Paris has 5,358 streets and 90 landmarks to choose from. **F2** toggles a favorite and **Tab** filters the list. Confirm with **Enter**, then close the map to resume flight. The indicator points directly at your target.

**Launch map.** From the Paris or Perth flight plan, click the thumbnail on the right, press **M** or click the left stick to expand the offline map. **List** toggles the sites and FPV preview. **M** or **Esc** returns to the flight plan. Paris has 95 preset launch sites, from **01 · Pont d’Iéna** to **95 · Tuileries Tunnel**.

Search for a site, number or trial with **Ctrl + F**. Press **C** to change cities, **Tab** to filter sites and **F** to save favorites. Zoom with the wheel and drag to pan. Hover over a pin to [preview the flight](docs/v73/README.md). In Paris, free flight sites 1 to 55 have videos. Sites 56 to 95 show a close-up map. Click the video, press **P** or click the right stick **R3** to pause, resume or replay. Select a pin, then choose **Free flight** or the trial in orange. Press **Space** on the flight plan to take off. At Val d’Or, use the **Launch site** list.

[![Flight plan showing the clickable map on the right (French interface)](docs/v103/plan-de-vol.png)](docs/v103/carte-de-vol.png)

In **Flight**, use **1 to 4** for **Explore** (GPS and FPV), **Sport** (Chase), **Acro** (unassisted FPV) or **Demo** (Cinema). **Square** on DualSense and **X** on Xbox cycle through the presets. Confirm when ready to fly.

1. In **Flight**, select the renderer, quality, map, activity and launch site. In free flight, select a flight mode and a camera. Vulkan offers **Chase**, **FPV**, **Cinema** and **Top-down** on all three maps. Try **Vulkan → Paris → Free flight → 12** to start at Notre-Dame. All three Extreme presets also work in [city time trials](docs/v72/README.md). The timed lake course uses OpenGL.
2. In **Graphics**, choose fullscreen and quality settings. In Vulkan, **Eco** reduces the load, **Balanced** adjusts resolution dynamically and **Standard** keeps native resolution. The [Extreme presets](docs/v70/README.md) share the same cinematic lighting. They render the scene and reflections at higher resolutions before scaling the image down to the display.

   | On a 1920 × 1200 display | Internal resolution | Vulkan option |
   | --- | --- | --- |
   | Extreme 110% | 2112 × 1320 | `--extreme-110` |
   | Extreme 125% | 2400 × 1500 | `--extreme-125` |
   | Extreme 150% | 2880 × 1800 | `--extreme-150` |

   **Graphics → Max FPS** offers **Unlimited** by default, **60 FPS** or **120 FPS** for Vulkan and OpenGL. This software cap is independent of the FPS counter. Physics still runs at 480 Hz.

   In **Environment**, adjust lighting, weather and wind. A new profile starts with **Clear** skies. If you’ve already saved another weather setting, the launcher uses it wherever the map and renderer support it. In flight, **F5** changes the weather on all three maps in Vulkan and in Paris in OpenGL. Perth skips snow.

3. In **Audio**, set music to **Adaptive**, **Constant** or **Off**. Adjust music and master volume separately. Choose an **Opening track** and select **Play preview** to hear a 15-second sample.
4. **Controls** covers language, rumble and DualSense triggers. **Tools** opens OpenGL tools including flight school, the workshop, Blackbox, calibration and the Acro profile.
5. **FPV physics** adjusts Acro free flight. Select **Set up Acro / FPV free flight** to keep your map and launch site and switch to manual control.
6. [**Radio**](docs/joysticks/README.en.md) lets you select a four-axis joystick or simulator transmitter, choose Mode 1, 2, 3 or 4 and calibrate both sticks. Check their movement on screen and choose **Save**. **Auto · Gamepads** keeps the original controls.
7. The tab also shows the detected connection. In [**Radio → Switches**](docs/joysticks/README.en.md#connection-and-switches), assign a button or auxiliary axis to arm, cycle flight modes or restart. Test the inputs live and save your profile.

**When you’re ready to fly**, choose **Fly now** in free flight. On Linux, the [loading screen](docs/v75/README.md) shows the selected site, renderer and preset. The progress bar tracks completed stages up to the first frame of the flight. The time each stage takes depends on the map and the shaders already in the driver cache.

| Flight plan action | Keyboard | DualSense | Xbox |
|---|---|---|---|
| Choose flight preset | 1 to 4 | Square | X |
| Switch tabs | Shift + Tab / Tab | L1 / R1 | LB / RB |
| Navigate and adjust | Arrow keys | D-pad or left stick | D-pad or left stick |
| Select / go back | Enter / Esc | Cross / Circle | A / B |
| Switch language | L | Triangle | Y |
| Start flight or confirm an open list | Space | Options | Start |
| End the flight and return to launcher settings | Esc then **B** | Options then **Square** | Start then **X** |

**Pause first.** In flight, **B** on the keyboard toggles Sport and GPS, and **Square** or **X** restarts the flight. While paused, these controls return you to launcher settings in both Vulkan and OpenGL. To resume the same flight from pause, press **Esc** again.

**F11** toggles fullscreen in the launcher. **Graphics → Fullscreen** also applies when you return from a flight. On Hyprland the first launch defaults to fullscreen. Open the **IKAROS** shortcut to play without a terminal.

The launcher saves choices to `local/launcher.cfg` when you start a session or close the menu. When you exit a Vulkan flight, the launcher remembers your last camera choice. Other in-flight changes are temporary. Opening an OpenGL tool keeps your chosen renderer for the next flight. The launcher remembers your last free-flight site on each map. If your previous profile locks the renderer, select **Auto** to enable fallback. [Fallback and camera details](docs/v32/README.md#automatic-fallback).

**Direct launch** · These commands bypass the launcher settings. **`./jouer.sh --opengl`** opens the classic menu, **`./jouer.sh --paris`** starts on the Seine with OpenGL and **`./jouer.sh --vulkan --balanced --paris 12`** starts at Notre-Dame with Vulkan.

**Optional shortcut** · After the first launch, run `./packaging/linux/raccourci.sh` to add **IKAROS** to your user account’s applications menu. The shortcut points to this checkout. Run the script again if you move the folder, or use `./packaging/linux/raccourci.sh --remove` to remove the shortcut.

For a shortcut in the game folder, run `./packaging/linux/raccourci.sh --local`. The resulting `IKAROS.desktop` file points to this checkout.

**If the launcher fails to open** · Run `./jouer.sh --menu --check-display` from a terminal. It briefly opens the launcher, reports the SDL video driver and 2D renderer, then exits without saving preferences. The fix for `Window framebuffer support not available` uses an SDL texture to present the menu. To bypass it, run `./jouer.sh --opengl` or `./jouer.sh --vulkan --balanced --paris`.

### Play without compiling

**IKAROS 0.70.0-rc.1 · Linux x86-64**

Get the package and checksum file from the [same preview release](https://github.com/Nide96/IKAROS/releases/tag/v0.70.0-rc.1). To keep using the [stable release](https://github.com/Nide96/IKAROS/releases/latest), keep its AppImage or select the `stable` Flatpak branch. [Build from source](#build-from-source).

[0.70.0-rc.1 release page](https://github.com/Nide96/IKAROS/releases/tag/v0.70.0-rc.1) · [Linux checks](https://github.com/Nide96/IKAROS/actions/workflows/linux.yml) · [0.54.0 archive](https://github.com/Nide96/IKAROS/releases/tag/v0.54.0)

Choose **one package**. Both include the bilingual launcher, all three maps and both renderers. Paris has **95 launch sites**. The passport tracks **74 challenges**, including **19 time trials in Paris and 2 in Perth**. Vulkan requires a compatible driver. OpenGL requires OpenGL 3.3 and EGL.

**First flight.** Even with the AppImage or Flatpak, the graphics driver may need extra time to prepare and cache shaders for your GPU. Later launches are usually faster. A game or driver update can trigger this step again.

| Download | Requirements |
|---|---|
| [AppImage](https://github.com/Nide96/IKAROS/releases/download/v0.70.0-rc.1/IKAROS-0.70.0-rc.1-x86_64.AppImage) | glibc 2.36 and GCC 12’s libstdc++ or newer. [Steam Deck setup](#steam-deck) |
| [Flatpak](https://github.com/Nide96/IKAROS/releases/download/v0.70.0-rc.1/IKAROS-0.70.0-rc.1-x86_64.flatpak) | Flatpak 1.16 or later with Flathub configured |

Save [SHA256SUMS](https://github.com/Nide96/IKAROS/releases/download/v0.70.0-rc.1/SHA256SUMS) in the same folder as your package. Open a terminal there and check that the command prints **OK** next to your filename.

```bash
LC_ALL=C sha256sum --check --ignore-missing SHA256SUMS
```

**AppImage** · Make the file executable and open the launcher.

```bash
chmod +x IKAROS-0.70.0-rc.1-x86_64.AppImage
./IKAROS-0.70.0-rc.1-x86_64.AppImage
```
Without FUSE, add `--appimage-extract-and-run` after the AppImage filename.

**Flatpak branches share your profile.** This preview uses `rc`. Close other versions before playing. To return to stable, run `flatpak run --user --branch=stable io.github.Nide96.IKAROS`. [Choose a branch](packaging/linux/README.md#flatpak-branches-and-shared-profile)

**Flatpak** · The first installation may download Freedesktop Platform 25.08. This package runs offline and cannot reach the optional local HTTP instructor.

```bash
flatpak install --user --bundle IKAROS-0.70.0-rc.1-x86_64.flatpak
flatpak run --user --branch=rc io.github.Nide96.IKAROS
```

Run with `--diagnostic` to print the SDL driver, GPU and preset, or `--check-maps` to render four test frames. User data lives under `$XDG_DATA_HOME/ikaros` (default `~/.local/share/ikaros`) for AppImage and `~/.var/app/io.github.Nide96.IKAROS/data/ikaros` for Flatpak. Source builds keep saves in the project directory. [Build and verify packages](packaging/linux/README.md)

### Steam Deck

**IKAROS is designed for both built-in sticks without an external controller.** Support is experimental. The [SDL tests](tests/xbox.cpp) simulate an Xbox controller with the Deck profile active. Steam Input, performance and resume from sleep still need testing on a physical Deck.

1. In Desktop Mode, save the [AppImage](#play-without-compiling) in a permanent folder. Verify the checksum and make it executable with the `chmod` command above.
2. In Steam, open [Games → Add a Non-Steam Game to My Library](https://help.steampowered.com/en/faqs/view/4B8B-9697-2338-40EC). Select **Browse**, choose the AppImage and add it. IKAROS runs natively on Linux. Leave Proton disabled.
3. Return to Gaming Mode. Choose the **Gamepad** template for IKAROS in Steam Input. Launch the game and open **Controls → Calibration & Acro profile**. Check that both sticks and triggers respond, then release them before takeoff.

| Flying in GPS or Sport | Steam Deck control | In-game prompt |
|---|---|---|
| Climb or descend | Left stick up/down | Stick gauche vertical |
| Turn in place | Left stick left/right | Stick gauche horizontal |
| Fly forward or backward | Right stick up/down | Stick droit vertical |
| Fly sideways | Right stick left/right | Stick droit horizontal |
| Switch to Sport or back to GPS | Hold L1 and press D-pad Up | LB + Haut |
| Brake | Hold R2 all the way down | RT |
| Descend gently | Hold L2 with the left stick centered | LT |
| Cycle cameras, including FPV | Y | Y |
| Open photo mode in flight | R1 | RB |

On first launch, the Deck profile targets 1280 × 800 in fullscreen with the **Balanced** preset and adaptive resolution. If the profile does not activate, put `--deck` first in Steam’s launch options, for example `--deck --paris`. If the sticks do not respond, check your Steam Input layout. The `--deck` option alone cannot create a controller.

### Linux compatibility

**Historical results** · The table below covers the [0.13.0-rc.1 pre-release](https://github.com/Nide96/IKAROS/actions/runs/50508494392). The automated tests used Mesa software rendering to check the menu and all three maps. They did not measure GPU frame rates.

| x86-64 environment | Passing checks |
|---|---|
| Debian 12 | Build, 16 CTest tests, AppImage launch without FUSE and rendering of all three maps |
| Debian 13, Ubuntu 24.04, Fedora 43 | Launch and rendering of all three maps from the extracted AppImage in a separate container for each distribution |
| Ubuntu 24.04 | SDL window creation on X11 (Xvfb) and Wayland (headless Weston) |
| CachyOS | Local test of the published AppImage without FUSE, including launch and rendering of all three maps |
| Flatpak, Freedesktop 25.08 | Installation, launch and rendering of all three maps inside the sandbox |

### Build from source

**Allow a few minutes for the first build**, depending on your computer. IKAROS builds the game, prepares the maps and, when Vulkan is enabled, compiles the shaders. The terminal and the bar below the film show progress. Leave the launcher open until the menu appears.

Install the [build dependencies](#running-the-game) on x86-64 Linux. From the root of the source tree you want to build, check the version before launching the game. For this release, the first command should print **0.70.0-rc.1**.

```bash
cat packaging/linux/VERSION
./jouer.sh
```

Press **I** on the home screen for the [guided flight at Iéna](docs/v154/README.en.md#first-flight-under-pont-diéna). From a terminal, `./jouer.sh --cathedrale` opens the flight plan for Tuileries to Notre-Dame.

The [bilingual launcher](#bilingual-launcher) requires a revision containing `src/menu/`. The build enables Vulkan when it finds **SDL 3.4 or newer** and **`glslc`** (Shaderc). Playing with that renderer requires a Vulkan driver. If the dependencies are missing, **Auto** uses OpenGL. If Vulkan compilation fails, `./jouer.sh` tries building the launcher and OpenGL alone.

On first launch, the build reassembles the city data from `assets/parts/` and checks each file against its SHA-256 digest. As a guide, a shallow checkout of 0.30.0, its assembled maps and its build required about 5 GB. Actual usage varies with the tools and caches. You can play without Git LFS, Blender or a separate map download.

To fly over [Elizabeth Quay at blue hour](docs/media/perth-blue-hour.jpg), run `./jouer.sh --perth 2 100`. On High, press **L** for blue hour, **C** for the FPV camera and **Space** to lift off. To start on the Seine, run `./jouer.sh --paris`.

The flight simulation runs at **480 Hz**. Pick one of [five flight modes](#flight-modes), switch cameras in flight and review your path in the OpenGL [Blackbox](#second-wind). This guide includes the French labels used in the [classic OpenGL menu](docs/v14/menu.png).

[Collision video](docs/v13/collisions.mp4) · [Tests and benchmarks](#tests-and-benchmarks) · [Development log in French](docs/JOURNAL.md)

## Experimental Xbox support

When SDL3 identifies an Xbox 360 or Xbox One controller, including Series models detected in the Xbox One family, the game switches to Xbox button prompts. Automatic selection uses the first compatible controller. If it disconnects, the game pauses. After reconnecting, release both sticks and triggers to resume.

Open **Manette et réglages** (controller and settings) to check the sticks and LT/RT. Press **X** to calibrate, **A** to confirm and **Y** to test vibration if available. **RB** opens photo mode during flight, a collision or a replay. While paused, **RB** opens settings. In replay, **A** toggles playback and **B** exits.

Automated tests cover three virtual Xbox controllers and a generic SDL controller. USB, Bluetooth, vibration strength and driver differences still need testing on physical Xbox hardware. Adaptive triggers are specific to DualSense.

[View Xbox settings](docs/v14/xbox.png)

## Credits and licenses

**Author** · [Nide96](https://github.com/Nide96) designed and flight-tested IKAROS, his fourth challenge with Astra 6.3. **AI contributor** · Codex (OpenAI) contributed to development, testing and documentation. [Contribution details in French](CREDITS.md#auteur-et-contributions)

The original code uses the [MIT license](LICENSE). The models, textures, photographs and geographic databases retain their own licenses. See the [full credits and data sources](CREDITS.md) before redistribution.

- **Acro flight** · Calibration and evaluation using 18 flights from [TII Racing](https://github.com/tii-racing/drone-racing-dataset/releases/tag/v3.0.0), data under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). [Comparisons with RotorPy and libfpv (French)](docs/v38/README.md).
- **Paris** · © IGN and © Immergis for the City of Paris via Panoramax IGN, Open Licence 2.0. City of Paris data and © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL 1.0. Adapted models © 2026 Codriver / 9570-6198 Québec inc., CC BY 4.0. [Paris attribution](assets/paris/NOTICE.txt).
- **Perth** · [Perth Synthetic Reality](https://github.com/elcronos/perth-synthetic-reality) by elcronos and contributors. Adapted database © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL 1.0. Additional data from the City of Perth, Microsoft, Copernicus and Poly Haven. [Perth attribution](assets/perth/NOTICE.txt).
- **In-flight music** · Eight adaptations of public-domain scores transcribed by contributors to The Mutopia Project. [Works, editions and credits](CREDITS.md#musique-et-bruitages-du-jeu)
- **[From Val d’Or to the Eiffel Tower](docs/media/flight-019/README.en.md) · 2 min 58 sec** · An original electronic score accompanies the simulator’s motor sounds. [Film credits](docs/media/flight-019/CREDITS.txt)
- **Original two-minute film** · Edvard Grieg, *In the Hall of the Mountain King*, Peer Gynt Suite No. 1, Op. 46, IV. [Instrumental adaptation for IKAROS](tools/grieg.py) from the public-domain Peters piano edition, plate 9563.

## Free flight

In Paris, Perth, and Val d’Or, the drone has full power for as long as you fly. The HUD shows elapsed time and distance traveled in place of the battery gauge. In OpenGL, the Blackbox records estimated energy use and keeps the last 36,000 samples, about 20 minutes of replay. Battery drain, temperature and voltage sag under load still apply on the first course and in training exercises.

The drone brakes as it approaches the map boundary or altitude limit. You can fly along the edge or turn back. In Paris, the original flight area was a circle with a radius of 4 km centred east of Pont d’Iéna. It now extends along [Rue du Faubourg Saint-Antoine to Nation](docs/v63/paris-est.md). With extensions towards [Stalingrad](docs/v82/canal.md), [Gambetta and Porte de Clignancourt](docs/metro/README.en.md), the flight area covers **62.85 km²**. Towards Vincennes, the scenery continues beyond the flight boundary. Distance alone never cuts the radio link. You can still hit obstacles or end up underwater, and the game pauses if its window loses focus.

## Time trials in Paris and Perth

Press **C** on the home screen to open the time trial map. Select a course and confirm with **Enter**. Press **Space** to fly. You can practice sectors 2 and 3 without affecting your record. From source, try `./jouer.sh --menu --verrieres` to set up a full run.

**Paris · Two Tuileries courses** · Choose [Tuileries to Notre-Dame](docs/v147/README.en.md) for all 12 gates, or **Tuileries Tunnel** for the eight-gate sprint. Each course has its own record. The two routes bring the total across Paris and Perth to 21 time trials. The pilot passport tracks 74 challenges. Completing the original 71 still earns the Flying ace rank.

| Sport FPV circuit | Approximate length | Route |
| --- | ---: | --- |
| Three Glass Roofs | 400 m | Panoramas → Jouffroy → Verdeau |
| The Belly of Paris | 1,045 m | Saint-Eustache → Canopée → Ferronnerie → Châtelet |
| Secrets of the Sentier | 816 m | Grand-Cerf → Bourg-l’Abbé → Passage du Caire |

On these three circuits, fly through all eight rings in order. The turquoise gate starts the clock, the four blue markers are mandatory and each gold gate ends a sector. The Panoramas and Grand-Cerf sprints are still available at the same sites.

| City and site | Course | Axial distance | Flight line |
|---|---|---:|---|
| Paris 01 | Iéna river dash | 150 m | Drop to 2.4 m above the Seine under the bridge, then climb out. |
| Paris 17 | Rivoli arcades | 135 m | Clear the low gate between the pillars and climb beneath the arcade ceiling. |
| Paris 20 | Triumphal dive | 180 m | Drop 16 m through the Arc de Triomphe and climb 11 m on exit. |
| Perth 01 | Quay passage | 135 m | Move right, then cut back under the Elizabeth Quay footbridge 2.2 m above the water. |
| Perth 04 | Swan slalom | 270 m | Aim 10 m right of centre, then 10 m left, flying towards the skyline. |

**11 time trials in covered passages** · In the **Free flight** filter, select a Paris site from **45 to 55** and press **X** to select its trial. Already in flight? Press **F4** to switch between free flight and the local course.

| Site | Course | Axial distance | Flight line |
| --- | --- | ---: | --- |
| 45 | Grand-Cerf · Catwalks | 98 m | Dip below the footbridges, then climb again. |
| 46 | Bourg-l’Abbé · Sprint | 34 m | Clear the low gate, then climb under the vault. |
| 47 | Panoramas · Slalom | 101 m | Weave left by Stern, then right under the glass roof. |
| 48 | Jouffroy · Clock | 77 m | Climb towards the clock and drop towards the diamond tiles. |
| 49 | Verdeau · Booksellers | 64 m | Alternate height and line between the bookshops. |
| 50 | Vivienne · Mosaics | 89 m | Dip towards Rue de la Banque and climb under the glass roof. |
| 51 | Colbert · Rotunda | 71 m | Fly under the archway and climb left of the statue. |
| 52 | Brady · Spice Route | 101 m | Dip by Velan, then climb between the lanterns. |
| 53 | Cairo · Silk Thread | 181 m | Skim the fabrics, climb under the glass and dive towards Rue Saint-Denis. |
| 54 | Véro-Dodat · Checkerboard | 77 m | Fly low over the tiles, then climb under the central skylight. |
| 55 | Prado · Right Angle | 113 m | Brake before the rotunda and turn left under the dome. |

[Vivienne and Colbert trials and medals (in French)](docs/v88/README.md)

[Paris trial map (FR)](docs/v103/carte-de-vol.png) · [Perth slalom profile (FR)](docs/v56/swan-v1.png)

On sprints, the drone starts in a steady hover in **Sport FPV with no wind**. Cross the turquoise gate to start the clock, then clear three gold gates. **R** restarts the current sector. On the results screen **Enter** restarts the full course. Vulkan and OpenGL share your personal best and best sector times for each course. Only complete, unassisted flights qualify. In the OpenGL **Blackbox**, compare your flight path with the gates and press **N** to try again.

**[FPV replay](docs/v154/README.en.md#see-why-you-missed-a-gate)** · After a crash or missed gate, go back up to five seconds. **←** and **→** hold the frame and step by 0.25 s. **↓** resumes playback. Press **Space**, **Triangle** or **Y** to skip to the results or watch the flight again.

**Which sector should I practice?** The results show where you lost the most time against your previous complete personal best, even when racing an imported ghost. If a sector is suggested, press **R**, **Square** or **X** for unranked practice. **Enter**, **Cross** or **A** restart the whole trial. Your first run gets a tip without a made-up time difference.

**Medals and ghosts** · The launcher shows the bronze, silver and gold thresholds. Under **Flight → Time trials → Ghost**, select **Off**, **Personal best** or **Imported**. After an unassisted full run, export the ghost with **E** or **R1 / RB** on the Vulkan results screen or in the OpenGL Blackbox. Drop the `.ikg` file from `runs/partage/` onto the launcher. This selects the course and imported ghost while preserving your personal best. [Times and controls (FR)](docs/v71/README.md).

On a controller, **Square** (Xbox **X**) switches between the trial and free flight on the map or retries a sector in flight. **Cross** (Xbox **A**) restarts the course from the results screen. During a city flight in Vulkan or OpenGL, **F4**, **L1 + Square** or **LB + X** switches between the trial and free flight at its linked site. If the free-flight site has no trial, you start at the Rivoli arcades in Paris or Elizabeth Quay in Perth. The classic menu still opens Rivoli with **F4** on the Paris row.

## Flying in Paris

**Les Halles and the canal** · Start at **21 · Les Halles**. Explore twelve shops at street level, then descend under the Canopée to the seven shops on the Rue Pierre-Lescot side of the courtyard. Follow Rue Montmartre or Rue Montorgueil north towards the Grands Boulevards. To fly along the canal, choose **44 · Canal Saint-Martin** or run `./jouer.sh --vulkan --medium --paris 44`.

[Panthéon, Invalides and Notre-Dame](docs/v20/README.md) · [Louvre, Palais Garnier and Conciergerie](docs/v21/README.md)

**Paris in motion** · Choose **17 · Rivoli · Tuileries** on Vulkan Balanced to follow the cycle lane and explore the [shop windows under the arcades](docs/v67/README.md). A single [tricolour 2 CV](docs/v65/trajet.md) follows a 9 km loop through Rivoli, the Champs-Élysées and Opéra. Its starting point varies between sessions. At Les Halles, watch [a guide wait for the group](docs/v68/README.md). On Boulevard de Sébastopol, follow the [queue between two traffic lights](docs/v69/README.md).

**Trains and metro** · [Twelve station trains](docs/v102/README.md) stop for 15 seconds to let passengers board and alight. Watch the doors close and the lights change as a train reverses. Wider platforms reduce the gap to the train on 47 double-sided platforms. Routes and timetables are approximate. Four metro trains run on the visible sections of Line 1 at Bastille and Line 5 at Austerlitz.

**Weather** · In Paris, **F5** cycles through clear skies, rain, snow and changing weather in both renderers. The changing weather cycle takes three minutes in manual flight and 30 seconds in Vulkan demos with traffic.

[Compare 33 landmarks and bridges](docs/v17/monuments.html) · [Flight routes, IGN survey data and limitations (in French)](docs/v17/README.md)

[Compare the terrain, bridges and underpasses](docs/v18/relief.html) · [LiDAR checks and limitations (in French)](docs/v18/README.md)

Choose **Flight → Paris → Free flight** or run `./jouer.sh --paris` to fly directly in OpenGL. The offline map offers **95 launch sites** across about **62.85 km²** of flight area. Sites **10**, **11** and **14** put you near the Louvre, the Conciergerie and the Palais Garnier. The first 30 launch sites keep their numbers from 0.22. For a view over Paris from the Sacré-Cœur forecourt, start at site **42** with `./jouer.sh --vulkan --balanced --paris 42`. Site **15** still faces the basilica.

**Where to fly in FPV** · Pick a marker on the map. Sites 21 to 30 were introduced in 0.22. Sites 44 to 59 are new in 0.40.0. In free flight, sites 56 to 95 show a close-up map instead of a video preview.

| Launch site | Try this in FPV |
| --- | --- |
| [21 · Les Halles](docs/v57/halles.md) | Cross Jardin Nelson-Mandela, drop into the patio under the Canopée and slip below the two footbridges. |
| [22 · Centre Pompidou](docs/v58/beaubourg.md) | Follow the red escalator up from the Piazza and turn towards the Stravinsky fountain. |
| [23 · Sainte-Chapelle](docs/v60/cite.md) | Fly through the lower porch and climb along the stained glass to the spire. |
| [24 · République](docs/v61/sculptures.md) | Start at the lion and spiral up to the olive branch in Marianne’s hand. |
| [25 · Bourse de Commerce](docs/v60/cite.md) | Skim the glass dome and circle the Medici column. |
| [26 · Fontaine Saint-Michel](docs/v61/sculptures.md) | Line up between the chimeras, then climb towards the archangel. |
| [27 · Saint-Germain-l’Auxerrois](docs/v61/rives.md) | Cross the porch and bank towards the belfry. |
| [28 · Palais-Royal · Colonnes](docs/v61/rives.md) | Weave between the striped columns. |
| [29 · Palais-Royal · Bassin](docs/v61/rives.md) | Fly low over the pond and return along the garden arcades. |
| [30 · Jardin du Luxembourg](docs/v61/rives.md) | Follow the octagonal rim and skim the model sailboats. |
| [31 · Palais d’Antin](docs/v63/reperes.md) | Follow the glazed gallery and climb above the rotunda. |
| [32 · Saint-Gervais](docs/v63/reperes.md) | Climb past the columns on the façade and circle the bell tower. |
| [33 · Saint-Sulpice](docs/v63/reperes.md) | Enter through one arch and leave the loggia through another. |
| [34 · Tour Jean-sans-Peur](docs/v63/reperes.md) | Climb past the machicolations towards the brick gables. |
| [35 · Saint-Germain-des-Prés](docs/v63/reperes.md) | Slip under the porch and circle the Romanesque bell tower. |
| [36 · Val-de-Grâce](docs/v63/reperes.md) | Climb from the courtyard to the dome and circle the lantern. |
| [37 · Chapelle de la Sorbonne](docs/v63/reperes.md) | Enter the courtyard and fly under the north gallery. |
| [38 · Saint-Étienne-du-Mont](docs/v63/reperes.md) | Follow the three pediments and turn towards Tour Clovis. |
| [39 · Arènes de Lutèce](docs/v63/reperes.md) | Start on the arena floor and fly out between the stands. |
| [40 · Place de la Nation](docs/v63/paris-est.md) | Circle the lions of the Triomphe de la République, then head for the two columns at the Barrière du Trône. |
| [41 · Place de la Bastille](docs/v63/paris-est.md) | Follow the stairs down to Port de l’Arsenal and track the metro train around the bend. |
| [42 · Parvis du Sacré-Cœur](docs/v73/butte.md) | Descend towards the fountains in Square Louise-Michel and climb alongside the funicular. |
| [43 · Place du Tertre](docs/v73/butte.md) | Thread between the easels and café terraces, then head towards La Maison Rose. |
| [44 · Canal Saint-Martin](docs/v82/canal.md) | Launch from quai de Jemmapes facing the Arletty footbridge and follow the locks towards Louis Blanc. |
| [45 · Grand-Cerf](docs/v85/vol.md) | Enter from rue Dussoubs and follow the footbridges towards rue Saint-Denis. |
| [46 · Bourg-l’Abbé](docs/v85/vol.md) | From rue de Palestro, turn inside the porch to follow the vault. |
| [47 · Panoramas](docs/v86/vol.md) | From rue Saint-Marc, head past Stern towards boulevard Montmartre. |
| [48 · Jouffroy](docs/v86/vol.md) | At the hotel, turn left over the stairs and right at the bookshop. |
| [49 · Verdeau](docs/v86/vol.md) | Turn left inside the porch and fly south towards Jouffroy. |
| [50 · Galerie Vivienne](docs/v88/README.md) | Follow the steps down to the bookshop and turn left towards Rue Vivienne. |
| [51 · Galerie Colbert](docs/v88/README.md) | Fly to the rotunda, clear the statue and turn left towards Rue Vivienne. |
| [52 · Passage Brady](docs/v89/brady.md) | Start at Faubourg Saint-Denis. At Boulevard de Strasbourg, head south to the crossing, then fly towards the Saint-Martin archway. |
| [53 · Passage du Caire](docs/v91/caire.md) | Enter beneath the three reliefs and take the right fork towards Rue Saint-Denis. |
| [54 · Galerie Véro-Dodat](docs/v93/vero.md) | Follow the checkerboard floor from Rue du Bouloi to Rue Jean-Jacques-Rousseau. |
| [55 · Passage du Prado](docs/v93/prado.md) | Turn left under the dome and exit on Rue du Faubourg-Saint-Denis. |
| 56 · Montorgueil | Follow Rue Montorgueil north from Les Halles. |
| 57 · Rue Montmartre | Head towards the Grands Boulevards past the shop windows. |
| 58 · Saint-Eustache | Fly around the church towards the Jardin Nelson-Mandela. |
| 59 · Porte du Louvre | Descend towards the Forum des Halles. |
| 60–64 · Seine and Rambuteau | Skim the water at Les Invalides or fly over the café tables on Rue Rambuteau. |
| 65–68 · Left Bank | Fly through Passage Dauphine, Rue de Nevers and Cour du Commerce, then follow Rue de Seine. |
| 69–70 · Montmartre | Enter the Abbesses arch or turn around in Cité Germain-Pilon. |
| 71–74 · Pont Neuf | Compare both upper pavements with the two riverside paths. |
| 75–82 · Ternes and Batignolles | Explore courtyards, gates and the Tapisseries steps. |
| 83–86 · 14th | Fly past the mosaic at Portiques d’Orléans and through the openings on Rue Vercingétorix. |
| 87–94 · Rail bridges | Follow the Batignolles tracks at 87, 88 and 90–92. Try the Petite Ceinture at 89, 93 and 94. |
| [95 · Tuileries Tunnel](docs/v147/README.en.md#practice-in-the-tunnel) | In free flight, follow the ramp down to the murals in GPS mode. For the time trial to Notre-Dame, press **C** on the home screen. |

For a round trip through all five entrances to Vivienne and Colbert, run `./jouer.sh --vulkan --visite-vivienne`.

**From the Louvre to the Arc de Triomphe** · Start at **10 · Louvre** to find the [eleven passages through the palace wings](docs/v78/README.md). Approach from Pont du Carrousel, pass through the arches facing the Seine, keep the pyramid on your right and exit through the Pavillon de Rohan onto Rue de Rivoli. From **8 · Concorde**, follow the Champs-Élysées towards the Arc de Triomphe. The northern ramp leads to the [cycle tunnel under Place de l’Étoile](docs/v77/README.md), with 2.4 m of headroom.

**From Châtelet to Bastille in 0.31** · From **19 · Rivoli · Châtelet**, head for the Seine and follow the right bank east. From **32 · Saint-Gervais**, follow Rue François-Miron to the [two timber-framed houses and the Hôtel de Beauvais](docs/v81/miron.md). Enter the Beauvais courtyard from above. The street door stays closed.

From Rue du Figuier, fly under the [vault of the Hôtel de Sens](docs/v81/sens.md). Further east, [four covered passages in Village Saint-Paul](docs/v81/village.md) connect Rue des Jardins-Saint-Paul to Rue Saint-Paul. At [Rue Éginhard](docs/v81/passages.md), fly under the arch, then turn left before the fountain. From **41 · Bastille**, head to Boulevard Morland and follow the [Passage de l’Île-Louviers](docs/v81/morland.md) towards the Seine.

[Les Halles and Châtelet](docs/v79/README.md) · [Le Marais](docs/v80/README.md) · [Light under the archways](docs/v81/lumiere.md) (in French)

**Bridges over the Seine** · The [21 reworked bridges and the new Austerlitz viaduct](docs/v76/README.md) reveal their structure at water level. Look for the ribs under Pont de la Tournelle or the two levels of the Senghor footbridge. Parts of the outermost bridges lie beyond the flight boundary.

For a longer flight, head from [Châtelet to the Tuileries](docs/v59/coeur.md) via the Seine and the Louvre. You can fly through the fountain jets. The stone rims and water surface are solid.

- **Beaugrenelle** · Run `./jouer.sh --paris 2 100 5` to start on the Île aux Cygnes. Turn toward the riverbank lined with high-rises. [Compare the Front de Seine façades](docs/v12/comparatif.html) or [check the Sport mode measurements](docs/v12/README.md).
- **Fontaine de Varsovie** · Run `./jouer.sh --paris 2 100 2` and press **Space** to take off. Fly from the Trocadéro toward the Eiffel Tower. You can fly through the jets, but hitting the water in the pools or the stone rims ends the flight. Launch site **8** takes you to the two fountains on the Place de la Concorde.
- **Tuileries arcades** · Run `./jouer.sh --paris 2 100 17`. The upper floors of 58 buildings on Rue de Rivoli and Rue du Louvre use photographs taken by Immergis for the City of Paris and published through Panoramax IGN. Elsewhere, façades reflect the available BD TOPO data. You can fly through the arcades on Rue de Rivoli. Watch out for the columns.
- **Paris rooftops** · From site 17, climb to 35 m above the Seine, follow the cornices, then turn right towards the Vendôme Column. The first survey covered 4,001 roofs around Rivoli, the Louvre and Châtelet. Since 0.22, [IGN LiDAR HD data](docs/v63/toitures.md) has helped refine the roofs of 91,124 buildings or building sections. Of these, 61,733 are centred inside the flight area and 29,391 in the surrounding scenery. You can land on clear, gently sloping sections. Attic windows and ornaments are approximate. [Before-and-after screenshots and measurements in French](docs/v15/README.md) · [Open the interactive comparison locally](docs/v15/comparatif.html)

[Rivoli challenge screenshots](docs/v16/README.md) · [Compare roads before and after](docs/v16/comparatif.html) · [Set up an Acro profile](#in-game-acro-profile)

**OpenGL · Seine demo and time trial**

- Press **C** then **Enter** to watch the demo in FPV. On a DualSense, press **Triangle** then **Cross**. Press **Enter** or **Cross** again to take control.
- Press **Space** to take off for the time trial. Follow 37 checkpoints through two arches of the Pont d’Iéna, then land back on the H. Press **G** to hide the guidance markers.
- Before takeoff, press **N** or **L1 + D-pad right** to cycle through launch sites. Choose **10** for the Louvre Pyramid, **17** for Rue de Rivoli facing the Tuileries, **18** for Rue du Louvre, or **19** for the Châtelet end of Rue de Rivoli. Press **B** for Sport mode. On the High preset (**Élevé**), press **L** to change the lighting.
- On a Radeon 780M at 1920 × 1200, run `python3 tools/mesurer_780m.py` in your desktop session to measure both Paris routes three times at fixed High settings. Use `--passes 1` for a single pass per route. Results go to `runs/bilan-780m-*.txt`.
- Press **F9** to see the frame rate. Run `./jouer.sh --benchmark-rivoli 2 100 1` for a 30-second flight close to the façades or `./jouer.sh --benchmark-paris 2 100 1` for the Pont d’Iéna route.

[Trocadéro and Concorde before and after](docs/v11/comparatif.html) · [Rendering and flicker tests](docs/v11/README.md) · [Compare façades](docs/v10/comparatif.html) · [Preparing the façades](docs/v10/README.md) · [Landmarks and Seine course](docs/v09/README.md) · [Credits](assets/paris/NOTICE.txt)

## Flying in Perth

Try **South Bank (4)** or **East Skyline (6)** to explore beyond the waterfront. Cars and pedestrians follow [simulated routes](tools/perth_traffic.py) based on Perth’s road map. They keep moving while the drone is on the ground. **West Park (2)** is in a grove over 120 m from the road. Nearby trees gain branches and leaves in Vulkan and on OpenGL High. [Data and limitations](assets/perth/NOTICE.txt)

At [Elizabeth Quay](docs/v76/README.md), follow the two leaning arches of the footbridge or slip between its four supports. On Murray Street, a [courier on foot](docs/v68/README.md) overtakes a tour group and checks the address on his phone. On Walcott Street, [traffic between the lights](docs/v69/README.md) keeps left.

Choose **Flight → Perth → Free flight** and the first launch site, **Elizabeth Quay**, or run the OpenGL command below. You start on the pontoon facing the white bridge. Takeoff is manual by default. The game loads the surrounding district from disk the first time you enter Perth. No downloads are required at launch.

```bash
./jouer.sh --perth
```

With automatic OpenGL settings on a Radeon 780M at 1920 × 1200, Perth defaults to **Élevé** (High) at **100%** with **Soleil** (Sunlight). Press **F11** to use the full screen, for example on a 1920 × 1200 display. At 100%, reflections start at the same resolution as the main view. The 60 FPS target can temporarily reduce reflection resolution first. The preset includes up to 4× MSAA, contact shadows, detailed windows, and trees. A preset you explicitly choose at launch or in settings takes precedence.

- **Lighting** · On High, press **L** or **L1 + D-pad left** to cycle through **Soleil** (Sunlight), **Heure bleue** (Blue hour), and **Classique** (Classic). Press once from the default to see the bridge light up. On a controller, hold L1, press left on the D-pad, and release both. [Compare the lighting presets](docs/v07/comparatif.html).
- **Launch sites** · Before takeoff, press **N** or **L1 + D-pad right** to cycle through six sites. Try **03 · East Terrace** for a view of the downtown towers or **06 · East Skyline** to start 5.24 km from the bridge. The OpenGL demo starts at Elizabeth Quay. In OpenGL free flight from the launcher, **R** keeps the current site and flight mode.
- **Bridge course** · In GPS mode, press **Space** or push the left stick up to take off. Aim for 2 m above the Swan River. The gold ring marks the next checkpoint. Turquoise dots show the way out of the turn. Fly the figure eight through 37 checkpoints under the bridge, then land on the H. The course is worth 900 points and the landing another 100.
- **Speed** · In manual flight, press **B** or **L1 + D-pad up** to enter [Sport mode](#sport-mode). Repeat to switch back to GPS. Release L1 after switching to exit precision mode.
- **Demo** · At the start, press **Enter** or **Cross**. Press again to take over immediately. The Blackbox flags assisted flights.
- **Exploration** · Press **G** to toggle guidance. You can fly within 6 km of the bridge and up to 1,500 m above the Swan. Landing on a roof, lawn, or quay preserves your checkpoint progress.
- **Cameras and replay** · Press **C** or **Triangle** to cycle through chase, FPV, and cinematic views. **R** or **Square** resets the flight. **X** or **L3** ends it. On the results screen, **J** opens the Blackbox and **P** starts the replay.
- **Performance** · Press **F9**, **Fn + F9**, **I**, or **R3** to display FPS. **Shift + I** shows the last 240 frames. In Paris and Perth, **F6** switches between the 60 FPS and 25 FPS targets and enables adaptation. **F7** switches between adaptive and fixed resolution. The graph shows `A60`, `A60/R` (reduced reflections), `A25` or `FIXE`. Val d’Or has a separate setting.

The [Perth 0.4.0 guide](docs/v04/README.md) covers the 113 km² flight area, six launch sites, moving traffic, and limitations of the source data. The game streams terrain and buildings in outer districts from local storage as you fly. Switching to a distant launch site may cause a brief pause. Chase, FPV, and top-down views show warnings within 180 m of the map boundary or 80 m of the altitude limit.

### Landing on a roof or lawn

In GPS mode, try the lawn near the bridge, about 75 m to the right of the pontoon and slightly ahead. Climb to about 30 m first to clear obstacles. Release the right stick to brake, then center the left stick.

1. Press **V** or **L1 + Triangle** for a top-down view. The nose points toward the top of the screen. **V**, **C**, or **Triangle** restores the previous camera.
2. Watch the clearance beneath the skids at the bottom center of the screen. **ALT. SWAN** on the right still shows altitude above the river. Look for **APPUI STABLE** (stable footing) in turquoise and leave room around the propellers.
3. In GPS, Sport or Altitude mode, center the left stick and hold **L2**, or hold **Left Shift + Ctrl** on the keyboard. Wait for **POSÉ** (landed). The motors will stop.
4. Release the descent control. Push the left stick up or press **Space** to take off again from the same spot. **Square** or **R** resets the flight and returns you to the pontoon.

All four skids need support on a slope of 10° or less. Excessive speed, a ledge, or a wall can still cause a crash. On High, prop wash bends nearby blades of grass. See the [0.3.1 screenshots, limitations and tests](docs/v031/README.md).

### Choosing the level of detail

With **Soleil** or **Heure bleue**, the Swan reflects the towers, quay lights, and the drone when it is visible. Glass, metal, and wet roads can reflect objects in the camera’s view. Your lighting choice lasts for the session, including photo mode and replays. **Classique** restores the earlier rendering style, with reflections at 1440 × 900 on a 1920 × 1200 display at 100%. The **Éco** (Economy) and **Équilibré** (Balanced) presets keep their usual rendering. See the [screenshots and technical limitations](docs/v07/README.md).

Press **Y** during a flight in Perth to compare simple and detailed textures. Balanced and High start with the new materials. Economy starts with simple textures. Your choice lasts for the session. Try **05 · North Roof** or **06 · East Skyline** for a close look at roofs and windows. Open the [comparison locally](docs/v05/comparatif.html) or see the [0.5.0 screenshots and limitations](docs/v05/README.md).

On High, press **U** on the pontoon to switch between 100% and 125%. The first switch loads an extra ground texture and compiles the shader. To start at 125%, run `./jouer.sh --perth 2 125`.

At a fixed 125% on a 1920 × 1200 full-screen display, the engine renders the scene and reflections at 2400 × 1500. This improves ground detail, distant vegetation, and light scattering between towers. The final image uses the display’s native resolution. If adaptive resolution drops to 100% or lower, rendering returns to native resolution or below. **Shift + I** shows the current scale.

### Measuring district streaming

```bash
./jouer.sh --benchmark-metro 2 100
python3 -B tools/analyse_perth.py
```

The camera travels 4.5 km east in 30 seconds at a fixed render scale. The accelerated route tests geometry uploads and shadow updates. Look for **IKS1** in the reports. **Est 1** covers the first 22 seconds and **Est 2** the last 8.

### Checking the 25 FPS target on your machine

```bash
./jouer.sh --benchmark-perth 2 100
./jouer.sh --benchmark-perth 2 125
```

The optional argument after the render percentage sets the lighting for both Perth benchmarks. Use `0` for Classic, `1` for Sunlight (default) or `2` for Blue hour. For example, `./jouer.sh --benchmark-perth 2 100 2` measures the flight under the bridge at blue hour. The report’s `Lighting` field records the setting actually used.

This 30-second graphics benchmark runs full-screen on the local desktop. After warm-up, a scripted camera flies low and then over the city at a fixed render scale. Losing focus or resizing the window restarts the measurement. Press **Esc** to cancel. The terminal and the `runs/benchmark-perth-*.txt` and `.csv` reports show the GPU, actual resolution, average FPS, 1% low, worst frame time, and number of frames over 40 ms. To meet the strict target on this route, that last count must be zero. The benchmark does not measure controller-to-screen latency or cover every possible route.

The game saves a screenshot to `captures/perth-test-*.png` during warm-up. If the driver supports OpenGL timer queries, the `gl_ms` column isolates rendering time. Run `python3 -B tools/analyse_perth.py` to check the latest data and separate the two passes. Use the `ms` column to compare frame times with the 40 ms target.

If frame times regularly exceed 40 ms, try `./jouer.sh --perth 1 85` for Balanced, then `./jouer.sh --perth 0 67` for Economy. With the 25 FPS target active, the engine checks groups of 15 frames. Three frames over 35 ms reduce the scale by 5 percentage points, and ten reduce it by 10 points. Six fast groups restore 2.5 points. Internal resolution never drops below 50%. The HUD stays at native resolution.

Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright). Database adapted from [Perth Synthetic Reality](https://github.com/elcronos/perth-synthetic-reality) under ODbL 1.0. See the [attributions](assets/perth/NOTICE.txt) and [technical notes and results](docs/v03/README.md).

## Collisions

**In manual flight**, a car can hit the drone even when it is on the ground. Watch for cyclists, umbrellas and tour boats in Paris. Train doors, funicular cars and the sails of the Moulin Rouge also move during flight. In Vulkan with traffic enabled, look out for the ferry and sailboats in Perth, and kayak paddles and a buoy in Val d’Or. Relative speed affects damage, vibration and rebound. Only the drone reacts to the impact. Collision shapes are approximate. Scripted demos skip [traffic collisions](tests/actor_contacts.cpp). You can fly through birds and decorations.

**In OpenGL**, [replays](tests/actor_replay.cpp) account for the obstacle’s motion. On all three maps, hitting a solid obstacle triggers a **1.45-second** sequence before the results screen. The impact angle, speed, propeller RPM, and mass affect how the drone bounces and spins and where debris lands. The external camera follows the airframe. In FPV, hard hits crack the lens cover for the rest of the sequence. If the drone falls into water during that time, the immersion sequence takes over.

Press **R** or **Square** to restart immediately, **Enter** or **Cross** to skip to the results, or **C** or **Triangle** to change cameras. Press **O** or click the touchpad to freeze the scene for a photo. **P** or **Create** opens the replay. **J** or **L1** opens the Blackbox.

For new flights the Blackbox records the surface normal and the propeller RPM just before motor shutdown. The replay uses these values to reconstruct motion after impact. Flight time, power consumption, and damage tracking stop at first contact. Older logs without these values still end at the moment of impact.

[Watch the Beaugrenelle crash in FPV and slow motion, then a collision with a ring above the lake](docs/v13/collisions.mp4) · [Paris map and image credits](CREDITS.md)

## Water landings

**In either renderer**, hover in GPS about a metre above the water and press **V**. Watch the ripples shift with the wind. With the drone level, the effect fades out at 3.5 m. [Compare reflections with and without rotor wash](docs/v28/comparaison.html)

**In OpenGL**, the first contact with water cuts thrust and stops the flight timer. Over the next 2.2 seconds the drone slows and sinks as its propellers spin down. The external camera follows the spray and ripples. In FPV, the waterline moves across the lens, the sound becomes muffled, and **IMMERSION** appears on screen. The flight summary lists descent rate and horizontal speed separately.

Press **C** or **Triangle** to change cameras, **O** or click the touchpad to freeze the action, **Enter** or **Cross** to skip to the results, or **R** or **Square** to restart. If there is enough flight history, **Backspace** rewinds up to five seconds before impact and pauses. Resuming marks the flight as assisted.

Older flights ending in **Amerrissage** (water landing) still work. Open the Blackbox with **J** from the menu, select a flight with **Up** or **Down** and press **P**. The game recreates the sequence from the last recorded state. The extra 2.2 seconds are part of the replay only. The CSV, flight time, and score all stop at first contact.

## Photo mode

**OpenGL** · During a flight, demo, or replay, press **O** or **F8**. The simulation and the sun freeze while you frame the shot at window resolution. PNG captures omit the grid, instruments, ghost drone, and flight path. Closing photo mode restores the previous render scale. Photo mode is unavailable during benchmarks.

| Action | Keyboard and mouse | DualSense | Xbox (experimental) | [Steam Deck](#steam-deck) (experimental) |
|---|---|---|---|---|
| Open or close photo mode | O or F8 | Click touchpad | RB | R1 |
| Orbit the drone | Left-drag or use arrow keys | Right stick | Right stick | Right stick |
| Zoom | Mouse wheel or Page Up and Page Down | Left stick up/down | Left stick up/down | Left stick up/down |
| Cycle through full course, drone only, and landscape | V | Square | X | X |
| Val d’Or lighting, flight time, 05:47, 06:20, or 07:00 | T | Triangle | Y | Y |
| Perth and Paris lighting on High, Sunlight, Blue hour, or Classic | T or L | Triangle or L1 + D-pad left | Y or LB + D-pad left | Y or L1 + D-pad left |
| Paris weather | F5 | L1 + D-pad Down | LB + D-pad Down | L1 + D-pad Down |
| Toggle grid and guides | H | D-pad left | D-pad left | D-pad left |
| Focus on the drone (except on Economy) | C | D-pad right | D-pad right | D-pad right |
| Save to `captures/` | Enter or F12 | Cross | A | A |
| Resume at the same instant | Esc | Circle | B | B |

In Val d’Or, both lakeside cabins on stilts are obstacles. The turquoise platform is the finish. Light from the windows, reflections of the ridgelines, and ripples beneath the rings help you judge distances. Balanced keeps volumetric fog. High adds bloom, sun rays computed at one-quarter resolution on each axis, and filtered shadows from the rings, pontoons, fir trees, and cabins on the lake. It also adds detail to foliage and wood. The **Paysage** (Landscape) setting hides the drone and course elements while you compose a photo.

## Second Wind

**OpenGL** · **Review a flight.** Select **Tools → Blackbox** or press **J** on the classic menu. Select a flight with Up and Down or the mouse wheel, then click anywhere on the graph to inspect that moment. Altitude, speed and charge used each have their own scale. The readings below the graph show the actual values. Vertical markers indicate rings. The gold line shows the reference route and the green line shows your flight path. The Blackbox interpolates your distance from each ring's center between recorded samples. The game calculates your score at each simulation step.

**Replay a tricky section.** Press **P** to start playback three seconds before the selected moment. The two stick indicators at the bottom show Mode 2 inputs. Use Up and Down to change speed from 0.25× to 2×, Space to pause or resume at 1× and C to switch cameras. During a live run, a turquoise ghost follows your best unassisted flight, timed from takeoff. Only a successful landing counts toward a record.

**Practice a weak spot.** Press **N** to start the suggested drill. If you flew too far off center, you start 13 m before that ring with the same offset. Aim to reduce it to 65% of your previous offset. The target tolerance ranges from 0.55 to 1.70 m. A hard landing can trigger a drill to touch down below 1 m/s. Press **R** to retry. Assisted drills never change your records.

**Tune the drone.** Select **Tools → Drone workshop** or press **Tab** in the classic menu or while paused. Use Up and Down to select a parameter and Left and Right to adjust it. The airframe preset, nine PID gains, battery mass and temperature take effect on your next manual flight. The game saves changes to `local/atelier.cfg` when you leave the workshop. **R** restores the selected preset and repairs the propellers. You can choose whether damage carries over to your next free flight. With the default start time, the sun rises over Val d’Or from 05:47 to 07:00 in 7 minutes and 18 seconds of flight.

**Recover after a crash.** In flight school, automatic recovery rewinds up to five seconds and pauses until you confirm. The snapshot includes the flight controllers, wind, battery, motors and lesson progress. The original flight stays in `runs/`. The game marks the resumed flight as assisted. Press **J** on the results screen to inspect the crash before resuming. **Backspace** restores an available snapshot after a crash, even outside flight school.

## Running the game

For AppImage or Flatpak, follow the [package instructions](#play-without-compiling). From a source checkout, `./jouer.sh` and `./jouer.sh --menu` open the [bilingual launcher](#bilingual-launcher). The script builds the game in `build/` on first launch. To force a rebuild after editing the sources, run `IKAROS_REBUILD=1 ./jouer.sh`.

IKAROS runs offline without an account or administrator privileges.

- **Runtime** · OpenGL 3.3, SDL 3.2 or later, libepoxy, EGL, FreeType, libpng, libjpeg-turbo, zlib, libcurl and json-c.
- **Fonts** · Open Sans and Fira Code are bundled.
- **Build** · GCC or Clang with C++20 support, GLM, pkg-config, CMake 3.20 or later and Ninja.
- **Optional Vulkan** · SDL 3.4 or newer and `glslc` at build time, a Vulkan driver at runtime.
- **Opening film** · To play the film from source, install dav1d and Vorbisfile with their headers before building (`libdav1d-dev` and `libvorbis-dev` on Debian). If decoding is unavailable, the build continues with a static progress screen.
- **Video export only** · FFmpeg.

## Your first 15 minutes

To follow this walkthrough, select **Tools → Classic menu** in the launcher or run `./jouer.sh --opengl`.

1. Select **Vol de démonstration** (demo flight). Switch cameras with **C**, **Triangle** on DualSense or **Y** on Xbox. Take over mid-flight with **Enter**, **Cross** on DualSense or **A** on Xbox. You can also click the prompt. The banner changes to **PILOTAGE MANUEL** (manual control) and two gauges show your inputs. If prompted, release both sticks and triggers. The demo uses the same flight controller as manual flight.
2. Open **École de pilotage** (flight school). The first lesson asks you to reach 6 m and land back on the dock. The next lesson sets a hover target 7 m above the lake. The dock is already 3 m above the water.
3. In **Premier vol** (first flight), fly through all three rings from start to finish, aiming for each diamond. After the last ring, line up the H on the radar with the arrow. Slow down before descending.
4. Press **P** while paused or on the results screen to replay your flight. Left and Right skip three seconds backward or forward. Press **Esc** to leave the replay, then **R** to restart the flight.

At touchdown, keep your descent rate at or below **1.65 m/s**, horizontal speed at or below **2.25 m/s** and tilt below about **29°**. The course is worth 1,000 points. Each centered ring earns up to 230 points, a soft touchdown up to 210 and a precise landing on the dock up to 100.

## Controls

In the [launcher](#bilingual-launcher), **Tab** switches tabs and **L** changes language. This guide uses the default Mode 2 layout. The left stick controls throttle and yaw, the right stick controls pitch and roll. [Radio](docs/joysticks/README.en.md) offers four layouts in both renderers. On a QWERTY keyboard, use **Space / Ctrl** for throttle, **Q / E** for yaw and the **arrow keys** to tilt the drone.

### In-flight music

GPS, Altitude and Angle share four tracks. Sport and Acro have four more. Stay in the other group for three seconds to crossfade to its playlist. Switching cameras keeps the current track. **Adaptive** music gets quieter at speed so you can hear the rotors. In manual flight you get fifteen seconds of ambient sound between tracks while airborne. [Playlists and durations](docs/v29/README.md)

| Both renderers | Keyboard | DualSense | Xbox |
|---|---|---|---|
| Next track | Shift + N | L1 + L3 | LB + LS |
| Cycle adaptive, off and constant music | Shift + M | L1 + R3 | LB + RS |
| Mute or unmute all sound | M (opens the map when navigation is available) | | |

### Vulkan controls

[Compare Chase and Cinema views on all three maps](docs/v35/README.md)

| In flight | Keyboard | DualSense | Xbox |
|---|---|---|---|
| Pause / resume when launched from the menu | Esc or P | Options | Start |
| End the flight and return to launcher settings | Esc then B | Options then Square | Start then X |
| Switch between demo and manual flight on the ground | Enter | Cross | A |
| Next site before takeoff | N | L1 + Right | LB + Right |
| Restart at the current site | R | Square in flight | X in flight |
| Cycle modes / toggle Sport and GPS | F / B | Right / L1 + Up | Right / LB + Up |
| Chase → FPV → Cinema | C | Triangle | Y |
| Top-down / return to previous view | V | L1 + Triangle | LB + Y |
| Weather / lighting | F5 / L | L1 + Down / L1 + Left | LB + Down / LB + Left |
| Toggle instruments | H | Left | Left |

You can switch cameras in free flight and in demos. In top-down view, **C**, **Triangle** or **Y** also restores the previous camera. Switching cameras keeps the current flight mode.

If you started the flight from the launcher, **Circle** on DualSense and **B** on Xbox also return to launcher settings while paused in Vulkan. **R** on the keyboard restarts the flight even when paused.

When starting a flight directly from the terminal, **P** pauses and **Esc** exits the game. **F6** toggles Christmas decorations when traffic is on (all Vulkan presets in the launcher except Eco). **T** toggles temporal antialiasing. **F9** shows FPS when the instruments are visible. **F11** toggles fullscreen and **F12** saves a PNG screenshot. In Perth, weather cycles straight from rain to variable conditions. [Vulkan flight guide in French](docs/v27/README.md#décoller)

### OpenGL controls

In OpenGL, **Esc** opens the pause menu. **T** changes the wind and **F6** changes the city frame rate target.

Flight controls follow physical key positions. The keyboard column uses a US QWERTY layout. On a French AZERTY keyboard, use **Z/S** for pitch, **Q/D** for roll and **A/E** for yaw. Keyboard throttle inputs are smoothed to avoid sudden jumps.

On Steam Deck, the game uses Xbox button prompts. The last column gives the physical controls. **LB/RB** mean **L1/R1**, **LT/RT** mean **L2/R2** and **LS/RS** mean pressing the sticks **L3/R3**.

| Action | QWERTY | DualSense (Mode 2) | Xbox (experimental) | [Steam Deck](#steam-deck) (experimental) |
|---|---|---|---|---|
| Navigate, select, go back | Arrow keys, Enter, Esc | D-pad, Cross, Circle | D-pad, A, B | D-pad, A, B |
| Throttle or climb and descend | Space, Ctrl | Left stick up/down | Left stick up/down | Left stick up/down |
| Yaw | Q, E | Left stick left/right | Left stick left/right | Left stick left/right |
| Pitch | W, S or Up, Down | Right stick up/down | Right stick up/down | Right stick up/down |
| Roll | A, D or Left, Right | Right stick left/right | Right stick left/right | Right stick left/right |
| Precision control | Left Shift | L1 | LB | L1 |
| Toggle Sport/GPS in manual flight | B | L1 + D-pad Up | LB + D-pad Up | L1 + D-pad Up |
| Brake in GPS or Sport | Release direction keys | Center right stick or hold R2 fully | Center right stick or hold RT fully | Center right stick or hold R2 fully |
| Gentle descent in GPS, Sport or Altitude | Left Shift + Ctrl | L2 with throttle centered | LT with throttle centered | L2 with throttle centered |
| Cycle chase, FPV and cinematic cameras | C | Triangle | Y | Y |
| Next launch site before takeoff | N | L1 + D-pad Right | LB + D-pad Right | L1 + D-pad Right |
| Top-down view in a city | V | L1 + Triangle | LB + Y | L1 + Y |
| Toggle city textures on Balanced or High | Y | Keyboard | Keyboard | Keyboard |
| Change lighting on High during flight or replay | L | L1 + D-pad Left | LB + D-pad Left | L1 + D-pad Left |
| Paris weather during flight or replay | F5 | L1 + D-pad Down | LB + D-pad Down | L1 + D-pad Down |
| Look around in FPV | Unavailable | Touchpad or hold R1 and use the gyro | Unavailable | Unavailable |
| [Cycle flight modes](#flight-modes) | F | D-pad Right | D-pad Right | D-pad Right |
| Toggle wind | T | D-pad Down | D-pad Down | D-pad Down |
| Toggle HUD | H | D-pad Left | D-pad Left | D-pad Left |
| Telemetry | F2 | D-pad Up | D-pad Up | D-pad Up |
| Pause | Esc | Options | Menu | Menu |
| Restart in flight | R | Square | X | X |
| End free flight | X | L3 | Press left stick | L3 |
| Replay while paused, during a crash or on the results screen | P | Create | View | View |
| While paused, return to launcher settings or the classic menu, depending on how you started | B | Square | X | X |
| Help in flight | F1 | Create | View | View |
| Settings | K on main menu or while paused | R1 while paused | RB while paused | R1 while paused |
| Toggle FPS and average frame time | F9, I or F3 | R3 | Press right stick | R3 |
| Frame time graph | Shift + F9 or Shift + I | Keyboard | Keyboard | Keyboard |
| Run benchmark from main menu | F10 | Keyboard | Keyboard | Keyboard |
| Open workshop from main menu | Tab | L1 | LB | L1 |
| Open Blackbox while paused, during a crash or on the results screen | J | L1 | LB | L1 |
| Replay from Blackbox | P or Enter | Cross | A | A |
| Suggested drill from Blackbox | N | Square | X | X |
| Ask Qwen4 for advice in Blackbox | Q | Triangle | Y | Y |
| Photo mode in flight, during a crash or in replay | O or F8 | Click touchpad | RB | R1 |
| Toggle fullscreen, save PNG | F11, F12 | Keyboard | Keyboard | Keyboard |
| Mute | M (map when navigation is available) | Keyboard | Keyboard | Keyboard |

The FPS counter appears in the upper right below the timer. If the function keys control media playback, try **Fn + F9**, press **I** or click **FPS** at the bottom of the main menu. The counter stays visible when you hide the HUD.

## DualSense calibration and testing

Automated tests use virtual controllers. To check a physical DualSense, start with a USB data cable, then repeat over Bluetooth.

1. Open **Manette et réglages** (controller and settings). Check the device name, connection type and movement of both dots. Choose **Calibrer les sticks** (calibrate sticks) or press **K** or **Square**.
2. Release both sticks while the game collects at least 24 samples, then confirm. Make two full circles with each stick along its outer edge and confirm again. The game stores one profile per SDL device ID in `local/`.
3. Check centering, direction and full range. Adjust the dead zone and exponential response curve. After connecting or calibrating, let the controls return to neutral before flying.
4. Press **V** or **Triangle** in settings and check that you feel the vibration. If the game recognizes your DualSense, try trigger resistance. It defaults to off. Switch it off again to restore normal trigger behavior.
5. Check the gyro readings and touchpad input in settings, then try both in FPV. Switch flight modes to check the light colors. Disconnect and reconnect the controller in flight. The game should pause when it disconnects.
6. If the controller is missing, check the SDL3 messages in the terminal. From your desktop session, run `lsusb -d 054c:` for USB and `grep -iE 'sony|054c|dualsense' /proc/bus/input/devices` to check input detection. Verify physical effects even when the driver reports support.

## Flight modes

The top left of the HUD shows the flight mode first and the camera second. **SPORT / FPV** keeps the flight assists from Sport mode. The stick layout stays the same across all five flight modes. In Mode 2, moving the left stick sideways controls yaw. The drone turns faster in Sport than in GPS.

| Mode | Right stick | Left stick up/down | When you center the sticks |
|---|---|---|---|
| GPS | Horizontal speed | Climb or descent rate | The drone brakes and tries to hold position and altitude. |
| Altitude | Tilt angle | Climb or descent rate | It levels out and holds altitude. Wind can push it sideways. |
| Angle | Tilt angle | Manual thrust | It levels out. You manage altitude and drift. |
| Acro | Roll and pitch rates | Manual thrust | It stops rotating and stays tilted. It can accelerate and lose altitude. |
| Sport | Higher horizontal speed | Faster climbs and descents | As in GPS, it brakes and tries to hold position and altitude. |

### FPV Freestyle & Acro

**Watch the Paris → Perth flight on a Radeon 780M.** Run `./jouer.sh --vulkan --freestyle` for a 2 min 38 s onboard flight. The drone performs a Split-S, a power loop, a Matty flip and a dive between buildings in each city. Both maps load before takeoff. The scene switches while the camera points skyward, preserving the drone’s flight state.

The Wayland/RADV test profile runs fullscreen at 1920 × 1200. Keep the window in focus. Press **Esc** to stop. Add `--record` to save a 60 fps MP4 with rotor and wind audio in `captures/`. Recording requires FFmpeg with libx264.

**ACRO / FPV works in free flight in Val d’Or, Perth and Paris.** The FPV camera works with [all five modes](#flight-modes). In Acro the drone does not self-level or hold position or altitude. The **Freestyle** preset in the workshop changes how the airframe responds. You can keep the **École** (training) preset while learning.

1. Take off in GPS over the lake in Val d’Or. Climb to about 30 m and let the drone settle.
2. In either renderer, select **FPV** with **Triangle** on DualSense, **Y** on Xbox or Steam Deck, or **C** on the keyboard. If the HUD already shows FPV, keep that view.
3. Release L1 or LB and press **D-pad Right three times** or **F three times**. From GPS you cycle through Altitude and Angle to Acro. From Sport it takes **four presses**. Check for **ACRO / FPV** at the top left.

**Level out.** Nudge the right stick to the right, then center it. The horizon stays tilted. Briefly push left to level out, then center the stick. Adjust the throttle with the left stick to hold altitude. The brake and gentle descent triggers are inactive in Acro.

**Your first roll.** Climb back up over the lake. Hold the right stick to one side through the roll, then center it just before the horizon comes back level. Correct any remaining tilt and add throttle. To return to GPS from Acro, press **D-pad Right twice** or **F twice**. You pass through Sport.

In **École de pilotage** (flight school), lesson 8 **Immersion FPV** uses GPS. Lesson 9 **Premiers pas en Acro** asks you to stay level for five seconds between 5 and 12 m. You can switch to FPV in that lesson. Each lesson locks the flight mode.

#### In-game Acro profile

In the launcher, select **Controls → Calibration & Acro profile**, then press **Tab**. Both renderers use this profile. In OpenGL you can also open the Acro settings from the pause menu. Adjust the FPV camera tilt and vertical field of view, then set the maximum rate and response curve for roll, pitch and yaw. The graph follows your stick position. Flight school keeps its own settings.

| From pause | Keyboard | DualSense | Xbox or Steam Deck |
|---|---|---|---|
| Open settings, then Acro | K then Tab | R1 twice | RB twice |
| Select and adjust a row | Arrow keys | D-pad | D-pad |
| Invert the selected axis | V | Triangle | Y |
| Reset the selected row | K | Square | X |
| Back to settings | Esc | Circle | B |

Try a 20° camera tilt with centered throttle. Increase expo on any axis that feels too sensitive near the center. A rate marked **châssis** follows the airframe selected in the workshop. The game saves one profile for the keyboard and one per SDL gamepad GUID. Controllers with the same GUID share a profile. [Camera preview](docs/v16/acro-camera.png) · [Response curve](docs/v16/acro-courbe.png).

#### Throttle settings for Angle and Acro

Open **Controls → Calibration & Acro profile** and press **Tab**. **Acro throttle** offers **Centered**, **Raw** or the configuration **file** setting. This override only affects Acro. Angle and the default Acro profile still use the setting below.

- **`raw_throttle = 0`** is the default. Keep it for DualSense, Xbox and Steam Deck. Centered throttle balances the drone’s weight in level flight. Once you tilt, adjust throttle to hold altitude.
- **`raw_throttle = 1`** enables experimental raw throttle for an RC transmitter with a non-centering throttle stick. Mid-stick no longer automatically matches hover thrust. If SDL3 recognizes the transmitter as a joystick, set up its four axes under [Radio](docs/joysticks/README.en.md). **Rest at bottom** leaves the throttle response unchanged.

After the first launch, close the game, edit the `raw_throttle` line in the file for your installation, then restart IKAROS. Set it back to `0` to restore the default.

| Installation | File to edit |
|---|---|
| Source build | [flight.cfg](flight.cfg) in the repository root |
| AppImage | `$XDG_DATA_HOME/ikaros/flight.cfg` or `~/.local/share/ikaros/flight.cfg` by default |
| Flatpak | `~/.var/app/io.github.Nide96.IKAROS/data/ikaros/flight.cfg` |

The same file contains mechanical parameters and PID gains. You can leave those unchanged while learning Acro.

### Sport mode

For a first run in Perth, take off in GPS and face away from the bridge toward the river. Switch to FPV with **C** on the keyboard, **Triangle** on DualSense or **Y** on Xbox. Engage Sport with **B** on the keyboard, **L1 + D-pad Up** on DualSense or **LB + D-pad Up** on Xbox. Release the shoulder button and push the right stick forward, or hold **W** on QWERTY (**Z** on AZERTY). The field of view widens as you accelerate and the camera compensates for some of the forward tilt. The gold bar below the speed readout shows horizontal speed relative to the airframe's maximum target speed.

In still air, the **École** (training) preset reaches **75.6 km/h** and travels another **23 m** after you center the stick. Leave room to stop before the bridge. Hold **R2** on DualSense or **RT** on Xbox to brake. If the stick is still forward when you release the trigger, the drone accelerates again. Use the same Sport shortcut to return to GPS.

In Sport, push the left stick fully up or hold **Space** for a target climb rate of **+12 m/s**. Pull the stick fully down or hold **Ctrl** to target **−8 m/s**. Small movements near center give finer control. To land, center the throttle and hold **L2** or **LT** (about **−0.86 m/s** in still air), or press **Left Shift + Ctrl**. Allow several meters to slow down before touchdown.

Sport also works in Val d’Or. Racing is an airframe preset in the workshop. Lessons and demonstrations keep their assigned flight modes. See the [Swan River FPV screenshot](docs/v06/perth-sport-fpv.png) and [measurements for each airframe](docs/JOURNAL.md#sport).

## Recording the three maps

The [2 min 58 sec film from 0.19](docs/media/flight-019/README.en.md) combines scripted flights with camera orbits around landmarks. The commands below recreate the [original two-minute film](https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/ikaros-tour.mp4) set to Grieg’s music.

[The capture script](tour.sh) records gameplay with no menus, titles, HUD, or desktop capture. You can jump between 18 chapters in any MP4 player that supports them. Scripted inputs drive the drone at 480 Hz. The onboard FPV camera works in all five flight modes.

In addition to the game dependencies, install FFmpeg with libx264 and AAC support, Python 3, NumPy, and SciPy. On CachyOS, the packages are `ffmpeg`, `python`, `python-numpy`, and `python-scipy`.

```bash
./tour.sh              # Radeon 780M, 1920 × 1080 at 60 fps
./tour.sh --apercu     # Active OpenGL renderer, 1280 × 720 at 30 fps
./tour.sh --verifier   # Check flight paths and impacts without rendering or encoding
```

You can also run `./challenge.sh --tour`. The default preset checks that the OpenGL renderer identifies itself as a Radeon 780M. It renders all 7,200 frames individually on High (Élevé) at 100% scale. The CPU handles H.264 encoding. For real-time game performance, use the benchmarks below. To check the edit and hear the full soundtrack, use `--controle` for a low-detail 480 × 270 preview at 2 fps.

| Time | Flight |
|---|---|
| 0:00 | Val d’Or in Angle mode, a GPS slalom, an FPV roll in Acro mode, and a slow-motion replay |
| 0:22 | Perth from the Swan River, a downtown flight, a rooftop landing, altitude hold, and a Sport pass under the Elizabeth Quay footbridge |
| 0:54 | Trocadéro, the Louvre, Notre-Dame, Pont d’Iéna, the Arc de Triomphe, and the Eiffel Tower at blue hour |
| 1:42 | A crash in FPV and from an external camera, a clipped gate, a fall into the lake, and a dive into the Seine |

[The music script](tools/grieg.py) renders Grieg’s *In the Hall of the Mountain King* offline. The 48 kHz stereo mix includes wind, rotors, impacts, and underwater sounds from the game. The MP4 metadata and the accompanying report include [map and music credits](CREDITS.md). If a video platform strips the metadata, include those credits in the description.

The default export writes `captures/IKAROS-Tour-Radeon780M.mp4` and a matching `.txt` report. The script checks the duration, resolution, tracks, chapters, and frame count before saving the files. If the names are already in use, it adds a suffix to keep earlier takes intact.

## Recording Astra 6.3 Challenge 04

On a system with a Radeon 780M, choose a cut from the terminal.

```bash
./challenge.sh --long   # Val d’Or and Perth, 1 min 48 s
./challenge.sh          # Perth trailer, 26 s
```

Both commands check that the active OpenGL renderer reports a **Radeon 780M**. They capture the game offscreen on High (Élevé) at 100% scale, 1920 × 1080 at 60 fps. Each take preserves previous exports. The matching `.txt` report lists the device and output format.

**1 min 48 s film** · `captures/IKAROS-Astra63-04-long-Radeon780M.mp4`. Compatible players show 14 chapters. The slalom ends on the Val d’Or dock, and the Blackbox shows the flight path. A visit to the workshop and photo mode leads into an Acro roll, a slow-motion replay, and a plunge underwater. At 1:04, the drone heads to Perth, lands on a rooftop, and flies under the bridge in Sport mode at blue hour.

**26 s trailer** · `captures/IKAROS-Astra63-04-Radeon780M.mp4`. The drone flies over the Swan River in daylight, banks through a turn on the GPS course, accelerates in Sport mode, and flies under the bridge in FPV. The final shot looks out over Elizabeth Quay.

Both cuts use scripted inputs at 480 Hz. The overlays show simulated horizontal speed and altitude. All audio comes from the game. The exporter works in an isolated temporary directory and never accesses your desktop, microphone, or personal flight logs.

The renderer produces one frame at a time for 60 fps playback. Use `--benchmark-perth` to measure real-time performance. FFmpeg encodes H.264 video on the CPU and 48 kHz stereo AAC audio. The metadata includes the [Perth credits](assets/perth/NOTICE.txt).

If the Radeon is unavailable, the default export stops before saving the MP4. Run `./challenge.sh --long --apercu` or `./challenge.sh --apercu` to preview either cut at 1280 × 720 and 30 fps on the available OpenGL renderer. The movie and report filenames end in `apercu` before the extension.

## Tests and benchmarks

Build the available targets and run CTest to check the game without flying.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
```

`menu_window` simulates controls and the return to the launcher. `menu_display` checks presentation with SDL’s dummy driver. Run `./jouer.sh --menu --check-display` to check your desktop. This 2D menu check does not measure 3D performance.

The [passage lighting check](docs/v81/lumiere.md) compares twelve pairs of sheltered and exposed points. It runs on the CPU with Embree 4 and the precomputed grids. To run it separately after building, use `ctest --test-dir build -R '^local_bake$' -V`. Check that the test is present and the log lists the zones it read.

### Vulkan benchmarks

**Historical results** · The figures below cover versions 0.18 through 0.20. Later reports on [reflections in banked turns](docs/v74/README.md) and [startup](docs/v75/README.md) describe development builds tested before the latest changes to Paris. To assess 0.40.0, check the version and GPU in a fresh report.

**[Phase 5 on Radeon 780M (FR)](docs/v43/README.md#mesure-sur-radeon-780m)** · With Medium capped at 60 FPS, the seven Acro maneuvers averaged 59.98 to 59.99 FPS across the three maps. All 6,480 phase 5 frames stayed below 20.83 ms. The [per-maneuver results](docs/v43/vols.csv) cover Val d’Or, Perth and Paris at 1920 × 1200 offscreen.

**[Phase 4 on Radeon 780M (FR)](docs/v42/README.md)** · Across two Paris backflip tests on Medium, the longest frame interval fell from 29.32 to 20.61 ms. All 480 frames with the adjustment stayed below 20.83 ms. During fast pitch rotations, the scene and reflections briefly render at 70% of each output dimension. These Vulkan tests used a 1920 × 1200 offscreen target. The [phase 3 fullscreen results (FR)](docs/v41/README.md) remain available.

**0.19.0-dev check on Radeon 780M** · One run per route with Vulkan RADV on Wayland at 1920 × 1200, Medium capped at 60 FPS. The [four FPV flights](docs/v37/vols-780m.csv) averaged 59.98 to 59.99 FPS. One frame out of 7,200 exceeded 20.83 ms, in Perth. All 4,800 frames from the [16 separate camera sequences](docs/v37/cameras-780m.csv) stayed below this threshold. These measurements cover flight rendering.

[Radeon 780M benchmark results for 0.18](docs/v36/README.md) · Paris, Perth and Val d’Or across four routes and four cameras. Medium caps the frame rate at 60 FPS. Compare work time before the frame limiter as well.

With the [local benchmark relay](docs/v16/relais-780m.md) running, use `python3 tools/campagne_780m.py` for three passes per route or add `--passes 1` for a quick check. Open `runs/campagne-780m-*.html` to see the frame time charts and all 16 screenshots.

Without the relay, run the two commands below from a Wayland desktop session on a Radeon 780M. Keep the game in focus.

```bash
python3 tools/mesurer_780m.py --sdl-gpu --medium --passes 1
python3 tools/mesurer_780m.py --sdl-gpu --medium --mondes --passes 1
```

Earlier builds · [Route results](docs/v27/mesures-780m.csv) · [Low passes over water](docs/v28/survols-780m.csv)

### OpenGL benchmarks

Before each benchmark, including **F10**, IKAROS checks the active OpenGL context and rejects software rendering such as `llvmpipe`, `softpipe` and `Lavapipe`. To require a specific GPU, write its name on one line in `local/benchmark-gpu.txt`. Use the name shown by `./jouer.sh --diagnostic` without the driver details in parentheses, for example `AMD Radeon 780M Graphics`. The Perth report analyzer also honors this setting. Reports identify the active renderer, game version and SDL video driver.

```bash
./verifier.sh
./jouer.sh --benchmark 1
./jouer.sh --benchmark 2 85
./jouer.sh --profile 2 85
./jouer.sh --profile 0
./jouer.sh --gallery 1920
./jouer.sh --film
```

`./verifier.sh` builds the project, runs the available CTest suites and Python relay tests, simulates menu navigation through SDL, renders the galleries offscreen, and checks the reference flight log. To reproduce the speed and braking measurements after building, run `ctest --test-dir build -V -R '^sport$'`.

**Render scale.** Both `--profile` and `--benchmark` accept an optional second number from 50 to 125 for the render scale on each axis. On a 1920 × 1200 display in fullscreen mode, `--profile 2 85` renders High (Élevé) effects at 1632 × 1020 while keeping the HUD at native resolution. The GPU and display size determine the default preset. On the 780M at 1920 × 1200, Val d’Or uses Balanced at 85% and both cities open on High at 100%. Press **K** in the main menu to adjust the first two settings. For a fair comparison, run profiles 1 and 2 at 85% on the same power source with the same applications open.

**Benchmark runs.** Keep the game in the foreground throughout the demo flight. IKAROS requests fullscreen mode with VSync off, discards the first two seconds, then writes a report to `runs/benchmark-<timestamp>.txt` and frame times to `runs/benchmark-<timestamp>.csv`. Each run keeps its own files. Press **F10** from the main menu to run the same course and return to the menu afterward.

The **BENCHMARK** banner marks the automated flight. Dynamic resolution and route guidance overlays are off during the test. Taking control with **×** on DualSense, **A** on Xbox, or **Enter** cancels the measurement and lets you fly. Losing focus pauses the test. Refocusing restarts the course from the beginning.

**Reading the results.** Check the renderer and resolution first. Frame times include time spent waiting on the graphics driver, and the desktop compositor can still cap the frame rate. Profiles 0, 1, and 2 default to 67%, 85%, and 100% scale per axis, respectively. The slider lets you override the scale independently. At 60 fps, the frame budget is 16.67 ms. Check the 95th and 99th percentile frame times as well.

**Gallery and short film.** The gallery saves PNGs in `captures/`. To force CPU rendering, run `LIBGL_ALWAYS_SOFTWARE=true ./jouer.sh --gallery 1920`. The `--film` command samples 34 seconds of simulation at 30 fps, synthesizes wind and motor sounds at 48 kHz, and writes `captures/IKAROS-Premier-vol.mp4`. **This command overwrites the previous film.** It uses no music or remote assets.

**Frame times.** Press **Shift + F9** to graph up to 240 frames. The 1% low (1 % bas) converts the average frame time of the slowest 1% of frames into fps, rounding the sample count up. Frame times include time spent waiting for presentation.

In Val d’Or, the workshop (Atelier) offers optional adaptive scaling. Two consecutive groups of 45 frames with at least six frames over 18.3 ms per group lower the scale by 5 percentage points. Five consecutive groups with at most one such frame per group raise it by 2.5 points, up to your chosen ceiling. The lower limit is 50%. The interface stays at the window’s native resolution.

## Local instructor

The rule-based debrief works without a service. To enable optional AI feedback, load the main Qwen4 model in EXL3 Studio with TabbyAPI on `127.0.0.1:5000`. Press **Q** in the Blackbox to request advice. You can also enable automatic debriefs in the workshop (Atelier). They are off by default.

If TabbyAPI requires authentication, set the `IKAROS_TABBY_KEY` environment variable for the game process to a user API key. Keep the admin key private. To enter the key at launch without saving it in shell history, run this from the game directory in zsh.

```zsh
(read -rs 'IKAROS_TABBY_KEY?Local Studio API key: ' && export IKAROS_TABBY_KEY && ./jouer.sh)
```

IKAROS checks the model name through `/v1/models` and never loads or unloads models. It sends only aggregate measurements from the selected flight to `/v1/chat/completions`, with no file uploads, proxy, or redirects. A valid reply contains one tip and a lesson number from 1 to 10. The instructor never controls the motors. The rule-based advice stays on screen if the connection fails, the model is missing, or the response is invalid. Live service integration and vibration feedback on a physical DualSense still need testing.

## Data

`local/commandes.txt` logs demo starts and handoffs to manual control, including the detection method and whether the controls were neutral. Each flight log in `runs/` pairs a 30 Hz CSV with a JSON summary that uses the `ikaros.flight.v1` schema. On long flights, the CSV and replay retain the last 20 minutes, while the summary covers the entire session. Keep each CSV and JSON pair together for replay. Blackbox is IKAROS’s built-in log viewer. It cannot yet import Betaflight recordings.

The flight model is empirical. A dedicated thread runs the simulation at a fixed time step of 1/480 s, while SDL polls inputs once per frame. Offscreen scenarios use the same integrator for deterministic runs. To rebuild the 3D model in Blender, run `./tools/blender.sh`. The game loads `assets/IK04.mesh` directly. The Blender source is in `assets/IK04.blend`.

See the [development log](docs/JOURNAL.md) for validation results and flight model limitations.
