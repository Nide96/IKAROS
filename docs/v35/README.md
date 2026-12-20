# Les caméras Vulkan en vol

[Français](../../README.md#commandes-vulkan) · [English](../../README.en.md#vulkan-controls)

Dans le lanceur, choisis **Vol → Vulkan → Caméra**. La vue **Poursuite** reste derrière le drone. La vue **Cinéma** tourne autour de lui et accompagne ses changements de direction. La vue **FPV** montre le vol depuis la caméra embarquée. La **Verticale** permet de vérifier ce qui passe sous les hélices, le nez du drone en haut de l’image.

| Action | Clavier | DualSense | Xbox |
|---|---|---|---|
| Poursuite → FPV → Cinéma | C | Triangle | Y |
| Vue verticale puis retour | V | L1 + Triangle | LB + Y |

En verticale, la touche de changement de caméra revient aussi à la vue précédente. Ces commandes fonctionnent en vol libre et en démonstration. Changer de caméra conserve le mode de pilotage et le cap du drone. Dans un vol démarré par le lanceur, le dernier choix est enregistré en quittant le vol. Les vols démarrés directement en ligne de commande et les benchmarks restent indépendants.

[Mesures 0.18 sur les quatre caméras](../v36/README.md) · Les comparaisons ci-dessous décrivent le protocole précédent.

## Cadrage au même instant

Les deux vues de chaque ligne proviennent de la même trajectoire à la même seconde. Le drone est modélisé en 3D. Si un mur s’interpose, la caméra se rapproche et le jeu masque le châssis lorsque l’objectif se trouve à moins de 28 cm du centre.

| Poursuite · Chase | Cinéma · Cinema |
|---|---|
| ![Paris, poursuite à la tour Eiffel](paris-poursuite.webp) | ![Paris, vue cinéma à la tour Eiffel](paris-cinema.webp) |
| ![Paris, poursuite rue de Rivoli](rivoli-poursuite.webp) | ![Paris, cinéma rue de Rivoli](rivoli-cinema.webp) |
| ![Perth, poursuite sous la passerelle](perth-poursuite.webp) | ![Perth, caméra orbitale sur la Swan](perth-cinema.webp) |
| ![Val d’Or, arrivée près du chalet](alpine-poursuite.webp) | ![Val d’Or, passage du dernier anneau](alpine-cinema.webp) |

## Mesures sur la Radeon 780M

Vulkan RADV sous Wayland, 1 920 × 1 200, profil Moyen, limite de 60 FPS, MSAA 4× et filtre temporel activé. Chaque parcours de référence en FPV dure 30 secondes avec une météo variable. Les essais des deux vues extérieures couvrent ensuite les mêmes 60 images par temps clair, après dix images de préchauffage par vue. Ces courts extraits permettent de vérifier le changement de caméra. Ils ne mesurent pas la fluidité sur un vol complet en vue extérieure.

| Parcours | FPV · FPS moyens sur 30 s | Poursuite · FPS sur 60 images | Cinéma · FPS sur 60 images |
|---|---:|---:|---:|
| Tour Eiffel | 59,99 | 59,99 | 58,70 |
| Rue de Rivoli | 59,99 | 59,98 | 59,95 |
| Elizabeth Quay | 59,97 | 60,00 | 60,00 |
| Val d’Or | 59,99 | 59,99 | 60,00 |

[Mesures des vues extérieures](cameras-780m.csv) · [Test des 27 départs et des commandes](../../tests/gpu_pilot.cpp)

Les mesures utilisent les intervalles entre images, limiteur inclus. Les captures sont effectuées après le dernier intervalle. Les relevés image par image se trouvent dans `runs/cameras-sdlgpu-*.csv`. Chaque nom reprend l’identifiant du parcours de référence.
