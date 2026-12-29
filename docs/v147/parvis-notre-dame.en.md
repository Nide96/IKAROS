# Ground survey of Notre-Dame square

[Français](parvis-notre-dame.md) · **English** · [Flight guide](README.en.md)

Flying low over the square exposed uneven paving. The centre of the corrected surface retains a 1.315% slope, dropping 13.15 mm per metre towards the doors. The edges blend into the surrounding streets. Rendering and landing checks use the same corrected vertices.

## CPU measurements

Each row compares the same ground locations before and after the correction. The three grids overlap. The results describe vertical deviations from a plane fitted to each area, including any transitions along the sides.

| Area | Offset from the nave axis | Distance from the portals | Samples | RMS before | RMS after | Reduction |
|---|---:|---:|---:|---:|---:|---:|
| Centre of the square | ±14 m | 6 to 25 m | 2,223 | 38.467 mm | 3.416 mm | 91.1% |
| In front of all three doors | ±18 m | 1 to 25 m | 3,577 | 57.549 mm | 11.327 mm | 80.3% |
| Approach | ±18 m | 1 to 60 m | 8,687 | 86.110 mm | 15.609 mm | 81.9% |

The test samples both axes every 50 cm, including the endpoints. This gives 73 columns and 49 rows in front of the three doors. At each location, a ray starts at an elevation of 10.6 m and checks the next 5 m straight down. A missing support surface in either version fails the test.

For each grid and each version, the test fits a plane `h = a × x + b × d + c` by least squares. Here `x` is the lateral offset and `d` is the distance from the portals. With heights `y` in metres, the root mean square deviation (RMS) in millimetres is `1,000 × √(Σ(y − h)² / N)`. This removes the overall slope. Individual deviations can exceed the RMS value.

## Tile boundaries and ground contact

All nine adjusted positions on the shared edge of map tiles 2225 and 2289 match exactly at world coordinate `z = 384 m`. The test also checks that only the heights and normals of paving vertices within the square have changed.

On each pedestrian loop, the test samples the route every 5 cm and checks landing clearance every fifteenth sample. It measures the height difference between the route and the ground. Checking the animation of feet and joints still requires a visual inspection.

| First route point | Valid ground contacts | Clear landing checks | Largest offset |
|---|---:|---:|---:|
| 114 | 2,442 / 2,442 | 162 / 162 | 8.621 mm |
| 126 | 2,438 / 2,438 | 162 / 162 | 4.856 mm |

## Reproduce the results

With the Paris assets installed and the build directory configured, run these commands from the repository root.

```sh
cmake --build build --target parvis_notre_dame_test
ctest --test-dir build -R '^parvis_notre_dame$' -V
```

[The test](../../tests/parvis_notre_dame.cpp) reads the two original blocks from the packaged Paris archives, verifies their CRC32 checksums and reapplies the earlier Petit-Pont repair. It then compares this baseline with the contact surfaces loaded by the CPU engine. No temporary data or earlier executable is required. GPU performance and the visual effect of paving materials are outside the scope of this test.
