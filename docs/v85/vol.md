# En FPV entre Dussoubs et Palestro

## Vol libre

Dans le dossier du jeu, choisir l’une des commandes ci-dessous. Le drone démarre en GPS, caméra FPV orientée vers le passage.

| Départ | Commande |
| --- | --- |
| Rue Dussoubs face au Grand-Cerf | `./jouer.sh --vulkan --extreme-110 --grand-cerf` |
| Rue de Palestro face au Bourg-l’Abbé | `./jouer.sh --vulkan --extreme-110 --bourg-abbe` |

En partant de Dussoubs, garder le milieu de l’allée du Grand-Cerf. **Les deux galeries sont décalées**. À la sortie rue Saint-Denis, ralentir, tourner à droite puis à gauche vers le Bourg-l’Abbé. Suivre la légère courbe à droite avant de ressortir rue de Palestro. Dans l'autre sens, revenir vers Saint-Denis, tourner à droite en sortant du Bourg-l’Abbé puis à gauche pour entrer dans le Grand-Cerf.

`R` reprend le départ choisi. `N` au sol avant le décollage enchaîne les raccourcis de rue dans l’ordre Montorgueil, rue Montmartre, Grand-Cerf, Bourg-l’Abbé, Saint-Eustache, porte du Louvre, Panoramas et Verdeau, puis revient au premier départ parisien. Les 44 points du lanceur gardent leurs numéros. Le [test du pilote](../../tests/gpu_pilot.cpp) contrôle la caméra à l’ouverture, le dégagement, le redémarrage et le changement de site.

## Aller-retour automatique

```sh
./jouer.sh --vulkan --visite-passages
```

Le [contrôleur](../../src/galeries_course.hpp) décolle du même [point de départ](../../src/street_pads.hpp) que le joueur rue Dussoubs. Les cibles de position et de cap produisent des commandes des manches en mode Acro. Le moteur physique effectue huit pas par image à 480 Hz, avec les collisions et la circulation. Le drone regarde les vitrines à l’aller puis vole plus bas au retour. Échap interrompt la visite.

| Repère | Aller | Retour |
| --- | ---: | ---: |
| Grand-Cerf côté Dussoubs | 3,8 s | 92,5 s |
| Grand-Cerf côté Saint-Denis | 30,2 s | 67,9 s |
| Bourg-l’Abbé côté Saint-Denis | 35,6 s | 62,5 s |
| Bourg-l’Abbé côté Palestro | 46,7 s | 51,5 s |

Les repères correspondent à 96 secondes de simulation. Le temps à l’écran dépend du débit du rendu. La visite masque le HUD en plein écran et conserve la trace, sans calcul de performances.

## Contrôle du vol

Le [test CPU](../../tests/galeries.cpp) vérifie les dix points de passage dans l’ordre, les appuis sous le drone, son écart à l’axe et les verrières de chaque côté du faîtage. Il peut exporter les 5 760 états de référence dans un nouveau fichier.

```sh
cmake --build build --target galeries_test
build/galeries_test --trace "$(mktemp -d)/galeries.csv"
```

L’ancienne carte arrêtait le vol contre la première façade à 3,71 s. Une fois les deux galeries ouvertes, le test sur les profils de circulation locale, calme et dense atteint 387,92 m et les dix repères. Dans les galeries, le centre du drone passe entre 1,34 et 2,29 m au-dessus du sol. Le plus grand écart sur Z à abscisse X identique vaut 12,5 cm. À chaque vol, 1 941 sondages verticaux rencontrent la verrière du Grand-Cerf et 625 celle du Bourg-l’Abbé. Ces nombres décrivent le vol de référence sur CPU.

## Chronométrage sur la Radeon 780M

Le jeu propose `./jouer.sh --vulkan --chrono-passages` pour ce même tracé en plein écran. Le profil est imposé en Extrême 110 %, TAA et MSAA 4×, sans limiteur. Le jeu doit rester au premier plan. Pour les mesures par Codex, suivre les [consignes locales](../v16/relais-780m.md). Une fois le relais confirmé et libre, la demande correspondante est `python3 tools/codex_780m.py demander --sdl-gpu --chrono-passages --passes 1 --attendre`. Le code du trajet dans les rapports est `galeries`. Le site 47 du premier relevé devient le départ numéroté 45 à partir des [défis des passages](../v87/README.md). Le [vérificateur](../../tools/verifier_halles.py) compare le vol image par image à la référence et distingue les deux passages, la traversée de Saint-Denis et les deux extrémités.

## Résultats du 26 décembre

Mesure sur Radeon 780M en Vulkan sous Wayland, RADV PHOENIX, 1 920 × 1 200 en plein écran, scène et reflets maintenus à 2 112 × 1 320, TAA et MSAA 4×. Les trois contrôles de périphérique concordent avec le rapport. Les 5 760 images sont conformes au vol de référence. Sur ce seul passage chronométré, la moyenne atteint **58,81 i/s**, le P99 vaut **20,44 ms** et l’image la plus lente prend **22,61 ms** à 6,75 s dans le Grand-Cerf. 160 images dépassent 20 ms.

| Secteur | Sens | Images | Moyenne | P99 | Pire image | Plus de 20 ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Grand-Cerf | Aller | 1584 | 61,38 i/s | 18,92 ms | 22,61 ms | 1 |
| Grand-Cerf | Retour | 1476 | 53,75 i/s | 20,66 ms | 22,49 ms | 73 |
| Bourg-l’Abbé | Aller | 666 | 62,43 i/s | 19,71 ms | 20,88 ms | 6 |
| Bourg-l’Abbé | Retour | 660 | 53,73 i/s | 20,82 ms | 21,54 ms | 79 |
| Saint-Denis | Aller | 324 | 65,37 i/s | 18,31 ms | 19,60 ms | 0 |
| Saint-Denis | Retour | 324 | 62,04 i/s | 17,69 ms | 18,02 ms | 0 |

Les deux tronçons de retour sous verrière concentrent 152 des 160 images dépassant 20 ms. Le retour emprunte les mêmes galeries plus bas et dans l’autre sens. Ce relevé unique ne permet pas de départager les effets du cadrage et de la durée du vol. Les moyennes par secteur sont calculées sur les intervalles complets entre images, simulation et attente du GPU comprises. Les départs, le demi-tour à Palestro et l’arrivée représentent 726 images supplémentaires comprises dans le total. La carte antérieure à l’ouverture ne permettait pas de chronométrer ce trajet complet.

Le lecteur interactif présente la moyenne de six intervalles par point, synchronisée avec la position sur le parcours. La ligne des 20 ms indique le temps d’image correspondant à 50 i/s.
