# IKAROS 0.23 · Lumière sous les arcades

À 36 m de l’entrée est du passage du Meurice, le sol reçoit environ **58,5 % du ciel diffus côté rue, 14,4 % sous la voûte et 11,2 % au seuil**. Au centre du même passage, le dessous de la voûte reçoit uniquement la lumière renvoyée par les surfaces voisines. Un seul échantillon par colonne ne permettait pas de séparer ces orientations et ces hauteurs.

Le [champ général](../v51/README.md) reste disponible sur toute la carte. Quatre volumes ajoutent des mesures locales pour le moteur SDL GPU. Leurs limites suivent les [secteurs de contrôle de la phase 4](../v66/phase-4.md).

## Ce que contient une sonde

Le [générateur](../../tools/bake_local_light.cpp) charge la géométrie fixe à sa définition la plus fine. À Rivoli, il utilise les [arcades corrigées](../../src/rivoli_gallery.hpp), y compris les seuils dans la couche de détail. Aux Halles, il ajoute la [devanture et la toile du café](../../src/storefront_render.hpp). À Perth, le maillage de la passerelle sépare le pont de l’espace au-dessus de l’eau. Au lac, les triangles viennent du relief, du chalet, des pontons et du parcours.

[Embree 4](../../tools/local_light_bake.hpp) travaille sur le processeur pendant la préparation des données. Chaque sonde lance 512 rayons répartis sur la sphère. Chaque segment mesure au plus 64 m. Les calculs se font en mètres autour du centre du volume pour conserver la précision au voisinage des murs.

- Un rayon libre au-dessus de l’horizon contribue au ciel direct. Une surface horizontale orientée vers le haut et entièrement dégagée reçoit 1, un mur vertical en plein air reçoit 0,5 et une surface orientée vers le bas reçoit 0.
- Au premier obstacle, le calcul oriente la normale vers la sonde, décale le départ de 2 mm puis vérifie la visibilité du ciel par un second rayon. La direction suit une distribution en cosinus sur la partie de l’hémisphère située au-dessus de l’horizon. Une surface orientée vers le bas ne renvoie donc aucun ciel direct. Les teintes des surfaces donnent une approximation de leur albédo diffus linéaire, plafonnée à 0,79 par canal.
- Le calcul intègre les contributions selon les normales du monde +X, −X, +Y, −Y, +Z et −Z. Chaque face stocke le premier rebond en RVB et la part de ciel direct en alpha. Le [format IKZ1](../../src/gpu/local_light.hpp) consomme 24 octets par sonde avant compression. L’orientation de la grille concerne uniquement la position des échantillons.

Le [rendu](../../src/gpu/lighting.glsl) interpole les sondes du côté de la normale, puis combine les faces en fonction de l’orientation du récepteur. Les mêmes données éclairent les objets fixes et les acteurs proches. Les passants, véhicules, feuilles mobiles, ombres solaires, émissions et reflets ne sont pas figés dans le fichier. Les rayons ignorent les verrières transparentes, les éclaboussures et les bassins. Le calcul ne simule ni la transmission à travers le verre ni les rebonds successifs. Le pas de 35 à 50 cm limite le détail près des objets plus fins.

## Coût de préparation

Une génération par réglage sur Ryzen 7 PRO 8840HS, Embree 4.4.1, compilation optimisée. Chaque carte a été traitée dans un processus distinct, dans l’ordre Paris, Perth, lac. La première zone de chaque carte inclut le chargement du décor. Le temps par zone inclut la compression, la relecture et la vérification des octets.

| Secteur | Grille X × Y × Z | Pas X × Y × Z en cm | Sondes | Fichier en octets | 1 fil | 6 fils |
|---|---|---|---:|---:|---:|---:|
| Rivoli | 401 × 25 × 33 | 42 × 40 × 35 | 330 825 | 1 808 705 | 66,38 s | 12,13 s |
| Les Halles | 65 × 21 × 57 | 40 × 40 × 40 | 77 805 | 444 621 | 8,60 s | 1,58 s |
| Elizabeth Quay | 149 × 27 × 73 | 50 × 40 × 50 | 293 679 | 2 374 794 | 22,26 s | 4,82 s |
| Val d’Or | 111 × 29 × 95 | 35 × 35 × 35 | 305 805 | 1 777 306 | 20,81 s | 4,04 s |

Les deux générations des quatre fichiers ont donné **exactement les mêmes octets**. Les durées murales cumulées des trois processus étaient de 118,06 s avec un fil et de 22,58 s avec six. À six fils, le pic de mémoire résidente du générateur atteignait 266,9 Mio à Paris, 318,9 Mio à Perth et 44,2 Mio au lac. Les quatre fichiers totalisent 6,11 Mio sur disque. Le contenu RGBA brut représente 9,35 Mio à Paris, 6,72 Mio à Perth et 7,00 Mio au lac. Ces chiffres décrivent la préparation CPU et le volume des données. La consommation effective du jeu et les temps de trame nécessitent des mesures distinctes.

## Contrôles sur processeur

Les pourcentages ci-dessous sont des lectures trilinéaires du canal de ciel, en coordonnées du jeu. La lumière solaire et les réglages de caméra n’interviennent pas dans ces valeurs.

| Contrôle | Résultat |
|---|---|
| Rivoli, axe du passage à 36 m de l’entrée est | À Y = 6,8 m, la face +Y reçoit 14,4 % de ciel. À Y = 12,6 m, la face −Y reçoit 0 % de ciel et un rebond RVB de (0,064, 0,060, 0,048). |
| Rivoli, piliers à 35,2 et 38,8 m | À Y = 7,5 m, les faces orientées vers la rue reçoivent environ 44,5 % de ciel. Les faces intérieures reçoivent moins de 0,6 %. |
| Les Halles, café de la terrasse 3 | À Y = 9,1 m, la face +Y passe de 18,5 % à 45 cm de la façade à 41,9 % à 3 m. |
| Perth, X = 61 m, Z = −84 m | La face +Y reçoit 1,9 % à Y = 4,7 m sous le tablier et 96,1 % à Y = 6,2 m au-dessus. |
| Chalet est, Z = −87,5 m | À Y = 1,7 m, la face +Y reçoit 84,6 % au bout du ponton et 47,1 % près de l’avancée du toit. |

Le [test](../../tests/local_bake.cpp) vérifie un ciel dégagé, une paroi sans épaisseur, deux orientations de triangles, un rebond coloré et une seconde surface qui intercepte ce rebond. Il suit aussi les parcours piétons des [arcades](../../src/street_motion.hpp) et de la [passerelle](../../src/water_motion.hpp) tous les 2 cm. Sur les 12 492 positions de Rivoli, la part de ciel à hauteur de tête varie de 6,2 à 15,7 %. Sur les 3 540 positions de Perth, la part de ciel au niveau des chaussures reste entre 93,2 et 97,6 %. Ces lectures permettent de détecter une fuite à travers le plafond ou le tablier. L’apparence des silhouettes en mouvement reste à contrôler sur les images du jeu.

## Régénérer dans un répertoire séparé

Depuis la racine du dépôt, avec les dépendances de compilation SDL GPU, `glslc` et le paquet de développement Embree 4 détectable par CMake, préparer deux lots indépendants et les comparer. Le jeu peut charger les fichiers déjà fournis sans installer Embree.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target ikaros_local_light local_bake_test
for n in 6 1
do
    for carte in paris perth alpine
    do
        build/ikaros_local_light "$carte" "build/controle-lumiere-$n" "$n"
    done
    build/local_bake_test "build/controle-lumiere-$n"
done
for zone in rivoli halles quay chalet
do
    cmp "build/controle-lumiere-1/$zone.ikz" "build/controle-lumiere-6/$zone.ikz"
done
```

La [configuration de construction](../../tools/local_light.cmake) calcule une révision par carte à partir du générateur et des sources de géométrie. Pour préparer une distribution, placer les quatre fichiers vérifiés dans `assets/light/`, puis reconfigurer CMake et reconstruire la cible `ikaros_gpu`. Un cache absent, corrompu ou d’une autre révision laisse le champ général actif dans la zone concernée.
