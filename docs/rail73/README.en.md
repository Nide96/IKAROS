# Paris by rail · IKAROS 0.73.0

[Français](README.md) · [Installation](../../README.en.md#play-without-compiling) · [Credits](../../CREDITS.md)

![Leaving Paris-Lyon](lyon.jpg)

## First flight

From a source build, run `./jouer.sh --vulkan --gare-de-lyon --extreme-110`. Climb over the glass roof from the forecourt, head southeast and turn back toward the hall. Follow a departing train and watch for columns and passengers under the canopies. Press **R** to return to the start.

Four moving trains use the main hall and three serve the numbered platforms. Three open canopies replace solid structures. Trains slow down, open their doors for boarding and pull away.

| Station | New or extended tracks | Combined length | Moving platform services before → after |
| --- | ---: | ---: | ---: |
| Paris-Lyon | 11 | 2,779 m | 0 → 7 |
| Nord | 5 | 1,035 m | 3 → 5 |
| Est | 7 | 1,041 m | 3 → 5 |
| Saint-Lazare | 1 | 131 m | 2 → 3 |

The 4,986 m total counts parallel tracks separately. Paris has 32 moving trains including six metro trains. Each train reverses within its own area. Switches are fixed and there are no through services between terminals.

![Tracks and trains at Gare de l’Est](est.jpg)

## Also in this release

Since 0.70.0-rc.1, streets around Charonne and Lappe have gained updated facades, shops and street activity. Try `./jouer.sh --vulkan --charonne` or `./jouer.sh --vulkan --lappe`. In an incident replay, press **Up** to pause one second before the end.

## Measurements

On a Radeon 780M using offscreen Vulkan, Extreme 110%, 4× MSAA, TAA and traffic, the seven short sequences averaged 51.53 to 88.62 FPS. The Paris-Lyon platform view went from 58.68 to 54.13 FPS. [Before and after data](mesures.csv). Development builds 0.72 and 0.73, 24 warm-up and 96 measured frames per view, with separate capture passes. These short samples do not predict performance over an entire flight.

Game captures · © IGN · Ville de Paris / Immergis · © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL 1.0 · © 2026 Codriver / 9570-6198 Québec inc. ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). [Full credits](../../CREDITS.md).
