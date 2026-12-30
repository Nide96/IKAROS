# IKAROS 0.67.0 · In the drone’s wake

[Français](README.md) · **English** · [Linux setup and controls](../../README.en.md) · [Tuileries to Notre-Dame course](../v147/README.en.md)

> **Linux x86-64.** The 0.67 Paris footage and performance measurements come from development build **0.67.0-dev**. The replay and results examples were recorded in 0.64. The packaged binaries may perform differently.

**Flatpak** · 0.67.0 uses the `stable` branch. If you also install a preview build, both branches share your pilot profile. [Select a branch at launch](../../packaging/linux/README.md#flatpak-branches-and-shared-profile)

The pontoon at Iéna points straight at a bridge pier. Either arch will do. In GPS mode, pick a side and line up your approach. Then try the same stretch in Sport. To earn gold, you’ll have **8.2 seconds** to clear all four gates.

[![A barge leaves two trails of foam on the Seine near Pont d’Iéna and the Eiffel Tower](images/sillage.jpg)](images/sillage.jpg)

*Paris in Vulkan, version 0.67. When the barge turns, you can trace the bend in its wake.*

## First flight under Pont d’Iéna

1. **On the home screen**, press **I** to open **Discover Iéna**, then **Space** to start. You’ll be in GPS mode at Paris site 01.
2. **At the pontoon**, hold **Space** or push the left stick up to climb to 2 m. Release the controls. Watch the speed reading in m/s to see when the drone settles into a hover.
3. **On approach**, move sideways to line up with either arch. The marker switches sides as you cross the centreline of the pier. If the guide prompts you to brake, release the controls before adjusting your line. Hold your heading until you clear the bridge.
4. **Beyond the bridge**, keep exploring or press **F4** for the **Iéna river dash**. Descend towards the river in Sport FPV. The turquoise gate starts the clock. Clear the three gold gates, climbing out as you leave the arch.

The guide reads your movements and leaves you in control. Toggle it with **G**. In OpenGL, this also toggles the markers. If you miss the arch in free flight, **R** takes you back to the pontoon.

| Action | Keyboard | DualSense | Xbox |
| --- | --- | --- | --- |
| Toggle the guide | G | L1 + Circle | LB + B |
| Switch between free flight and time trial | F4 | L1 + Square | LB + X |
| Step back or forward by 0.25 s in replay | ← / → | D-pad ← / → | D-pad ← / → |
| Pause or resume replay | ↓ | D-pad ↓ | D-pad ↓ |
| Skip replay or watch it again from the results | Space | Triangle | Y |
| Practise the suggested sector from the results | R | Square | X |
| Restart the full course from the results | Enter | Cross | A |

## See why you missed a gate

In manual flight, a crash or missed gate starts an FPV replay that takes you back **up to five seconds**. If the flight lasted two seconds, you can watch it from takeoff. Press **←** to step back a quarter of a second and hold the frame. The sticks and speed follow the replay. The diagnosis and tip describe the final incident.

| Replay at Iéna | Suggested practice sector |
| :---: | :---: |
| [![Paused replay before a miss to the right, showing both stick positions](images/relecture.jpg)](images/relecture.jpg) | [![Results screen at Iéna suggesting another attempt at sector two](images/secteurs.jpg)](images/secteurs.jpg) |

*French interface, recorded in 0.64. On the left, step back to bring the gate into view. On the right, sector 2 accounts for the biggest time loss.*

In the Tuileries Tunnel, the game checks your height against the tunnel centreline, even on the ramp. Fly too high before gate 6 and the replay will prompt you to descend towards that line. Look for the point where you started climbing, then practise that sector.

**Vulkan** keeps the last few seconds in memory. If the controller disconnects, the flight or replay pauses. If you’ve already finished, the results stay on screen. To resume your flight, centre both sticks, release the triggers and press **Cross** or **A**. On a keyboard, press **Enter**. **OpenGL** uses the Blackbox for replay. Flight school and the studio keep their own playback controls.

## Race your ghost

In the launcher, select **Flight → Time trials → Ghost → Personal best**. Finish a full run without assistance and start another one. During the run, the gap is the distance along the course in **metres**. At the end of each sector, the clock shows the **cumulative time difference in seconds**. When you get close, the ghost fades so you can see the gate.

Your first finish gives you sector times. Once you have a personal best, the game compares every sector with **one complete run**, the record you held before takeoff. You might finish 0.8 s ahead overall while losing 0.2 s under the bridge. The results can then suggest practising the arch with **R**. Practice leaves your record intact.

Select **Imported** to race someone else’s ghost. The results still use your own record to recommend a sector.

## Through the tunnel to Notre-Dame

On the home screen, press **C**, select **Paris → Tuileries to Notre-Dame**, then press **Enter** and **Space**. This **2,021 m** course has **12 gates** and **3 sectors**. To focus on the tunnel, go back home and press **U**, then **G** for free flight from site 95 or **S** for the eight-gate sprint.

| Gallery and Bend | Banking around Vert-Galant |
| :---: | :---: |
| [![Eye murals frame a gate in the Tuileries Tunnel](images/tuileries.jpg)](images/tuileries.jpg) | [![A low bank towards a blue ring above the Seine](images/vert-galant.jpg)](images/vert-galant.jpg) |

In the tunnel, the lights alternate between the two walls near gates 3 and 4. Past the Louvre, aim for the blue ring above the river. In Vulkan, a second dark ring no longer appears in the water. Local ripples break up reflections around the piers at Iéna and on both sides of the island at Pont Neuf.

## Explore the river in Vulkan free flight

Press **C** to cycle between Chase, FPV and Cinema. **V** switches to Top-down and back to the previous view. **L** changes the lighting. Use **H** to show the instruments and **F9** to display the frame rate. **ALT. SEINE** measures height above the river, even when you fly over a boat.

| Rotor wash at Iéna | Trees and stonework at Petit-Pont |
| :---: | :---: |
| [![A hovering drone disturbs the surface of the Seine](images/iena.jpg)](images/iena.jpg) | [![Tree trunks, grass and the stone river wall near Petit-Pont](images/petit-pont.jpg)](images/petit-pont.jpg) |

- **At Iéna**, hover low over the water in an external view. Move sideways, then climb. Four patches of rotor wash respond to individual motor speeds, bank angle, air movement and drone speed. The effect fades out above 3.5 m.
- **Along the quays**, allow clearance for six ladders and twelve mooring rings added across six stretches of wall. You can hit them. Dry stone and damp joints trace the waterline.
- **At Petit-Pont and Vert-Galant**, the game draws three stretches of ground using the same geometry it checks for collisions. Look for bark, roots, grass and lanterns along the promenade. Seven tree crown shapes share the same motion across the main view, reflections and nearby shadows.

[![Lights on a floating terrace stand out against the Eiffel Tower at blue hour](images/tour-eiffel.jpg)](images/tour-eiffel.jpg)

*At blue hour, fly along the side of the hull facing the channel. Follow the reflected lights towards the bridge.*

## Running from source on Linux

After installing the [build dependencies](../../README.en.md#build-from-source), run one of these commands from the project root. The script builds the game on first launch.

| Goal | Command |
| --- | --- |
| Choose your renderer, quality preset and controller | `./jouer.sh` |
| Set up the full time trial to Notre-Dame | `./jouer.sh --cathedrale` |
| Start at Iéna in Vulkan with adaptive resolution | `./jouer.sh --vulkan --paris 1 --balanced` |
| See the Seine on Extreme 110% | `./jouer.sh --vulkan --paris 1 --extreme-110` |

## Performance and limitations

These results come from **development builds** on an **AMD Radeon 780M Graphics**, using RADV PHOENIX under Wayland. The uncapped offscreen Vulkan test used Extreme 110%, traffic, TAA and 4× MSAA. The engine rendered at 2,112 × 1,320 for a 1,920 × 1,200 output. Each build ran 20 flyovers of 96 frames and three laps of 3,608 frames each. All 12,744 frames were timed before video capture.

| Sequence | Version | Average | P99 frame time | Slowest frame |
| --- | ---: | ---: | ---: | ---: |
| Paris flyovers | 0.66 | 60.35 FPS | 23.43 ms | 27.35 ms |
| Paris flyovers | 0.67 | 59.16 FPS | 21.65 ms | 25.39 ms |
| Tuileries to Notre-Dame | 0.66 | 68.01 FPS | 21.77 ms | 28.20 ms |
| Tuileries to Notre-Dame | 0.67 | 66.01 FPS | 21.58 ms | 24.77 ms |

Average FPS fell on both routes. The P99 frame time, the threshold within which 99% of frames completed, improved slightly. One frame exceeded 25 ms in 0.67. Results vary across runs. These tests establish no minimum frame rate and do not measure display or input latency. Try **Balanced** first if you need to reduce the rendering load.

Rotor wash and boat wakes change reflections and foam. The game simulates neither the full volume of water nor a force pushing back on the drone. The wash can be subtle at some angles. Roots can look angular up close, and fine leaves may shimmer in motion. Controller disconnect tests used virtual devices.

## Since 0.62.2

| Version | What to try |
| --- | --- |
| 0.63 | Fly under Pont d’Iéna with guidance, race your ghost and replay a missed gate. |
| 0.64 | Pause the replay, check your sticks and practise the suggested sector. |
| 0.65 | Follow the tunnel lights and the single blue ring above the water at Vert-Galant. |
| 0.66 | Fly along the new quay fittings and watch the leaves move in reflections and shadows. |
| 0.67 | Vary the rotor wash close to the water and follow a barge’s wake around a bend. |

© IGN · Immergis / Ville de Paris · © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) · © 2026 Codriver / 9570-6198 Québec inc. ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). [Map credits](../../CREDITS.md) · [Adapted data](../../assets/paris/NOTICE.txt) · [ODbL](../../assets/paris/)
