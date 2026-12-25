# IKAROS 0.23 · Phase 10 · Choisir son premier virage

## Avant le décollage

Dans le lanceur, choisis **Vol libre**. À Paris et Perth, ouvre la carte des départs avec **M** ou un clic sur le stick gauche. Survole un repère ou parcours la liste avec les flèches ou la croix directionnelle. Au Val d’Or, change de ponton dans le sélecteur de départ.

La vignette joue trois secondes de vol sur le lieu choisi. Clique sur l’image, appuie sur **P** ou clique sur le stick droit pour mettre en pause, reprendre ou rejouer. Un changement de point réinitialise la lecture. Chaque trajet est cadré pour révéler le site. Le décollage manuel conserve son point et sa hauteur d’origine.

| Carte | Départs | Exemple de repère |
|---|---:|---|
| Paris | 43 | L’Opéra apparaît dans l’axe de l’avenue. Au Tertre, la caméra longe les tables. |
| Perth | 6 | Du parc ouest, la ville se détache au-dessus de la canopée. |
| Val d’Or | 2 | Les deux pontons orientent le premier survol du lac. |

Les [51 courtes séquences](../../assets/previews) sont muettes et se lisent hors connexion. La sélection doit rester stable 180 ms pour éviter de charger les fichiers traversés par le pointeur. Le [lecteur](../../src/menu/site_preview.hpp) décode une image JPEG de 480 × 300 à la fois, au maximum 20 fois par seconde. La carte et ses libellés restent en cache. En cas d’aperçu absent ou endommagé, le départ reste disponible.

## Paris du ciel à la rue

Le [catalogue](../../tools/paris-200.csv) décrit **200 lieux** avec une position, un rayon et un élément à préserver. Il sert à la génération des lointains et au cadrage des vues de contrôle. Les 200 vues englobent des ponts, jardins, places et panoramas. Elles ne correspondent pas à 200 bâtiments reconstruits un par un.

- Le [panorama](../../tools/paris_toits/README.md#panorama-parisien-de-la-023) reprend la teinte des façades proches de 51 841 bâtiments et celle de 50 996 toits issue de l’orthophoto. Sur les 2 315 toits retravaillés, l’écart absolu moyen aux hauteurs LiDAR par cellule passe de 2,24 m à 0,90 m. Les 328 961 cellules utilisées ont servi à ajuster les volumes. Cette comparaison mesure leur cohérence avec les relevés d’origine.
- Les 200 périmètres bénéficient du terrain fin. Dans 156, on trouve directement un sommet de la géométrie lointaine des îlots ou des édifices résidents. Pour les seuls îlots, cette présence passe de 143 à 176 puis 195 secteurs en élargissant le périmètre de 0, 45 puis 95 mètres.
- Les [sept silhouettes](sommets.md) corrigent notamment le socle et la torche de la Liberté, les deux flèches et la rosace de Sainte-Clotilde, la façade de Saint-Pierre de Chaillot et les coupoles du quai Branly. Les coupes LiDAR guident les dimensions. Les détails sont interprétés à partir de références photographiques.

- Sur la [butte Montmartre](butte.md), la vue du parvis s’étend vers Paris. Au pied du Sacré-Cœur, deux cabines desservent les gares du funiculaire. Les marches du square Louise-Michel et ses fontaines, le clocher de Saint-Pierre, la maison du Bel Air et les devantures du Tertre, de la Maison Rose et du Consulat sont visibles en vol libre. Le jeu tient compte de la pente sous les tables et des mouvements des cabines pour les collisions.

## Matières et mouvement

Sous Vulkan, les [matériaux de quartier](../../src/gpu/district_pbr.glsl) distinguent murs, pignons et toitures à Paris, verre, métal et peinture à Perth. Le traitement rejoint progressivement les couleurs lointaines à 75 m. En incluant cette marge autour de chaque lieu, le contrôle géométrique identifie des triangles éligibles dans 192 périmètres parisiens et à cinq départs de Perth sur six. Le parc ouest est boisé. Ces comptages ne mesurent ni la visibilité depuis une caméra, ni la proportion de pixels concernés.

Le feuillage et les ombres proches suivent le mouvement du vent et le souffle du drone. La sélection la plus fine concerne jusqu’à douze arbres dans un rayon de 22 m en Extrême. Le mouvement des mains et du buste est coordonné sur les terrasses et chez les promeneurs. Sur l’eau, les coups de pagaie des kayakistes alternent.

## Reproduire les contrôles

- Les tests CPU `preview_path` et `site_preview` vérifient les trajets, le format, la lecture et les erreurs. `menu_window` contrôle les commandes avec une fenêtre de test. Quand les 51 fichiers sont installés, il exerce aussi le décodage. Ces contrôles ne donnent pas de débit graphique.
- Les [vues de contrôle](../../src/gpu/paris_inspection.hpp) et les [plans de départ](../../src/gpu/preview_path.hpp) sont produits ensemble par le [relais local](../v16/relais-780m.md) avec une demande `--sdl-gpu --apercus --passes 1`. Le jeu rend en 2 112 × 1 320, puis ramène chaque image à 1 920 × 1 200 et réduit les plans de départ à 480 × 300. Le rendu est hors écran. Les 20 images/s sont la cadence de lecture du lanceur.
- Après tout changement des volumes d’une carte, recalculer la lumière locale de cette carte avec `ikaros_local_light`, puis contrôler les fichiers avec `gpu_local` et `local_bake`. L’exécution manuelle accepte les installations partielles. Les nouveaux contrôles en vol et les séances de capture exigent les volumes complets.
- Les [vols prolongés et les cinq défis urbains](../v72/README.md) sont contrôlés séparément. Les optimisations du lanceur à décider après une session de jeu et la diffusion publique restent des étapes ultérieures.
