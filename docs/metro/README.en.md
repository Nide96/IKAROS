# Last train · Barbès → La Chapelle

**IKAROS 0.70.0-rc.1** · [Français](README.md) · [Install on Linux](../../README.en.md#play-without-compiling) · [Controls](../../README.en.md#controls)

[![A Line 2 train leaves Barbès above Boulevard de la Chapelle](images/viaduc.jpg)](images/viaduc.jpg)

The train waits at the platform for three seconds. You then have **83 seconds** to follow it to La Chapelle in Sport mode. The tricky part is the approach to the station. If you wait until the cab fills the screen to slow down, you’re already too close.

## Your first run

1. Press **M** or select **Follow line 2** on the home screen. On a controller, press **L3**. The challenge requires Vulkan. For a free flight without scoring, use the Barbès shortcut below.
2. Press **M** in the briefing to expand the map. Find the curve above the railway tracks and check where braking begins. Return to the flight plan and launch with **Space**, **Options** or **Start**.
3. In flight, press **Enter**, **Cross** or **A** to start. Stay about **6 m** behind the train. Keep the entire rear cab in the frame and watch the speed difference. Make small corrections through the curve.
4. Slow down before the train stops at La Chapelle. The results break down into tracking (40 points), framing (25), longest uninterrupted shot (20) and smoothness (15).

| Passing the other train | Replaying the same moment |
| :---: | :---: |
| [![Distance, speed and tracking time around the rear cab](images/mission.jpg)](images/mission.jpg) | [![The replay timeline shows the passing train at 22 seconds](images/replay.jpg)](images/replay.jpg) |

**Review your record.** On the start or results screen, press **Space** (**Triangle** or **Y**) to replay your best saved flight. Press **P** to pause, **←** or **→** to skip five seconds, and **Space** to return. Your score and 2,592 positions are saved together in `local/derniere-rame.txt` under the profile directory. A tie keeps the earlier flight. Your Saint-Lazare record is separate.

## Four free-flight stops

The Paris flight area has grown from **53.81 to 62.85 km²**, an extra **9.04 km²** since 0.67.0. All 95 numbered launch sites retain their IDs. Flight planning now lets you search 5,358 streets and 90 landmarks. The extensions cover **parts** of these districts. Haze builds gradually at the boundary.

| 11th · Cirque d’Hiver | 12th · Gare de Lyon |
| :---: | :---: |
| [![The polygonal façade and main entrance of Cirque d’Hiver](images/cirque.jpg)](images/cirque.jpg) | [![The station forecourt and clock tower](images/lyon.jpg)](images/lyon.jpg) |
| 20th · Place Gambetta | 18th · Jules Joffrin |
| [![Fountain and town hall at Place Gambetta](images/gambetta.jpg)](images/gambetta.jpg) | [![The 18th district town hall at Jules Joffrin](images/mairie.jpg)](images/mairie.jpg) |

- **11th** · Look up Cirque d’Hiver, then follow Boulevard Voltaire towards Saint-Ambroise and Place Léon-Blum. [Squares](../../tools/paris_onze_places/README.md) · [Churches](../../tools/paris_onze_eglises/README.md)
- **12th** · Start on the Gare de Lyon forecourt. Try the central door of Hall 1 about two metres above ground. For a second trip, look up Marché Beauvau or Viaduc des Arts. [Station and district](../../tools/paris_douze/README.md)
- **20th** · Fly through the Père-Lachaise gate in GPS mode or take off at Place Gambetta. Look for the spire of Notre-Dame-de-la-Croix. [Ménilmontant](../../tools/paris_vingt/README.md) · [Père-Lachaise](../../tools/paris_vingt_lachaise/README.md)
- **18th** · Follow Rue du Mont-Cenis from Jules Joffrin. At dusk, drop down to window level. In Barbès, follow the viaduct and look north for the Lariboisière courtyard. [Streets](../../tools/paris_nord18/README.md) · [Line 2](../../tools/paris_ligne2/README.md)

| Gare de Lyon clock tower | Rue du Mont-Cenis |
| :---: | :---: |
| [![The station clock at roof level at blue hour](images/beffroi.jpg)](images/beffroi.jpg) | [![Lit shop windows along Rue du Mont-Cenis](images/cenis.jpg)](images/cenis.jpg) |

**Take off from your street.** If the spot is blocked, check the distance to the suggested alternative. Press **F** or **R3** to preview a nearby point. **Enter** saves it to the flight plan and **Esc** cancels. If the suggested location is a numbered launch site, **F** selects it directly. Collision checks remain active.

## Source build shortcuts

```bash
./jouer.sh --menu --last-train
./jouer.sh --vulkan --derniere-rame
./jouer.sh --vulkan --barbes
./jouer.sh --vulkan --gare-de-lyon
./jouer.sh --vulkan --gambetta
./jouer.sh --vulkan --pere-lachaise
./jouer.sh --vulkan --jules-joffrin
./jouer.sh --vulkan --clignancourt
```

For the AppImage, replace `./jouer.sh` with `./IKAROS-0.70.0-rc.1-x86_64.AppImage`. For Flatpak, use `flatpak run --user --branch=rc io.github.Nide96.IKAROS`. Both Flatpak branches share [the same profile](../../packaging/linux/README.md#flatpak-branches-and-shared-profile). Close other versions before playing.

## Performance and limitations

One pass per route and development version on a Radeon 780M, offscreen Vulkan Extreme 110%. Internal resolution 2,112 × 1,320, output 1,920 × 1,200, TAA and 4× MSAA. Capture time is excluded. P99 is the frame time at or below which 99% of frames completed.

| Route | Frames per pass | FPS 0.69.1-dev | FPS 0.69.2-dev | P99 in 0.69.2-dev |
| --- | ---: | ---: | ---: | ---: |
| Barbès | 3,264 | 82.90 | 83.51 | 16.61 ms |
| Last train | 5,182 | 81.41 | 81.14 | 15.39 ms |
| Ornano | 3,264 | 73.90 | 75.33 | 17.81 ms |

The slowest frame at Simplon took 24.49 ms. RC1 packages, fullscreen runs and longer sessions may perform differently. Train movements are simulated. The route, buildings and interiors are adapted for flight. Fingers and café tableware look simplified at close range.

Vulkan screenshots from the game. The 11th, 12th, 20th and Jules Joffrin views come from 0.68.1-dev through 0.68.4-dev respectively. Metro and Mont-Cenis views come from 0.69.2-dev. © IGN · Ville de Paris / Immergis · © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) · ODbL 1.0 · © 2026 Codriver / 9570-6198 Québec inc. ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). [Credits and licenses](../../CREDITS.md)
