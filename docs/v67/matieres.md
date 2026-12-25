# IKAROS 0.23 · À hauteur de vitrine

À Paris, partir de Rivoli et longer les boutiques sous les arcades du Meurice. En passant devant la parfumerie, observer les deux poignées qui se détachent des flacons, puis les reflets des arches sur le verre. Un vol près du sol permet de suivre le filet de laiton sur le bois et la moulure des pieds de piliers.

## Ce qui suit le relief

Les soubassements de deux immeubles peuvent différer de plus de 80 cm en altitude. Une limite de hauteur commune faisait pivoter les fibres au milieu de certains montants. Le [repérage des surfaces](../../src/rivoli_gallery.hpp) utilise désormais les dimensions de chaque face. Il écrit les coordonnées de texture sur la copie graphique à la lecture des quartiers.

| Éléments contrôlés | Repère sur le modèle |
|---|---|
| 189 pieds de piliers | 756 faces verticales de 49 cm de haut, avec pierre d’un seul tenant, patine et filet en creux. |
| 181 soubassements de Rivoli | Quatre panneaux par devanture, sur les 67 cm de bois sous les vitres. |
| 543 traverses | Le fil du chêne suit les trois traverses de 82 mm de chaque boutique. |
| 362 poignées | Le bord avant en laiton se trouve à environ 48 mm de la vitre. |
| 331 autres boutiques à Paris et 138 à Perth | Trois panneaux par [devanture](../../src/storefront_render.hpp), sous les montants des baies. |

Les poignées, les montants et les baguettes en laiton sont déjà présents dans le [maillage architectural](../../tools/paris_architecture.py). Leur copie peinte sur le verre apparaissait en décalé dans une vue oblique. Le [matériau de Rivoli](../../src/gpu/rivoli.glsl) laisse le maillage dessiner ces éléments. Il s’efface complètement à 55 m, avant la limite de 58 m des plus petits détails en relief. Le comptoir masque aussi le bas de l’étagère du fond.

## Filtrage pendant le vol

- Sur les dalles, le calcul intègre les deux biseaux de 8 mm autour du joint. Leurs pentes se compensent lorsqu’un seul pixel couvre les deux côtés. L’atténuation fixe au bord des vitrines s’efface avec la montée de [l’éclairage local](cuisson.md).
- Sur le bois, le vernis réfléchit le soleil sur une zone plus large. Le grain conserve sa texture et ses niveaux de détail.
- Dans les vitrines, le choix du niveau de texture utilise les coordonnées continues de toute la rangée. Le passage entre deux boutiques évite ainsi un saut artificiel d’une largeur de vitrine. Le reflet reste une approximation locale des arches, alignée sur chaque travée. Les spots répartissent leur lumière sur l’empreinte du pixel.
- À Paris et Perth, le [matériau commun](../../src/perth_surfaces.hpp) intègre les rayures des toiles sur la largeur du pixel. Les titres s’estompent quand la projection devient trop étroite pour séparer les bandes de l’atlas.

Ces détails concernent la vue principale Vulkan. Le rendu OpenGL conserve son traitement des matériaux. Aucun triangle ni fichier de texture supplémentaire n’est requis pour cette finition. Le cache facultatif de Rivoli garde ses six couches de 1 024 × 1 024 et ses 33 554 424 octets utiles. Son absence laisse les matériaux généraux prendre le relais.

## Essai à profondeur commune sur la Radeon 780M

Lors d’un passage oblique, les flacons proches de la vitre défilent plus vite que le mur du fond. Si le filtre temporel suit le plan de la vitre pour toute la boutique, il rapproche des pixels qui représentent des objets différents. Le [calcul de la vitrine](../../src/gpu/rivoli.glsl) estime la distance supplémentaire jusqu’à la surface visible le long du rayon. L’estimation tient compte des produits, des spots, du fond et de la réflexion dominante. Le [rendu](../../src/gpu/city.frag) la transmet au filtre temporel. La profondeur utilisée pour masquer les objets derrière le verre et les collisions restent inchangées.

Le passage historique de Rivoli cadre surtout les étages et la ferronnerie. La [vue de contrôle des vitrines](../../src/gpu/main.cpp) suit les boutiques à 2,4 m/s, à orientation fixe et sous un angle de champ de 60°. Les 42 images espacées de 1/60 s donnent 40 triplets. Les deux variantes utilisent la même Radeon 780M sous Vulkan, RADV et Wayland, à 1 920 × 1 200 hors écran, avec MSAA 4× et le même filtrage temporel adaptatif. Cette passe ne mesure pas la cadence du jeu.

L’essai compare le suivi du plan de la vitre (`plane`, compilation avec `IK_RIVOLI_PLANE_DEPTH`) au suivi de la profondeur apparente (`base`). Chaque rendu utilise sa propre profondeur pendant le filtrage. Ensuite, pour la mesure seule, on réemploie les profondeurs de `base` sur les deux séries en gardant la luminance propre à chacune. Les deux séries suivent ainsi les mêmes points, avec les mêmes rejets et les mêmes déplacements. Comparer les séries avec leurs profondeurs respectives aurait fait varier aussi la sélection et la trajectoire des pixels mesurés.

Le [contrôle de stabilité](../../src/gpu/flight_stability.hpp) échantillonne un point tous les quatre pixels sur chaque axe. Il reporte chaque point dans les deux images voisines et écarte les projections hors champ ou de profondeur incohérente. Une forte variation correspond à `|L précédente − 2 × L courante + L suivante| > 16`, sur une échelle de 0 à 255. Le gradient local est la moyenne des écarts absolus avec les voisins de droite et du dessous. Les moyennes pondèrent chaque triplet par son nombre de points acceptés.

| Zone de l’image, origine en haut à gauche, bornes hautes exclues | Points par variante | Fortes variations, plan | Profondeur apparente | Gradient, plan | Profondeur apparente |
|---|---:|---:|---:|---:|---:|
| Vitrages, x de 352 à 1 792 et y de 166 à 790 | 2 038 012 | 1,6686 % | 0,6723 % | 2,8783 | 2,8025 |
| Seuils, x de 400 à 1 792 et y de 790 à 1 140 | 1 203 000 | 0,0390 % | 0,0387 % | 2,5975 | 2,5969 |

Dans la bande des vitrages, la fréquence des fortes variations baisse de 59,7 % et le contraste local moyen de 2,6 %. La bande des seuils reste presque inchangée. Ces chiffres portent sur ce passage et cette profondeur de référence. Les reflets et la parallaxe peuvent aussi produire des variations légitimes. L’examen visuel complète donc la mesure.

## Choix du filtre temporel

Sur ces mêmes prises et avec les mêmes points retenus, le [filtre adaptatif choisi](../../src/gpu/temporal.frag) renforce légèrement le suivi des détails en mouvement. Il garde les rejets en cas de changement de profondeur ou de luminance.

| Zone | Plan et filtre précédent | Profondeur corrigée et filtre précédent | Profondeur corrigée et filtre choisi | Gradient avant → choisi |
|---|---:|---:|---:|---:|
| Vitrages | 1,6686 % | 0,6723 % | 0,5689 % | 2,878 → 2,777 |
| Seuils | 0,0390 % | 0,0387 % | 0,0288 % | 2,598 → 2,586 |
| Arcades | 1,1425 % | 1,1392 % | 0,9744 % | 5,480 → 5,389 |
| Vue de Rivoli | 0,9039 % | 0,8929 % | 0,7821 % | 4,474 → 4,409 |

Sur les vitrages, la baisse combinée est de 65,9 % pour les fortes variations et de 3,5 % pour le contraste fin. Une variante plus lissante ramenait les variations des arcades à 0,9126 %, avec un gradient de 5,349. La version retenue conserve davantage de détail. Les chiffres ci-dessus décrivent des variantes comparées hors écran sur la 780M. La sélection des points du contrôle en plein écran peut changer avec la profondeur. Il faut donc garder les deux séries séparées.

## Finitions postérieures à cet essai

Les résultats à points communs précèdent les deux finitions suivantes.

- Les [pièces de laiton](../../src/gpu/city.hpp) utilisent la finition métallique des boutiques. Leur couleur et leur géométrie restent celles de l’archive. Le reflet ponctuel s’atténue quand une poignée de 26 mm devient trop fine à l’écran. Les deux filets horizontaux s’arrêtent aux montants. Sur le soubassement, la couverture du filet tient compte des deux côtés à chaque angle.
- Le masque de proximité couvrait 165 centres de vitrine sur 181. L’extension suit désormais les 32 rangées, y compris les deux vitrines à l’ouest et les quatorze à l’est. Elle concerne le bois et le verre. Le sol, la pierre et les façades conservent leurs limites. Un contrôle sur CPU relève les 64 triangles des rangées vitrées et les 17 376 triangles de bois entièrement couverts à courte distance, ainsi que dix triangles de murs transversaux exclus.

## Contrôle

Depuis la racine du projet, après configuration de la compilation avec le moteur SDL GPU, les commandes suivantes contrôlent les deux programmes de ville, les données des façades et la géométrie sur CPU.

```sh
cmake --build build --target ikaros_shaders gpu_city_test gpu_city_cache_test storefront_test gpu_stability_test gpu_textures_test
ctest --test-dir build --output-on-failure -R '^(gpu_city|gpu_city_cache|storefront|gpu_stability|gpu_textures)$'
```

Le [test des quartiers](../../tests/gpu_city.cpp) contrôle l’orientation des panneaux et l’intégrité des sommets. Il applique aussi la fonction de masque du shader aux extrémités, aux joints et au centre de chaque vitrine, à 27, 41, 55 et 150 m. Le [test du cache](../../tests/gpu_city_cache.cpp) vérifie la présence des poignées et des enseignes après réorganisation des triangles. Le [test des boutiques](../../tests/storefront.cpp) contrôle les faces avant des soubassements et les contacts dans les deux villes.
