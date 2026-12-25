# IKAROS 0.23.0-dev · Phase 2 · Paris et Perth à hauteur de rue

Depuis les arcades de Rivoli, le drone peut longer les vitrines éclairées, passer devant les terrasses et suivre la piste cyclable vers la Concorde. Une seule [2 CV tricolore](trajet.md) parcourt Paris au milieu de la circulation. Sa position change d’une partie à l’autre. On peut la croiser près de l’Opéra ou sur les Champs-Élysées.

## La rue et les gares

| Lieu | Ce que l’on peut observer |
|---|---|
| Rivoli et Elizabeth Quay | [Passants et terrasses](people.md) avec gestes, accessoires, réactions au drone, chaises tressées et vaisselle. |
| Paris et Perth | [Douze profils automobiles](mobility.md), braquage, clignotants, feux stop et vitrage. Les sièges sont simulés par projection. |
| Piste de Rivoli | [58 cyclistes](mobility.md#la-piste-de-rivoli) avec trois postures, des appuis sur le guidon et des contacts synchronisés avec les mouvements. |
| Gare du Nord, de l’Est, Saint-Lazare, Montparnasse et Austerlitz | [Douze trains en mouvement et quatorze stationnés](rail.md), avec accélération, freinage et portes côté quai. |
| Bastille et Austerlitz | Quatre métros sur les parties visibles des lignes 1 et 5. À Austerlitz, les rames traversent la nef sur le tablier sans quai. |
| Gares et station de Bastille | [70 voyageurs sur 14 voies](voyageurs.md) anticipent les arrivées, attendent sur le côté des portes puis reviennent à leur point d’attente. |

Les mouvements ferroviaires restent locaux à chaque gare ou tronçon. Les voyageurs restent à quai. Les données de la carte de Perth ne fournissent pas encore de voies exploitables pour ces rames.

## Vitrines et pierre de Rivoli

Le [préparateur](../../tools/bake_rivoli.cpp) transforme [trois matériaux de référence](../../CREDITS.md) en données de grain, de relief et de rugosité. Le [décor des boutiques](../../tools/rivoli_shops.hpp) ajoute trois familles de vitrines fictives, une librairie, une pâtisserie et une parfumerie. Les fonds, les marchandises et les éclairages se déplacent en perspective au travers de la vitre. L’effet est calculé dans le [programme de rendu](../../src/gpu/rivoli.glsl). Ces intérieurs ne sont pas visitables.

Les 181 bandeaux suivent 32 rangées de travées. Le [repérage des enseignes](../../src/rivoli_gallery.hpp) se fait sur une copie de la géométrie avant sa réorganisation pour le GPU. Les montants ne coupent plus les lettres. Les triangles de collision restent inchangés sur la galerie. Le détail des matières s’estompe entre 27 et 55 m et reste désactivé dans la passe de réflexion.

La compilation Vulkan produit `gpu/rivoli.ikm`. Les six couches RGBA8 de 1 024 × 1 024 comptent chacune onze niveaux, pour 33 554 424 octets utiles au total. Le [lecteur](../../src/gpu/rivoli_materials.hpp) contrôle le format, la taille et la somme de contrôle. Si le fichier manque ou est endommagé, les textures de base prennent le relais. Ce pilote concerne le rendu Vulkan de Paris. Les autres cartes et OpenGL conservent leurs matériaux habituels.

## Validation

Les tests du projet vérifient les trajets, les collisions, les accessoires, les niveaux de détail et l’intégrité des cartes. Les mesures de la Radeon sont réalisées séparément.

```sh
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
PYTHONPATH="$PWD/tools" python3 -B -m unittest discover -s tests -p 'test_*.py'
build/deuche_test --sweep
```

Le 24 décembre 2026, 74 tests C++ et 102 tests Python ont réussi. Les 34 modules SPIR-V ont été validés hors ligne. Sur 504 vues simulées des quais, les données moyennes de géométrie des voyageurs passent de 193 821 à 143 033 octets. Sur 16 vues de terrasses, celles des clients et du mobilier passent de 727 463 à 497 564 octets. La comparaison porte sur les mêmes nouveaux acteurs avant et après simplification à distance. Elle ne mesure ni la charge CPU totale ni le nombre d’images par seconde.

Un passage par trajet sur AMD Radeon 780M Graphics, Vulkan RADV, Wayland, 1 920 × 1 200, profil moyen dynamique limité à 60 images/s, TAA et MSAA 4×. Les deux trajets ont conservé la scène et les reflets à 100 %.

| Trajet | Images | Moyenne | 1 % bas | P99 | Plus lente | Plus de 20,83 ms |
|---|---:|---:|---:|---:|---:|---:|
| Rivoli | 1 792 | 59,72 i/s | 51,30 i/s | 18,60 ms | 21,49 ms | 2 |
| Seine | 1 786 | 59,53 i/s | 49,32 i/s | 19,65 ms | 21,28 ms | 4 |

La régularité des deux passages est inférieure à celle de la [phase 1](../v64/README.md). Les six images au-delà de 20,83 ms restent sous 22 ms. Quatre surviennent sur la Seine entre 23,96 et 26,61 s. Aucun chargement de dalle sur place n’a été relevé. Un seul passage par version ne permet pas de désigner une cause. Ces vols ne mesurent pas la fluidité dans les gares ni à Perth.
