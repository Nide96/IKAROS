# IKAROS 0.54 · Along the Seine

[Français](README.md) · **English** · [Installation](../../README.en.md#play-without-compiling) · [Credits](../../CREDITS.md#paris-et-radiocommandes-051-à-054) · [Previous release](../v119/RELEASE.md#english)

**35 new launch sites bring Paris to 94.** For a first flight, pick **60 · Port des Invalides**. Skim past the tables on the barges and drop towards the water to see how the reflections change. For a chase, try **91 · Pont de la rue Legendre**. Leave room for the train. Its carriages have collision geometry.

> **First launch** · Building from source can take a few minutes, depending on your hardware. The first flight may also take longer while the driver builds its shader cache, including on AppImage and Flatpak.

![The riverside at Les Invalides, pedestrian paths, tunnels and birds in IKAROS](quais.webp)

## From 0.50 to 0.54

| Milestone | What changed |
|---|---|
| 0.51 · First flight | At Pont d’Iéna, the time trial banner now has a solid background and a clearer restart prompt. A ten-minute study was designed to follow new pilots from takeoff to their first timed run. The five beginner sessions are still pending. |
| 0.52 · Preflight | Developer tools check axes, switches and stick position on reconnect, then compare three timed runs using flight logs. Automated checks covered 32 configurations and 64 simulated reconnects. A two-pilot comparison is still pending. |
| 0.53 · Low flight | Steadier first-person camera in GPS mode, updated reflections in both renderers, new passages and street-level detail in Paris. |
| 0.54 · Radios | USB diagnostics in the launcher, guided Linux permissions and a default RC-N profile for first-time pilots. Takeoff and flight confirmed with a physical RC-N3. |

Versions 0.51 to 0.53 were development milestones. The original [0.50.0 packages](https://github.com/Nide96/IKAROS/releases/tag/v0.50.0) remain available.

## Flying the updated map

Numbers refer to the Paris flight plan. Passage tests check both the clearance along a route and collisions against the surrounding structure.

| Area | Route and fixes |
|---|---|
| **6th** | **65–68**. Passage Dauphine, Rue de Nevers and Cour du Commerce Saint-André now have seven covered entrances and six open-air links. The Institut wing aligns with Rue de Seine. Eight columns frame seven openings at the Odéon. |
| **Île de la Cité** | **71–74**. Upper pavements from Quai de l’Horloge and Quai des Orfèvres meet Pont Neuf. Both lower paths are clear. Try 1.60 m above the cobbles. The Notre-Dame presbytery has a rebuilt gable, roof and planted garden. |
| **18th** | **69–70**. Fly through the arch at Passage des Abbesses or the entrance to Cité Germain-Pilon. The latter is a dead end. Steps and handrails follow the grade on Rue Foyatier and Rue Chappe. |
| **15th** | **Pont de Grenelle**. Short ripples used to break up the reflection of the bridge deck and nearby buildings. The new water filter limits distortion while preserving light on the ripples. |
| **14th** | **83–86, 89, 93 and 94**. Rebuilt openings at Fernand-Holweck, Moulin-des-Lapins, Portiques d’Orléans and Vercingétorix. Follow 748 m of the Petite Ceinture from Jean-Moulin to Didot beneath Rue des Plantes. No scheduled trains run here in the game. |
| **17th** | **75–82, 87, 88, 90–92**. Courtyard entrances, the Tapisseries steps and the Batignolles cutting. Two regional trains with five and six cars run on routes of about 1.87 km each beneath Legendre and Cardinet, towards Berthier and Saint-Lazare. Their schedules are fictional. |

![Before and after views of Montmartre, the Odéon and the Notre-Dame presbytery](patrimoine.webp)

[Trains and the Petite Ceinture](trains.webp) · [Shop windows on Rue Rambuteau](rambuteau.webp)

### Riverbanks and streets

The promenade spans 2.16 km across 29 segments with 241 walkers and 63 joggers. At Les Invalides, look for two barges, a motor launch and a food kiosk. Mallards and Canada geese react to the drone. Visibility varies with distance and weather.

New supports, kerbs and lighting mark the openings under Pont Royal, Pont du Carrousel and Pont des Arts. The first **52 m** of the Tuileries tunnel are open. A construction barrier marks the end of the modelled section.

Start at **64 · Rue Rambuteau** for outdoor dining and shops. Eleven windows have deeper displays and 31 awnings carry fictional names. Other changes include arcade thresholds, paving towards Beaubourg, street furniture, trees, pedestrians and façade relief at Haussmann and Rivoli. Detail varies by renderer and neighbourhood.

## Flying with a DJI controller on Linux

| Model | Connection and test coverage |
|---|---|
| **RC-N3** | USB serial tested on CachyOS. Both sticks, wheel, selector and four buttons detected. USB reconnect, takeoff and flight confirmed by the pilot. |
| **RC-N1 and RC-N2** | Simulated tests. The RC-N2 profile can also use five axes without buttons. Physical units still need testing. |
| **DJI FPV Remote Controller 2 and 3** | Linux must expose a joystick with at least four axes. Select it and calibrate in **Radio**. Tested with virtual SDL joysticks only. |

For **RC-N** radios, start with a source build. The AppImage relies on host access to serial ports. Flatpak keeps its sandbox and does not expose RC-N serial ports by default. Physical tests used a source build. SDL joystick access is separate.

1. Keep the aircraft off. Use a USB data cable in the lower USB-C port on the RC-N3 and power up the controller.
2. Open **Radio → USB diagnostics**, choose **RC-N3** and select **Enable RC-N** for this session. If Linux denies access, open **RC-N USB access**. The optional helper requires Python 3, Polkit and udev. Unplug and reconnect after installing the rule.
3. Check the gauges, then leave diagnostics with **Esc**. With no saved selection, Mode 2 uses self-centering throttle and a 5% dead zone. A saved selection, including “Auto · Gamepads”, takes priority. If needed, choose the RC-N under **Device**, calibrate and save.
4. Start a GPS flight. Center both sticks, then push the left stick up. In free flight, **B** switches to Sport and back to GPS. **F** cycles through the modes. To do this on the radio, assign **Switches → Next flight mode**. The physical selector is unassigned by default.
5. After signal loss, center the controls before resuming manually. Pause and in-flight reconnect were tested with a virtual radio.

From source, run `./jouer.sh --rc-n3` to enable the RC-N3 when the launcher starts. With the AppImage, pass `--rc-n3` as the first argument. This applies to the current session only.

![Launcher with simulated RC-N3 input and throttle on the left](radio.webp)

## Measurements and limits

**Camera.** Across 528 frames of a scripted flight beneath Pont d’Iéna, vertical camera movement in GPS fell from 2.083° to 0.129° between the 0.51 and 0.53 prototypes. Both versions produced the same 1,728 rows in the Acro regression test. The 18 TII Racing recordings and the 96 simulated rolls are separate datasets.

**Radeon 780M.** The street-level development route used 16 sequences of 180 intervals each, Wayland at 1920 × 1200, Vulkan Extreme 110%, TAA and 4× MSAA. The run averaged **59.17 FPS**, with a **44.67 FPS** 1% low and a **41.23 FPS** minimum by the café terrace. None of the 2,880 intervals exceeded 25 ms. This single 0.53 run does not guarantee 40 FPS across Paris or measure the 0.54 packages.

The earlier 0.53 bridge tests used different presets on the same laptop. Each figure is the median of three passes in FPS.

| Route | Vulkan Balanced | OpenGL High 100% |
|---|---:|---:|
| Iéna in GPS | 69.52 | 83.93 |
| Grenelle | 70.08 | 75.31 |
| Seine | 87.39 | 92.36 |
| Rivoli | 80.40 | 62.69 |

Use these figures to choose a preset on this laptop. The settings differ, so the results cannot rank the renderers at equal quality.
