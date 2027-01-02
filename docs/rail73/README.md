# Paris sur rails · IKAROS 0.73.0

[English](README.en.md) · [Installation](../../README.md#jouer-sans-compiler) · [Crédits](../../CREDITS.md)

![Sortie de la gare de Lyon](lyon.jpg)

## Premier vol

Avec les sources, lance `./jouer.sh --vulkan --gare-de-lyon --extreme-110`. Depuis le parvis, monte au-dessus de la verrière et continue vers le sud-est. Retourne-toi pour repérer les rames sur le départ. Sous les auvents, laisse de la place aux poteaux et aux voyageurs. **R** ramène le drone au point de départ.

À Lyon, quatre rames circulent sous la grande halle et trois sur les voies numérotées. Trois abris ouverts remplacent des volumes fermés. Les trains freinent à quai, ouvrent leurs portes puis repartent. Les voyageurs embarquent et descendent.

| Gare | Voies neuves ou prolongées | Longueur cumulée | Rames mobiles à quai avant → après |
| --- | ---: | ---: | ---: |
| Paris-Lyon | 11 | 2 779 m | 0 → 7 |
| Nord | 5 | 1 035 m | 3 → 5 |
| Est | 7 | 1 041 m | 3 → 5 |
| Saint-Lazare | 1 | 131 m | 2 → 3 |

Les 4 986 m additionnent les axes parallèles. Paris compte 32 rames mobiles, dont six métros. Chaque train reste sur son secteur et change de sens. Les aiguillages ne changent pas de position. Les gares ne sont pas reliées entre elles.

![Voies et trains de la gare de l’Est](est.jpg)

## Aussi dans cette version

Depuis la 0.70.0-rc.1, les rues de Charonne et de Lappe ont gagné de nouvelles façades, boutiques et animations. Essaie `./jouer.sh --vulkan --charonne` ou `./jouer.sh --vulkan --lappe`. Pendant la relecture d’un incident, la flèche **Haut** fige le vol une seconde avant la fin.

## Mesures

Sur Radeon 780M, Vulkan hors écran, Extrême 110 %, MSAA 4×, TAA et trafic actifs, les sept séquences vont de 51,53 à 88,62 FPS de moyenne. La vue des quais de Lyon passe de 58,68 à 54,13 FPS. [Tableau avant et après](mesures.csv). Comparaison des versions de développement 0.72 et 0.73, 24 images de chauffe et 96 mesures par vue, lecture des captures séparée. Ces extraits courts ne garantissent pas le même débit pendant tout un vol.

Captures du simulateur · © IGN · Ville de Paris / Immergis · © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0 · © 2026 Codriver / 9570-6198 Québec inc. ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). [Crédits complets](../../CREDITS.md).
