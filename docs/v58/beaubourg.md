# Beaubourg · Paris · 0.22.0-dev

**Vol → Paris → Vol libre → 22 · Centre Pompidou**. Décollage sur la pente de la Piazza, face au Forum. Passe par les portes ouvertes du rez-de-chaussée. La galerie vitrée au-dessus de l’entrée est fermée. Côté sud, au-delà du bassin, tu rejoins Saint-Merri.

```sh
./jouer.sh --vulkan --medium --paris 22
```

This source build retains the previous 21 departure indices. The playable scene depicts the Piazza in use, before the [Centre's renovation](https://www.centrepompidou.fr/fr/le-centre-pompidou-se-metamorphose/le-projet-de-renovation-centre-pompidou-2030). The restored fountain and the occupied forecourt represent different dates. This is a reconstruction for flight, with no attempt to reproduce the current construction site.

## What changes in flight

| Location | Flyable scene | Limits |
| --- | --- | --- |
| [Centre Pompidou](https://www.rpbw.com/project/centre-georges-pompidou) | A new pair of resident meshes, 14 exposed frames, tapered gerberettes, cross bracing, west gallery, enclosed red escalators, east service pipes, external lift shafts, plant and four open cooling stacks | Only the entrance of the Forum is accessible. Gallery glazing, pipe bends, services and the roof deck use simplified sections. No internal galleries, collections or escalator operation. |
| [Piazza](https://www.centrepompidou.fr/fr/pompidou-plus/magazine/article/secrets-darchi-la-piazza-du-centre-pompidou) | Sloping pavement, upper street edges, stairs, air intakes, seats and the Atelier Brancusi pavilion | Access details, furniture, signs and displays are interpreted. The pavilion is an exterior model. |
| [Place Igor-Stravinsky](https://www.paris.fr/pages/la-fontaine-stravinsky-retrouve-son-eclat-decouvrez-ses-secrets-24204) | Surveyed pool outline, 16 abstract assemblies, animated water jets and impact ripples, terraced cafés, IRCAM brick and school elevations | Original abstract shapes stand in for the artworks of Niki de Saint Phalle and Jean Tinguely. The water moves. The mechanical parts remain fixed. Wall art is interpreted. |
| Saint-Merri | Nave, crossing, tower, gables, slate roofs, flying buttresses, stone ribs and window tracery | Exterior only. Small carvings and obscured roofs are approximate. |

Ten new pedestrian routes add 86 walkers. Two terraces seat 12 people at six tables. The path is flown with pedestrians, traffic and collisions enabled. As elsewhere in the game, fine decorative geometry has a shorter draw distance than the main collision surfaces.

## Survey and photographs

* The [IGN LiDAR HD](https://geoservices.ign.fr/lidarhd) tile [0652_6863](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0652_6863_PTS_LAMB93_IGN69.copc.laz) comes from the KE edition of 6 June 2025. The extractor checks its SHA-256 digest and crops 2,229,475 returns in a 320 × 400 m study area. Seven BD TOPO building footprints and the 603.56 m² hydrographic polygon `SURF_EAU0000000000144778` constrain the outlines. The scan caught the fountain dry. Water and jets are modelled separately.
* In metres, X = Lambert-93 east − 647900, Z = 6862100 − Lambert-93 north, Y = IGN69 elevation − 26.9. Y is a game coordinate. The museum's U axis is rotated 20.24° from X, with V along the façade. Eleven observed alignment points set the origin for the [13 structural bays](https://mediation.centrepompidou.fr/education/ressources/ENS-architecture-Centre-Pompidou/comment_ca_fonctionne/p2.htm) at 12.80 m spacing. The [Chenille](https://www.centrepompidou.fr/fr/pompidou-plus/magazine/article/secrets-darchi-la-chenille-du-centre-pompidou) uses six measured landings between Y = 9.03 and 44.28 m. Fitted cooling stack rims range from 63.55 to 63.59 m. Elevations of the nave and transept ridges are estimated independently.
* Ground returns constrain a separate Piazza height grid. The patch trims and retriangulates the ground, including the transitions to the existing streets. It keeps both sides of the Forum doorway open in collision queries. The earlier Halles patch is loaded first. Conflicting replacement records are rejected.
* Real [Piazza](https://panoramax.ign.fr/#pic=c1af568c-b83b-4e62-b950-81696788f57d) and [Stravinsky](https://panoramax.ign.fr/#pic=4f173e06-d8fc-4f9e-b299-4ca9568839ab) Panoramax images from 9 October 2025 provide samples of the glass gallery, Saint-Merri windows, IRCAM brick and paving. The generator checks both input hashes and rectifies four planar patches to derive detail from luminance and surface gradients. Two views of [rue Beaubourg](https://panoramax.ign.fr/#pic=0fac7ade-e35a-417a-920a-0d103068f4a1) and the [services](https://panoramax.ign.fr/#pic=7929f984-b4eb-4ced-a46b-1b1f3ababf7c) from 14 August 2025 guide the east elevation. See [credits and licences](../../assets/paris/NOTICE.txt). The game distributes the derived materials and fitted geometry. It does not contain the source panoramas.

## Reproduction

Use the Paris asset preparation environment and the previous packed city, including `halles.ikh`. The fitted control data is included. Rebuilding the overlay and the two Pompidou meshes requires no network access. The remaining 32 resident monuments, their distant meshes and the sky are copied byte for byte.

```sh
python3 tools/paris_beaubourg.py --root assets/paris --output build/beaubourg
cmp assets/paris/beaubourg.ikh build/beaubourg/beaubourg.ikh
cmp assets/paris/seine.ikp build/beaubourg/seine.ikp
cmp assets/paris/monuments.json build/beaubourg/monuments.json
```

Optional source extraction uses the same local IGN cache as `paris_pack.py` with laspy, lazrs, NumPy, SciPy, Shapely and the Paris vector readers. The photo step expects HD files named `hd260.jpg` (Piazza) and `hd135.jpg` (Stravinsky) in a separate directory. Use [the Piazza HD source](https://panoramax.ign.fr/api/pictures/c1af568c-b83b-4e62-b950-81696788f57d/hd.jpg) and [the Stravinsky HD source](https://panoramax.ign.fr/api/pictures/4f173e06-d8fc-4f9e-b299-4ca9568839ab/hd.jpg) above. A changed image requires a fresh check of the selected quadrilaterals.

```sh
python3 tools/paris_beaubourg_survey.py --output build/beaubourg/controls.json.gz
python3 tools/paris_beaubourg_photometry.py /path/to/photographs --output build/beaubourg/beaubourg.ikf
cmp tools/paris_beaubourg.json.gz build/beaubourg/controls.json.gz
cmp assets/paris/beaubourg.ikf build/beaubourg/beaubourg.ikf
```

## Height check

The local 0.21 audit supplies 10,687 paired 1 m cells at the Centre. For each cell, compare the maximum of the game's terrain, main building and resident monument surfaces against the same IGN class 6 reference height. Statistics are absolute vertical differences. These cells overlap the fitting data, so they describe agreement with that survey. They cannot establish independent survey accuracy, horizontal alignment, façade detail or clearance under overhangs.

| Build | Median | 90th percentile | More than 8 m |
| --- | ---: | ---: | ---: |
| 0.21.0-rc.1 | 4.062 m | 45.613 m | 4,022 |
| 0.22.0-dev, phase 2 | 0.290 m | 6.615 m | 444 |

Thin structures and the partly open sides still produce outliers. Sampling a space beside a beam instead of the beam itself can change the height by several floors. The physical checks therefore include separate traces through the doors, walls, roof, pavement and basin.

## Replaying the route

```sh
cmake --build build --parallel 4 --target pompidou_test ikaros_gpu
./build/pompidou_test --trace build/pompidou-reference.csv
```

The first command builds the game and test. The second runs the controller, collisions and road checks without a graphics context. The 90-second trajectory uses Acro commands at 60 Hz with eight physics steps per frame, a 78° FPV field of view, an 8° camera tilt, clear weather and no wind. It passes through two entrances, rises beside the Chenille, crosses the roof, descends along rue Beaubourg and circles the fountain. The route ends over the Piazza.

### Visible tour on the 780M

`./jouer.sh --vulkan --visite-pompidou` displays the full flight on the 1920 × 1200 panel. Keyboard focus may stay on a second screen. The game checks for a visible fullscreen surface before each frame and exits if the surface is hidden or minimized. Click the game and press Escape to cancel. No frame timings are exported.

With the confirmed local relay, use `python3 tools/codex_780m.py demander --attendre --passes 1 --sdl-gpu --medium --visite-pompidou` instead of launching the game directly. The visit writes a separate `pompidou-visite-v1` report. Run `python3 tools/verifier_halles.py --visite-pompidou REPORT.txt build/pompidou-reference.csv` with the printed report path. All positions, attitudes and pilot inputs in the rendered trace must match the controller's CSV byte for byte.

### Timed test

On the Radeon 780M Wayland test machine, choose **one** way to measure the route. The direct game command is `./jouer.sh --vulkan --benchmark-pompidou`. The confirmed local Codex relay accepts `python3 tools/codex_780m.py demander --attendre --passes 1 --sdl-gpu --medium --pompidou`. Keep the game in focus. Escape cancels the run. The relay checks the actual Vulkan device at startup and around the measured interval, requires fullscreen presentation and compares all 5,400 flight samples with the CPU trace.

```sh
python3 tools/verifier_halles.py --pompidou REPORT.txt build/pompidou-reference.csv
```

Replace the report filename with the printed path. Only the focused benchmark measures presentation. The separately rendered replay uses fixed resolution and includes synthesized aircraft audio.

## Local validation · 23 December 2026

The ThinkPad's internal panel displayed the full visit under Wayland at 1920 × 1200. All three active physical device checks returned AMD Radeon 780M Graphics (RADV PHOENIX). The keyboard remained on the other display. Two earlier attempts to start the focused benchmark stopped before takeoff. There is no measured frame rate for this visit.

The displayed trace and the CPU trace have the same SHA-256 digest, `8c1a2b7fd7c2e3273c764c6b8abbd401489b9b9bf86879aa00a56ddeae2e0c41`. The 90 simulated seconds cover 950.7 m in 3D with a peak speed of 57.7 km/h. The physical checks include 42 swept probes and 1,721 local road samples. The separate replay uses the same FPV trace and a 48 kHz audio track. Its encoded frame rate is independent of the display run.

The local evidence directory is `captures/pompidou-022/`. Open `index.html` there to see the replay, route map, chapter controls and 28 before/after pairs with matching camera and light settings. The files are generated locally and are outside the game assets.
