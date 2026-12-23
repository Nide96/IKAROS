# Paris · Grand tour · 0.22.0-dev

[Carte et galerie en français](../media/paris-022/README.md) · [Map and gallery in English](../media/paris-022/README.en.md) · [Sculptures](../v61/sculptures.md)

Depuis la racine du projet sur la machine de test, lance `./jouer.sh --vulkan --visite-monuments`. Le jeu passe en plein écran pour 11 min 30 de vol FPV. Laisse la fenêtre visible. Le clavier peut servir sur un autre écran. Clique dans le jeu et appuie sur **Échap** pour quitter la visite.

## Route

The [grand tour](../../src/monuments_course.hpp) starts from Paris pad 30. It reuses selected targets from the five district flights, with its own timings, turns and connecting legs. There is one vehicle, one take-off, one city clock and one first-person camera. The aircraft is still flying when the tour ends at République.

| Flight time | Landmarks |
| --- | --- |
| 00:00 | Luxembourg pond and sailboats, then the Latin Quarter |
| 00:58 | Saint-Michel, the chimeras, the archangel and the Virtues |
| 01:37 | Sainte-Chapelle, lower porch, stained glass and eastern gable |
| 02:13 | Seine crossing towards Saint-Germain-l’Auxerrois, its porch and the belfry |
| 03:23 | Louvre pyramid, Carrousel skylight and the two large Tuileries pools |
| 04:59 | Palais-Royal, Buren columns, gallery and garden |
| 06:03 | Medici column, Bourse portico and glass dome |
| 06:41 | Nelson Mandela Garden, Les Halles, Saint-Eustache and the Canopée |
| 07:58 | Fontaine des Innocents, Place du Châtelet and Tour Saint-Jacques |
| 09:10 | Saint-Merri, Stravinsky, the Piazza, Pompidou Forum, Chenille and roof |
| 10:32 | Rue de Turbigo towards the lion, allegories and Marianne at République |

Times are relative to the simulated take-off. The physical track covers **9,893.46 m**. The gallery map samples this track at 4 Hz in the same east/south frame as the city. Stills use independent camera positions for detail.

## Reproduction

The [district controller](../../src/district_course.hpp) interpolates targets, sends stick commands to the Acro model and advances eight physics ticks per sample. The lens uses the body orientation with an 8° mount and a 78° field of view. Traffic and collisions are enabled throughout. The test profile fixes daylight and clear weather, removes wind and uses unlimited battery for this continuous inspection.

The following checks need no graphics device. Use a new output directory for each trace.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target monuments_test
folder=$(mktemp -d build/grand-tour.XXXXXX)
build/monuments_test --trace "$folder/reference.csv"
build/monuments_test --trace "$folder/repeat.csv"
cmp "$folder/reference.csv" "$folder/repeat.csv"
python3 -m unittest discover -s tests -p 'test_pompidou_780m.py'
```

The [test](../../tests/monuments.cpp) checks 331,200 ticks and 41,400 output samples. It rejects loss of flight, collisions, water entry, a step longer than 47 cm between frames or a body rate above 3.2 rad/s. It checks 34 targets in order, requiring 18 samples within 30° of the lens axis and within a site-specific range. This is a geometric test. It does not infer actual visibility through occluders.

## Display and timing

Use the [local relay](../v16/relais-780m.md) on the configured ThinkPad. The full-screen visit and the optional timed offscreen benchmark are separate requests. The visit writes only the trajectory, sticks and display checks. The benchmark includes host waits and the 60 FPS limiter. Results from other district routes are not comparable to the complete tour.

To verify a completed visit, replace TIMESTAMP and REQUEST with the identifiers from its report.

```sh
python3 tools/verifier_halles.py --visite-monuments runs/monuments-visite-TIMESTAMP.txt runs/reference-monuments-REQUEST.csv
```

### ThinkPad verification · 23 December 2026

The 0.22.0-dev full-screen visit completed at 1920 × 1200 on Wayland. All three checks of the active Vulkan physical device returned **AMD Radeon 780M Graphics (RADV PHOENIX)** with RADV. The Medium dynamic profile used TAA and 4× MSAA. The window had focus on all 41,400 frames.

The displayed trajectory and the CPU reference matched byte for byte at seven decimal places. They covered all 16 reporting sectors and 34 framing checks. The simulated peak speed was 26.22 m/s. Timing was disabled for the visit, so these results establish continuity and device selection only.
