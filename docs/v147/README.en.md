# IKAROS 0.62.1 · Tuileries to Notre-Dame

[Français](README.md) · **English** · [Project home](../../README.en.md) · [Controls and time trials](../../README.en.md#time-trials-in-paris-and-perth)

The clock starts between the Tuileries murals and stops above the square outside Notre-Dame. Plan for the turn as daylight comes into view. By the time you leave the tunnel at the Louvre, you’ll want to be slowing down for the right turn over the Seine.

[**Watch the full run · 2 min 04 · 720p60**](https://github.com/Nide96/IKAROS/releases/download/v0.62.1/IKAROS-Tuileries-Notre-Dame.mp4) · [Assemble from source](film/README.md)

The simulator flies the course with the same physics and gate checks as a player. This assisted run leaves the leaderboard untouched. The video keeps the FPV display, propellers, wind and tunnel reverb. The file plays at 60 fps. Game performance is measured on separate runs.

**00:01** Fresques · **00:37** Méandre · **00:46** Louvre · **01:20** Pont Neuf · **01:49** Petit-Pont · **02:01** Notre-Dame

© IGN · Immergis / Ville de Paris · © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) · © 2026 Codriver / 9570-6198 Québec inc. ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). [Map credits](../../CREDITS.md) · [Adapted data](../../assets/paris/NOTICE.txt) · [ODbL](../../assets/paris/)

## Start the full course

1. Press **C** on the home screen to open **Time trials**. If the map shows Perth, press **C** again to switch to Paris.
2. Press **Ctrl + F** and type `cathedral`. Select **Tuileries to Notre-Dame** and confirm with **Enter**.
3. Press **Space** on the flight plan. The clock starts as you cross the first gate.

From source, run `./jouer.sh --cathedrale` to open the flight plan with the full course selected.

## Three sectors, 12 gates, 2,021 m

| Sector | Route | Flying tip |
| --- | --- | --- |
| 1 · Tunnel | Murals → Tunnel → Gallery → Bend | Look past the next ring. The two rows of ceiling lights show where the tunnel bends. |
| 2 · Île de la Cité | Louvre → Seine → Vert-Galant → Pont Neuf | Brake at the exit, turn right and round the tip of the island. Line up with the arch of Pont Neuf. |
| 3 · Cathedral square | Orfèvres → Saint-Michel → Petit-Pont → Notre-Dame | Stay low over the Seine. Wait until you clear Petit-Pont before climbing towards the gold ring. |

[![An unranked practice run approaching the last gold ring in front of Notre-Dame](images/arrivee.jpg)](images/arrivee.jpg)

*Final gate, sector 3. “Hors classement” on the French display means this is an unranked run.* To practise the climb in flight, press **R** to retry the current sector. **Enter** restarts the full course.

## Practice in the tunnel

[![A runner to the right of the bollards between the murals and two rows of lights](images/tunnel.jpg)](images/tunnel.jpg)

*Free flight inside the Tuileries Tunnel.* Press **U** on the home screen to open **Enter the tunnel**. Pick a flight, then press **Space** to launch.

| Key | Flight | What to expect |
| :---: | --- | --- |
| **G** | Free flight with traffic | Fly in GPS mode at your own pace, sharing the tunnel with cyclists and runners. |
| **S** | Clear time trial | Fly through eight gates in Sport mode to reach daylight. The course is clear of cyclists and runners. |

**Tuileries Tunnel** has its own record. Run `./jouer.sh --tuileries` to select this sprint. To fly all the way to the cathedral, choose the [full course](#start-the-full-course) from the home screen.

## Explore in free flight

| 12 · Notre-Dame | 73 · Pont Neuf, lower south entrance |
| :---: | :---: |
| [![The three carved portals, Gallery of Kings and paving lines outside Notre-Dame](images/parvis.jpg)](images/parvis.jpg) | [![Illuminated panels inside the vaulted passage under Pont Neuf](images/pont-neuf.jpg)](images/pont-neuf.jpg) |

At **Notre-Dame**, follow a strip of stone across the square to the central doorway. In Vulkan, look for the scales in the Last Judgment. Fly sideways to see the Coronation of Mary on the left and the Virgin and Child on the right.

At **Pont Neuf**, launch site **73** faces the lower path. Enter the small arch at blue hour and follow the illuminated panels. During the time trial, the route runs over the water.

| Pont d’Iéna · Under the arch | Port de Suffren · Les Hirondelles |
| :---: | :---: |
| [![Stonework and a river level gauge on a pier of Pont d’Iéna](images/iena.jpg)](images/iena.jpg) | [![Lit portholes on Les Hirondelles reflected in the Seine below the Eiffel Tower at blue hour](images/peniche.jpg)](images/peniche.jpg) |

Press **I** on the home screen for **Discover Iéna**, then **Space** to launch the guided GPS flight. Pass under the left arch and look for the river level gauge on the pier. On the Eiffel Tower side, approach **Les Hirondelles** and follow the painted stripe just above the waterline.

## Rendering changes

<details>
<summary>Stonework, shadows and reflections in Vulkan</summary>

The game prepares all 101 mural sections when loading Paris.

- **Pont d’Iéna**. Individual stones vary in colour. Filtering keeps the grain on the underside of the arch stable at different distances. Vulkan uses the existing stone geometry for the depth pass, including the gaps between blocks. Reflections can treat 19,660 of the 20,676 nearby triangles as opaque. The foundations still use per-pixel clipping at the waterline.
- **Pont Neuf**. At the south entrance, 177 triangles on the right wall now share one stone material and texture projection. The 109 shared positions use angle-weighted normals. Street lighting fades gradually across the sloping stone. The repair checks the source block before applying any changes. When turning less than four metres above the water, the renderer skips areas where no reflection ray can reach the river, allowing for waves and filtering.
- **Notre-Dame square**. The 80 × 50 cm slabs follow the axis of the nave. The 13 cm strips line up with the portals. A gentle 1.315% slope down the centre blends into the road and riverbanks. Rendering and landing checks use the same surface, and both pedestrian routes follow the corrected ground.
- **Cathedral**. The carved scenes, central pillars, four niches and 28 kings add 28,330 triangles and 2,039,760 bytes of vertex data to the Vulkan model. The distant model, collision mesh and building dimensions stay the same. The stylised figures draw on the cathedral’s descriptions of the [Portal of the Virgin](https://www.notredamedeparis.fr/comprendre/architecture/le-portail-de-la-vierge/), [Last Judgment](https://www.notredamedeparis.fr/comprendre/architecture/le-portail-du-jugement-dernier/) and [Saint Anne](https://www.notredamedeparis.fr/comprendre/architecture/portail-sainte-anne/) in French.
- **Barges**. At blue hour, twelve fixed samples soften distant tree shadows along the hull. Dynamic shadows retain detail near the fenders. The main view and the reflection use the same filter. Hull positions and collision surfaces are unchanged.

</details>

## CPU checks

The `paris_life` tests check index ranges at all three levels of detail at Iéna. The `gpu_city` tests cover the wall, the separation between stonework and foundations, other landmarks and distant models. The `gpu_reflections` tests cover banking in both directions, several aircraft attitudes and render target sizes that do not divide evenly into the grid. On-screen runs and memory use are measured separately on the ThinkPad.

The [square survey](parvis-notre-dame.en.md) reports deviations in front of all three doors and up to 60 m from the façade. The `parvis_notre_dame` test checks ground contact, the join between map tiles and the two pedestrian routes.
