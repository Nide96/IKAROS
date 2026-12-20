# Perth, Val d’Or et reflets

[Accueil](../../README.md) · [English](../../README.en.md) · [Mesures sur Radeon 780M](mesures-780m.csv)

## Changer de quartier à Perth

Choisis **Vol → Perth → Vol libre**. Le départ **2** est au milieu des arbres. Il faut parcourir environ 130 m pour rejoindre la première route. Au **6**, les rues sont plus dégagées. Pour changer de site avant le décollage, appuie sur **N**, **L1 + droite** ou **LB + droite**.

| Parc Ouest · 2 | Terrasse Est · 3 |
|---|---|
| ![Route arborée du parc Ouest](perth-2.webp) | ![Passants et voitures de Terrasse Est](perth-3.webp) |
| **Rive Sud · 4** | **Toit Nord · 5** |
| ![Voitures au croisement sur la rive sud](perth-4.webp) | ![Piétons et voitures à proximité du toit nord](perth-5.webp) |
| **Horizon Est · 6** | **Swan River · 1** |
| ![Voitures sur la voie d’Horizon Est](perth-6.webp) | ![Reflets et souffle des hélices sur la Swan](swan.webp) |

Les cinq vues de rue montrent la voie active la plus proche du départ, en regardant dans le sens de circulation. La dernière vue montre le souffle des hélices sur la Swan. Ces captures sont prises hors chronométrage.

### Circulation à moins de 180 m au lancement

| Site | Voitures avant | Voitures maintenant | Nouveaux passants de rue |
|---|---:|---:|---:|
| 2 · Parc Ouest | 0 | 5 | 3 |
| 3 · Terrasse Est | 10 | 26 | 45 |
| 4 · Rive Sud | 0 | 27 | 41 |
| 5 · Toit Nord | 0 | 20 | 70 |
| 6 · Horizon Est | 0 | 24 | 32 |

Le [test de quartier](../../tests/gpu_perth_life.cpp) compte les positions dans le rayon, y compris derrière le drone et les immeubles. Les marcheurs du quai ont leur propre itinéraire. Le jeu sélectionne les véhicules et passants proches à partir d’un index spatial. La physique utilise ces mêmes trajectoires pour les collisions.

Le [générateur](../../tools/perth_traffic.py) déduit les voies et les bordures à partir de la carte locale. Les 2 776 circuits de voitures et les 3 200 parcours piétons sont simulés. Les sens de circulation, les demi-tours et les trottoirs restent approximatifs. Les [données adaptées](../../assets/perth/NOTICE.txt) sont proposées sous ODbL 1.0.

## Forêts et reflets

| Val d’Or, en journée | Le chalet sous la neige |
|---|---|
| ![Kayak et reflets des arbres](lac.webp) | ![Sapins et chalet au bord du lac](chalet.webp) |

Les 22 196 conifères du Val d’Or gardent leur emplacement et leurs collisions. Sous Vulkan, trois niveaux de détail adaptent la géométrie des rameaux à la distance. À Perth, les arbres des quartiers extérieurs gagnent des branches et un feuillage ajouré à proximité sous Vulkan et en qualité élevée sous OpenGL.

Pour observer l’eau, garde le drone en stationnaire au-dessus du lac en GPS. Descends à un mètre, appuie sur **V** et remonte doucement. Le souffle des hélices s’estompe jusqu’à 3,5 m. Sous Vulkan, **T** active ou coupe le filtre temporel.

### Mesurer les variations rapides

Le test Vulkan rend la même animation à caméra fixe, moteurs coupés, sans puis avec filtrage temporel. Chaque série couvre 30 images simulées à 60 Hz. Après les six premières images, le test analyse 162 000 points par image dans la partie basse de la vue. La différence seconde de la luminance, en valeur absolue, mesure les variations brusques sur trois images consécutives. Elle inclut aussi le mouvement naturel des vagues. Un chiffre plus faible indique une image plus stable dans cette zone.


| Reflet | Filtre désactivé | Filtre activé | Baisse de la variation |
|---|---:|---:|---:|
| Swan River | 0,347 | 0,199 | 42,6 % |
| Val d’Or | 0,260 | 0,201 | 22,8 % |
| Seine | 0,226 | 0,173 | 23,2 % |

Ces chiffres isolent l’effet du filtre sur la version actuelle. Ils ne comparent pas deux versions du jeu. La stabilité perçue peut varier en virage rapide ou face au soleil.

### Résultats sur le ThinkPad

Une passe de 30 secondes par parcours sous Wayland avec la Radeon 780M (RADV PHOENIX), Vulkan, profil Moyen, 1 920 × 1 200, MSAA 4× et filtre temporel actif. La synchronisation verticale est coupée et le jeu limite la cadence à 60 FPS.

| Parcours | FPS moyens | 1 % bas | P99 | Images au-delà de 20,83 ms |
|---|---:|---:|---:|---:|
| Perth | 59,87 | 53,57 | 17,56 ms | 3 / 1 797 |
| Val d’Or | 59,99 | 59,73 | 16,70 ms | 0 / 1 800 |
| Paris · Rivoli | 59,90 | 56,80 | 17,01 ms | 0 / 1 798 |
| Paris · Seine | 59,98 | 59,44 | 16,73 ms | 0 / 1 800 |

Les trois descentes supplémentaires au ras de l’eau durent chacune 150 images. Elles atteignent 59,99 FPS de moyenne chacune, souffle des hélices inclus. Le [tableau des mesures](mesures-780m.csv) donne les identifiants des rapports. Les relevés détaillés se trouvent dans `runs/` avec les préfixes `reflets-` et `eau-`.
