# IKAROS · The First Flight

[Français](README.md) · **English** &nbsp; | &nbsp; [Quick start](#quick-start) · [FPV & Acro](#fpv-freestyle--acro) · [Steam Deck](#steam-deck) · [Linux compatibility](#linux-compatibility) · [Controls](#controls) · [Xbox](#experimental-xbox-support) · [Credits](#credits-and-licenses)

**FPV drone simulator for Linux** · [0.13.0-rc.1](https://github.com/Nide96/IKAROS/releases/tag/v0.13.0-rc.1) · C++20 · OpenGL · SDL3

Fly the gates over Val d’Or, skim the water under Elizabeth Quay Bridge in Perth or follow the Seine to the Louvre. All three maps run offline with a keyboard or controller. The simulator is experimental, especially the Paris map.

<p align="center">
  <a href="https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/ikaros-tour.mp4">
    <picture>
      <source media="(prefers-reduced-motion: no-preference)" srcset="https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/perth-fpv.webp">
      <img src="docs/media/perth-blue-hour.jpg" width="100%" alt="FPV flight over the Swan River under the lights of Elizabeth Quay Bridge in Perth. Open the full three-map tour.">
    </picture>
  </a>
</p>

**[▶ Two-minute gameplay tour](https://raw.githubusercontent.com/Nide96/IKAROS/main/docs/media/ikaros-tour.mp4)** · MP4, 540p, 30 fps, 9.9 MB · [Full HD cover image](docs/media/perth-blue-hour.jpg)

### Explore the three maps

| [Val d’Or](#your-first-15-minutes) | [Perth](#flying-in-perth) | [Paris](#flying-in-paris) |
|:---:|:---:|:---:|
| [![Close-up of the quadcopter flying over a mountain lake](docs/media/val-d-or.jpg)](docs/media/val-d-or.jpg) | [![Aerial view of Elizabeth Quay and the Perth skyline](docs/media/perth-skyline.jpg)](docs/media/perth-skyline.jpg) | [![Flying through the Trocadéro fountains toward the Eiffel Tower](docs/media/paris-trocadero.jpg)](docs/media/paris-trocadero.jpg) |
| [![Slalom through the gates above the lake](docs/media/val-d-or-gates.jpg)](docs/media/val-d-or-gates.jpg) | [![Elizabeth Quay Bridge arches reflected in the Swan River](docs/media/perth-elizabeth-quay.jpg)](docs/media/perth-elizabeth-quay.jpg) | [![Banking past the illuminated Eiffel Tower at dusk](docs/media/paris-eiffel.jpg)](docs/media/paris-eiffel.jpg) |
| Flight school and slalom | 113 km² and 6 launch sites | 50.27 km² and 19 launch sites |

Select a screenshot to open it at 1920 × 1080. The video follows 18 in-game sequences from the lake to the final plunge into the Seine. The original uses scripted controls and was rendered frame by frame on a Radeon 780M. [Render the tour at 1080p60](#recording-the-three-map-tour) · [Music and map credits](CREDITS.md)

## Quick start

### Play without compiling

Choose **one package** from the 0.13.0-rc.1 pre-release for Linux x86-64. Both include Val d’Or, Perth, Paris and the fonts. Your graphics driver must provide OpenGL 3.3 and EGL.

| Download | Requirements |
|---|---|
| [AppImage · 471 MiB](https://github.com/Nide96/IKAROS/releases/download/v0.13.0-rc.1/IKAROS-0.13.0-rc.1-x86_64.AppImage) | glibc 2.36 and GCC 12’s libstdc++ or newer. [Steam Deck setup](#steam-deck) |
| [Flatpak · 455 MiB](https://github.com/Nide96/IKAROS/releases/download/v0.13.0-rc.1/IKAROS-0.13.0-rc.1-x86_64.flatpak) | Flatpak 1.16 or later with Flathub configured |

Save [SHA256SUMS](https://github.com/Nide96/IKAROS/releases/download/v0.13.0-rc.1/SHA256SUMS) in the same folder as your package. Open a terminal there and check that the command prints **OK** next to your filename.

```bash
LC_ALL=C sha256sum --check --ignore-missing SHA256SUMS
```

**AppImage** · Make the file executable and start a flight in Paris.

```bash
chmod +x IKAROS-0.13.0-rc.1-x86_64.AppImage
./IKAROS-0.13.0-rc.1-x86_64.AppImage --paris
```

Without FUSE, insert `--appimage-extract-and-run` before `--paris`. Omit `--paris` to open the main menu.

**Flatpak** · The first installation may download Freedesktop Platform 25.08. This package runs offline and cannot reach the optional local HTTP instructor.

```bash
flatpak install --user --bundle IKAROS-0.13.0-rc.1-x86_64.flatpak
flatpak run io.github.Nide96.IKAROS
```

Run with `--diagnostic` to print the SDL driver, GPU and preset, or `--check-maps` to render four test frames. User data lives under `$XDG_DATA_HOME/ikaros` (default `~/.local/share/ikaros`) for AppImage and `~/.var/app/io.github.Nide96.IKAROS/data/ikaros` for Flatpak. Source builds keep saves in the project directory. [Build and verify packages](packaging/linux/README.md)

### Steam Deck

**IKAROS is designed for both built-in sticks without an external controller.** Support is experimental. The [SDL tests](tests/xbox.cpp) simulate an Xbox controller with the Deck profile active. Steam Input, performance and resume from sleep still need testing on a physical Deck.

1. In Desktop Mode, save the [AppImage](#play-without-compiling) in a permanent folder. Verify the checksum and make it executable with the `chmod` command above.
2. In Steam, open [Games → Add a Non-Steam Game to My Library](https://help.steampowered.com/en/faqs/view/4B8B-9697-2338-40EC). Select **Browse**, choose the AppImage and add it. IKAROS runs natively on Linux. Leave Proton disabled.
3. Return to Gaming Mode. Choose the **Gamepad** template for IKAROS in Steam Input. Launch the game and open **Manette et réglages** (controller settings). Check that both sticks and triggers respond, then release them before takeoff.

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

The [0.13.0-rc.1 release tests](https://github.com/Nide96/IKAROS/actions/runs/50508494392) use Mesa software rendering. The map check renders the menu, Val d’Or, Perth and Paris. These checks do not measure GPU frame rates.

| x86-64 environment | Passing checks |
|---|---|
| Debian 12 | Build, 16 CTest tests, AppImage launch without FUSE and rendering of all three maps |
| Debian 13, Ubuntu 24.04, Fedora 43 | Launch and rendering of all three maps from the extracted AppImage in a separate container for each distribution |
| Ubuntu 24.04 | SDL window creation on X11 (Xvfb) and Wayland (headless Weston) |
| CachyOS | Local test of the published AppImage without FUSE, including launch and rendering of all three maps |
| Flatpak, Freedesktop 25.08 | Installation, launch and rendering of all three maps inside the sandbox |

### Build from source

Install the [build dependencies](#running-the-game) on x86-64 Linux, then run these commands in a terminal.

```bash
git clone --depth 1 https://github.com/Nide96/IKAROS.git
cd IKAROS
./jouer.sh
```

On first launch, the build reassembles the city data from `assets/parts/` and checks each file against its SHA-256 digest. Allow about 2 GB for the repository, assembled maps and build. You can play without Git LFS, Blender or a separate map download.

To try the flight on the cover, run `./jouer.sh --perth 2 100`. On High, press **L** for blue hour, **C** for the FPV camera and **Space** to lift off. To start on the Seine, run `./jouer.sh --paris`.

The flight simulation runs at **480 Hz**. Pick one of [five flight modes](#flight-modes), switch cameras in flight and review your path in the [Blackbox](#second-wind). The game interface is in French. This guide keeps the on-screen labels so you can find them in the [main menu](docs/v14/menu.png).

[Collision video](docs/v13/collisions.mp4) · [Tests and benchmarks](#tests-and-benchmarks) · [Development log in French](docs/JOURNAL.md)

## Experimental Xbox support

When SDL3 identifies an Xbox 360 or Xbox One controller, including Series models detected in the Xbox One family, the game switches to Xbox button prompts. IKAROS uses the first compatible controller. If it disconnects, the game pauses. After reconnecting, release both sticks and triggers to resume.

Open **Manette et réglages** (controller and settings) to check the sticks and LT/RT. Press **X** to calibrate, **A** to confirm and **Y** to test vibration if available. **RB** opens photo mode during flight, a collision or a replay. While paused, **RB** opens settings. In replay, **A** toggles playback and **B** exits.

Automated tests cover three virtual Xbox controllers and a generic SDL controller. USB, Bluetooth, vibration strength and driver differences still need testing on physical Xbox hardware. Adaptive triggers are specific to DualSense.

[View Xbox settings](docs/v14/xbox.png)

## Credits and licenses

IKAROS is [Nide96](https://github.com/Nide96)’s fourth challenge with Astra 6.3, developed with help from OpenAI Codex. The original code uses the [MIT license](LICENSE). The models, textures, photographs and geographic databases retain their own licenses. See the [full credits and data sources](CREDITS.md) before redistribution.

- **Paris** · © IGN and © Immergis for the City of Paris via Panoramax IGN, Open Licence 2.0. City of Paris data and © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL 1.0. Adapted models © 2026 Codriver / 9570-6198 Québec inc., CC BY 4.0. [Paris attribution](assets/paris/NOTICE.txt).
- **Perth** · [Perth Synthetic Reality](https://github.com/elcronos/perth-synthetic-reality) by elcronos and contributors. Adapted database © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL 1.0. Additional data from the City of Perth, Microsoft, Copernicus and Poly Haven. [Perth attribution](assets/perth/NOTICE.txt).
- **Tour music** · Edvard Grieg, *In the Hall of the Mountain King*, Peer Gynt Suite No. 1, Op. 46, IV. [Instrumental adaptation for IKAROS](tools/grieg.py) from the public-domain Peters piano edition, plate 9563.

## Free flight

In Paris, Perth, and Val d’Or, the drone has full power for as long as you fly. The HUD shows elapsed time and distance traveled in place of the battery gauge. The Blackbox still records estimated energy use and keeps the last 36,000 samples, about 20 minutes of replay. Battery drain, temperature and voltage sag under load still apply on the first course and in training exercises.

The drone brakes as it approaches the map boundary or altitude limit. You can fly along the edge or turn back. In Paris the flight area has a 4 km radius, centered east of the Pont d’Iéna. You can travel much farther than 4 km in total. Distance alone never cuts the radio link. You can still hit obstacles or end up underwater, and the game pauses if its window loses focus.

## Flying in Paris

Run `./jouer.sh --paris` or select **04 · Paris / La Seine**. This offline map covers **50.27 km²** along the Seine, from the Trocadéro to central Paris. Its 19 launch sites include the Louvre, Notre-Dame, Sacré-Cœur, and the roof of the Tour Montparnasse.

- **Beaugrenelle** · Run `./jouer.sh --paris 2 100 5` to start on the Île aux Cygnes. Turn toward the riverbank lined with high-rises. [Compare the Front de Seine façades](docs/v12/comparatif.html) or [check the Sport mode measurements](docs/v12/README.md).
- **Fontaine de Varsovie** · Run `./jouer.sh --paris 2 100 2` and press **Space** to take off. Fly from the Trocadéro toward the Eiffel Tower. You can fly through the jets, but hitting the water in the pools or the stone rims ends the flight. Launch site **8** takes you to the two fountains on the Place de la Concorde.
- **Tuileries arcades** · Run `./jouer.sh --paris 2 100 17`. The upper floors of 58 buildings on Rue de Rivoli and Rue du Louvre use photographs taken by Immergis for the City of Paris and published through Panoramax IGN. Elsewhere, façades reflect the available BD TOPO data. You can fly through the arcades on Rue de Rivoli. Watch out for the columns.
- **Paris rooftops** · From site 17, climb to 35 m above the Seine, follow the cornices, then turn right towards the Vendôme Column. In the Rivoli, Louvre and Châtelet area, 4,001 roofs use slopes reconstructed from IGN LiDAR HD. You can land on clear, gently sloping sections. Attic windows and ornaments are approximate. [Before-and-after screenshots and measurements in French](docs/v15/README.md) · [Open the interactive comparison locally](docs/v15/comparatif.html)

**Demo and time trial**

- Press **C** then **Enter** to watch the demo in FPV. On a DualSense, press **Triangle** then **Cross**. Press **Enter** or **Cross** again to take control.
- Press **Space** to take off for the time trial. Follow 37 checkpoints through two arches of the Pont d’Iéna, then land back on the H. Press **G** to hide the guidance markers.
- Before takeoff, press **N** or **L1 + D-pad right** to cycle through launch sites. Choose **10** for the Louvre Pyramid, **17** for Rue de Rivoli facing the Tuileries, **18** for Rue du Louvre, or **19** for the Châtelet end of Rue de Rivoli. Press **B** for Sport mode. On the High preset (**Élevé**), press **L** to change the lighting.
- Press **F9** to see the frame rate. Run `./jouer.sh --benchmark-rivoli 2 100 1` for a 30-second flight close to the façades or `./jouer.sh --benchmark-paris 2 100 1` for the Pont d’Iéna route.

[Trocadéro and Concorde before and after](docs/v11/comparatif.html) · [Rendering and flicker tests](docs/v11/README.md) · [Compare façades](docs/v10/comparatif.html) · [Preparing the façades](docs/v10/README.md) · [Landmarks and Seine course](docs/v09/README.md) · [Credits](assets/paris/NOTICE.txt)

## Flying in Perth

Select **03 · Perth / Elizabeth Quay** or run the command below. You start on the pontoon facing the white bridge. Takeoff is manual by default. The game loads the surrounding district from disk the first time you enter Perth. No downloads are required at launch.

```bash
./jouer.sh --perth
```

On a Radeon 780M at 1920 × 1200, Perth defaults to **Élevé** (High) at **100%** with **Soleil** (Sunlight). Press **F11** to use the full screen, for example on a 1920 × 1200 display. At 100%, the game renders city reflections at the same resolution as the main view. The preset includes up to 4× MSAA, contact shadows, detailed windows, and trees. A preset you explicitly choose at launch or in settings takes precedence.

- **Lighting** · On High, press **L** or **L1 + D-pad left** to cycle through **Soleil** (Sunlight), **Heure bleue** (Blue hour), and **Classique** (Classic). Press once from the default to see the bridge light up. On a controller, hold L1, press left on the D-pad, and release both. [Compare the lighting presets](docs/v07/comparatif.html).
- **Launch sites** · Before takeoff, press **N** or **L1 + D-pad right** to cycle through six sites. Try **03 · Terrasse Est** for a view of the downtown towers or **06 · Horizon Est** to start 5.24 km from the bridge. Starting the demo or resetting the flight takes you back to Elizabeth Quay.
- **Bridge course** · In GPS mode, press **Space** or push the left stick up to take off. Aim for 2 m above the Swan River. The gold ring marks the next checkpoint. Turquoise dots show the way out of the turn. Fly the figure eight through 37 checkpoints under the bridge, then land on the H. The course is worth 900 points and the landing another 100.
- **Speed** · In manual flight, press **B** or **L1 + D-pad up** to enter [Sport mode](#sport-mode). Repeat to switch back to GPS. Release L1 after switching to exit precision mode.
- **Demo** · At the start, press **Enter** or **Cross**. Press again to take over immediately. The autopilot uses all four control axes. The Blackbox flags assisted flights.
- **Exploration** · Press **G** to toggle guidance. You can fly within 6 km of the bridge and up to 1,500 m above the Swan. Landing on a roof, lawn, or quay preserves your checkpoint progress.
- **Cameras and replay** · Press **C** or **Triangle** to cycle through chase, FPV, and cinematic views. **R** or **Square** resets the flight. **X** or **L3** ends it. On the results screen, **J** opens the Blackbox and **P** starts the replay.
- **Performance** · Press **F9**, **Fn + F9**, **I**, or **R3** to display FPS. **Shift + I** shows a 240-frame graph with a 40 ms reference line. **F7** toggles adaptive resolution, which starts enabled in Perth. Val d’Or has a separate setting.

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

Press **Y** during a flight in Perth to compare simple and detailed textures. Balanced and High start with the new materials. Economy starts with simple textures. Your choice lasts for the session. Try **05 · Toit Nord** or **06 · Horizon Est** for a close look at roofs and windows. Open the [comparison locally](docs/v05/comparatif.html) or see the [0.5.0 screenshots and limitations](docs/v05/README.md).

On High, press **U** on the pontoon to switch between 100% and 125%. The first switch loads an extra ground texture and compiles the shader. To start at 125%, run `./jouer.sh --perth 2 125`.

At 125% on a 1920 × 1200 full-screen display, the engine renders the scene and reflections at 2400 × 1500. This improves ground detail, distant vegetation, and light scattering between towers. The final image uses the display’s native resolution. If adaptive resolution drops to 100% or lower, rendering returns to native resolution or below. **Shift + I** shows the current scale.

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

If frame times regularly exceed 40 ms, try `./jouer.sh --perth 1 85` for Balanced, then `./jouer.sh --perth 0 67` for Economy. During flight the engine checks groups of 15 frames. Three frames over 35 ms reduce the scale by 5 percentage points, and ten reduce it by 10 points. Six fast groups restore 2.5 points. Internal resolution never drops below 50%. The HUD stays at native resolution.

Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright). Database adapted from [Perth Synthetic Reality](https://github.com/elcronos/perth-synthetic-reality) under ODbL 1.0. See the [attributions](assets/perth/NOTICE.txt) and [technical notes and results](docs/v03/README.md).

## Collisions

On all three maps, hitting a solid obstacle triggers a **1.45-second** sequence before the results screen. The impact angle, speed, propeller RPM, and mass affect how the drone bounces and spins and where debris lands. The external camera follows the airframe. In FPV, hard hits crack the lens cover for the rest of the sequence. If the drone falls into water during that time, the immersion sequence takes over.

Press **R** or **Square** to restart immediately, **Enter** or **Cross** to skip to the results, or **C** or **Triangle** to change cameras. Press **O** or click the touchpad to freeze the scene for a photo. **P** or **Create** opens the replay. **J** or **L1** opens the Blackbox.

For new flights the Blackbox records the surface normal and the propeller RPM just before motor shutdown. The replay uses these values to reconstruct motion after impact. Flight time, power consumption, and damage tracking stop at first contact. Older logs without these values still end at the moment of impact.

[Watch the Beaugrenelle crash in FPV and slow motion, then a collision with a ring above the lake](docs/v13/collisions.mp4) · [Paris map and image credits](CREDITS.md)

## Water landings

The first contact with water cuts thrust and stops the flight timer. Over the next 2.2 seconds the drone slows and sinks as its propellers spin down. The external camera follows the spray and ripples. In FPV, the waterline moves across the lens, the sound becomes muffled, and **IMMERSION** appears on screen. The flight summary lists descent rate and horizontal speed separately.

Press **C** or **Triangle** to change cameras, **O** or click the touchpad to freeze the action, **Enter** or **Cross** to skip to the results, or **R** or **Square** to restart. If there is enough flight history, **Backspace** rewinds up to five seconds before impact and pauses. Resuming marks the flight as assisted.

Older flights ending in **Amerrissage** (water landing) still work. Open the Blackbox with **J** from the menu, select a flight with **Up** or **Down** and press **P**. The game recreates the sequence from the last recorded state. The extra 2.2 seconds are part of the replay only. The CSV, flight time, and score all stop at first contact.

## Photo mode

During a flight, demo, or replay, press **O** or **F8**. The simulation and the sun freeze while you frame the shot at window resolution. PNG captures omit the grid, instruments, ghost drone, and flight path. Closing photo mode restores the previous render scale. Photo mode is unavailable during benchmarks.

| Action | Keyboard and mouse | DualSense | Xbox (experimental) | [Steam Deck](#steam-deck) (experimental) |
|---|---|---|---|---|
| Open or close photo mode | O or F8 | Click touchpad | RB | R1 |
| Orbit the drone | Left-drag or use arrow keys | Right stick | Right stick | Right stick |
| Zoom | Mouse wheel or Page Up and Page Down | Left stick up/down | Left stick up/down | Left stick up/down |
| Cycle through full course, drone only, and landscape | V | Square | X | X |
| Val d’Or lighting, flight time, 05:47, 06:20, or 07:00 | T | Triangle | Y | Y |
| Perth lighting on High, Sunlight, Blue hour, or Classic | T or L | Triangle or L1 + D-pad left | Y or LB + D-pad left | Y or L1 + D-pad left |
| Toggle grid and guides | H | D-pad left | D-pad left | D-pad left |
| Focus on the drone (except on Economy) | C | D-pad right | D-pad right | D-pad right |
| Save to `captures/` | Enter or F12 | Cross | A | A |
| Resume at the same instant | Esc | Circle | B | B |

In Val d’Or, both lakeside cabins on stilts are obstacles. The turquoise platform is the finish. Light from the windows, reflections of the ridgelines, and ripples beneath the rings help you judge distances. Balanced keeps volumetric fog. High adds bloom, sun rays computed at one-quarter resolution on each axis, and filtered shadows from the rings, pontoons, fir trees, and cabins on the lake. It also adds detail to foliage and wood. The **Paysage** (Landscape) setting hides the drone and course elements while you compose a photo.

## Second Wind

**Review a flight.** Press **J** on the main menu to open the Blackbox. Select a flight with Up and Down or the mouse wheel, then click anywhere on the graph to inspect that moment. Altitude, speed and charge used each have their own scale. The readings below the graph show the actual values. Vertical markers indicate rings. The gold line shows the reference route and the green line shows your flight path. The Blackbox interpolates your distance from each ring's center between recorded samples. The game calculates your score at each simulation step.

**Replay a tricky section.** Press **P** to start playback three seconds before the selected moment. The two stick indicators at the bottom show Mode 2 inputs. Use Up and Down to change speed from 0.25× to 2×, Space to pause or resume at 1× and C to switch cameras. During a live run, a turquoise ghost follows your best unassisted flight, timed from takeoff. Only a successful landing counts toward a record.

**Practice a weak spot.** Press **N** to start the suggested drill. If you flew too far off center, you start 13 m before that ring with the same offset. Aim to reduce it to 65% of your previous offset. The target tolerance ranges from 0.55 to 1.70 m. A hard landing can trigger a drill to touch down below 1 m/s. Press **R** to retry. Assisted drills never change your records.

**Tune the drone.** Press **Tab** from the main menu or while paused to open the workshop (*Atelier*). Use Up and Down to select a parameter and Left and Right to adjust it. The airframe preset, nine PID gains, battery mass and temperature take effect on your next manual flight. The game saves changes to `local/atelier.cfg` when you leave the workshop. **R** restores the selected preset and repairs the propellers. You can choose whether damage carries over to your next free flight. With the default start time, the sun rises over Val d’Or from 05:47 to 07:00 in 7 minutes and 18 seconds of flight.

**Recover after a crash.** In flight school, automatic recovery rewinds up to five seconds and pauses until you confirm. The snapshot includes the flight controllers, wind, battery, motors and lesson progress. The original flight stays in `runs/`. The game marks the resumed flight as assisted. Press **J** on the results screen to inspect the crash before resuming. **Backspace** restores an available snapshot after a crash, even outside flight school.

## Running the game

For AppImage or Flatpak, follow the [package instructions](#play-without-compiling). For a source checkout, run `./jouer.sh` from the repository root. The script builds the game in `build/` on first launch. To force a rebuild after editing the sources, run `IKAROS_REBUILD=1 ./jouer.sh`.

IKAROS runs offline without an account or administrator privileges. The development ThinkPad already had these dependencies installed.

- **Runtime** · OpenGL 3.3, SDL 3.2 or later, libepoxy, EGL, FreeType, libpng, libjpeg-turbo, zlib, libcurl and json-c.
- **Fonts** · Open Sans and Fira Code are bundled.
- **Build** · GCC or Clang with C++20 support, GLM, pkg-config, CMake 3.20 or later and Ninja.
- **Video export only** · FFmpeg.

## Your first 15 minutes

1. Select **Vol de démonstration** (demo flight). Switch cameras with **C**, **Triangle** on DualSense or **Y** on Xbox. Take over mid-flight with **Enter**, **Cross** on DualSense or **A** on Xbox. You can also click the prompt. The banner changes to **PILOTAGE MANUEL** (manual control) and two gauges show your inputs. If prompted, release both sticks and triggers. The demo uses the same flight controller as manual flight.
2. Open **École de pilotage** (flight school). The first lesson asks you to reach 6 m and land back on the dock. The next lesson sets a hover target 7 m above the lake. The dock is already 3 m above the water.
3. In **Premier vol** (first flight), fly through all three rings from start to finish, aiming for each diamond. After the last ring, line up the H on the radar with the arrow. Slow down before descending.
4. Press **P** while paused or on the results screen to replay your flight. Left and Right skip three seconds backward or forward. Press **Esc** to leave the replay, then **R** to restart the flight.

At touchdown, keep your descent rate at or below **1.65 m/s**, horizontal speed at or below **2.25 m/s** and tilt below about **29°**. The course is worth 1,000 points. Each centered ring earns up to 230 points, a soft touchdown up to 210 and a precise landing on the dock up to 100.

## Controls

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
| Next city launch site before takeoff | N | L1 + D-pad Right | LB + D-pad Right | L1 + D-pad Right |
| Top-down view in a city | V | L1 + Triangle | LB + Y | L1 + Y |
| Toggle city textures on Balanced or High | Y | Keyboard | Keyboard | Keyboard |
| Change lighting on High during flight or replay | L | L1 + D-pad Left | LB + D-pad Left | L1 + D-pad Left |
| Look around in FPV | Unavailable | Touchpad or hold R1 and use the gyro | Unavailable | Unavailable |
| [Cycle flight modes](#flight-modes) | F | D-pad Right | D-pad Right | D-pad Right |
| Toggle wind | T | D-pad Down | D-pad Down | D-pad Down |
| Toggle HUD | H | D-pad Left | D-pad Left | D-pad Left |
| Telemetry | F2 | D-pad Up | D-pad Up | D-pad Up |
| Pause | Esc | Options | Menu | Menu |
| Restart in flight | R | Square | X | X |
| End free flight | X | L3 | Press left stick | L3 |
| Replay while paused, during a crash or on the results screen | P | Create | View | View |
| Return to the main menu while paused | B | Square | X | X |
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
| Mute | M | Keyboard | Keyboard | Keyboard |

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

The top left of the HUD shows the flight mode first and the camera second. **SPORT / FPV** keeps the flight assists from Sport mode. Moving the left stick sideways controls yaw in all five modes. The drone turns faster in Sport than in GPS.

| Mode | Right stick | Left stick up/down | When you center the sticks |
|---|---|---|---|
| GPS | Horizontal speed | Climb or descent rate | The drone brakes and tries to hold position and altitude. |
| Altitude | Tilt angle | Climb or descent rate | It levels out and holds altitude. Wind can push it sideways. |
| Angle | Tilt angle | Manual thrust | It levels out. You manage altitude and drift. |
| Acro | Roll and pitch rates | Manual thrust | It stops rotating and stays tilted. It can accelerate and lose altitude. |
| Sport | Higher horizontal speed | Faster climbs and descents | As in GPS, it brakes and tries to hold position and altitude. |

### FPV Freestyle & Acro

**ACRO / FPV works in free flight in Val d’Or, Perth and Paris.** The FPV camera works with [all five modes](#flight-modes). In Acro the drone does not self-level or hold position or altitude. The **Freestyle** preset in the workshop changes how the airframe responds. You can keep the **École** (training) preset while learning.

1. Take off in GPS over the lake in Val d’Or. Climb to about 30 m and let the drone settle.
2. Select **FPV** with **Triangle** on DualSense, **Y** on Xbox or Steam Deck, or **C** on the keyboard. If the HUD already shows FPV, keep that view.
3. Release L1 or LB and press **D-pad Right three times** or **F three times**. From GPS you cycle through Altitude and Angle to Acro. From Sport it takes **four presses**. Check for **ACRO / FPV** at the top left.

**Level out.** Nudge the right stick to the right, then center it. The horizon stays tilted. Briefly push left to level out, then center the stick. Adjust the throttle with the left stick to hold altitude. The brake and gentle descent triggers are inactive in Acro.

**Your first roll.** Climb back up over the lake. Hold the right stick to one side through the roll, then center it just before the horizon comes back level. Correct any remaining tilt and add throttle. To return to GPS from Acro, press **D-pad Right twice** or **F twice**. You pass through Sport.

In **École de pilotage** (flight school), lesson 8 **Immersion FPV** uses GPS. Lesson 9 **Premiers pas en Acro** asks you to stay level for five seconds between 5 and 12 m. You can switch to FPV in that lesson. Each lesson locks the flight mode.

#### Throttle settings for Angle and Acro

- **`raw_throttle = 0`** is the default. Keep it for DualSense, Xbox and Steam Deck. Centered throttle balances the drone’s weight in level flight. Once you tilt, adjust throttle to hold altitude.
- **`raw_throttle = 1`** enables experimental raw throttle for an RC transmitter with a non-centering throttle stick. Mid-stick no longer automatically matches hover thrust. SDL must recognize the transmitter as a gamepad.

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

## Recording the three-map tour

[The tour script](tour.sh) records **two minutes of gameplay** with no menus, titles, HUD, or desktop capture. You can jump between 18 chapters in any MP4 player that supports them. Scripted inputs drive the drone at 480 Hz. The onboard FPV camera works in all five flight modes.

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

On the ThinkPad, pick a cut from the terminal.

```bash
./challenge.sh --long   # Val d’Or and Perth tour, 1 min 48 s
./challenge.sh          # Perth trailer, 26 s
```

Both commands check that the active OpenGL renderer reports a **Radeon 780M**. They capture the game offscreen on High (Élevé) at 100% scale, 1920 × 1080 at 60 fps. Each take preserves previous exports. The matching `.txt` report lists the device and output format.

**1 min 48 s tour** · `captures/IKAROS-Astra63-04-long-Radeon780M.mp4`. Compatible players show 14 chapters. The slalom ends on the Val d’Or dock, and the Blackbox shows the flight path. A visit to the workshop and photo mode leads into an Acro roll, a slow-motion replay, and a plunge underwater. At 1:04, the drone heads to Perth, lands on a rooftop, and flies under the bridge in Sport mode at blue hour.

**26 s trailer** · `captures/IKAROS-Astra63-04-Radeon780M.mp4`. The drone flies over the Swan River in daylight, banks through a turn on the GPS course, accelerates in Sport mode, and flies under the bridge in FPV. The final shot looks out over Elizabeth Quay.

Both cuts use scripted inputs at 480 Hz. The overlays show simulated horizontal speed and altitude. All audio comes from the game. The exporter works in an isolated temporary directory and never accesses your desktop, microphone, or personal flight logs.

The renderer produces one frame at a time for 60 fps playback. Use `--benchmark-perth` to measure real-time performance. FFmpeg encodes H.264 video on the CPU and 48 kHz stereo AAC audio. The metadata includes the [Perth credits](assets/perth/NOTICE.txt).

If the Radeon is unavailable, the default export stops before saving the MP4. Run `./challenge.sh --long --apercu` or `./challenge.sh --apercu` to preview either cut at 1280 × 720 and 30 fps on the available OpenGL renderer. The movie and report filenames end in `apercu` before the extension.

## Tests and benchmarks

```bash
./verifier.sh
./jouer.sh --benchmark 1
./jouer.sh --benchmark 2 85
./jouer.sh --profile 2 85
./jouer.sh --profile 0
./jouer.sh --gallery 1920
./jouer.sh --film
```

`./verifier.sh` builds the project, runs all 15 CTest suites, simulates menu navigation through SDL, renders the galleries offscreen, and checks the reference flight log. Test captures stay in `.work/qa/`. To reproduce the speed and braking measurements after building, run `ctest --test-dir build -V -R '^sport$'`.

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
