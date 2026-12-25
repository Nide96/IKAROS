# IKAROS 0.23 · Reflets à Paris en vol incliné

## Origine du ralentissement

Le coût de la seconde vue de Paris augmentait quand le drone s’inclinait. Le moteur produit cette vue retournée pour la Seine, même quand les immeubles cachent une large partie de l’eau. Avec un horizon en diagonale, une zone de réflexion très mince peut traverser toutes les lignes de l’image. À 40,66 s dans le panorama du Sacré-Cœur, l’ancien calcul conservait les 1 320 lignes. À Rivoli, il en conservait 670 à 63,41 s.

Des essais de diagnostic sur les deux angles ont isolé ce poste. Sur la 780M, à caméra fixe hors écran, le temps médian de l’image passait de 28,92 à 13,94 ms à Rivoli et de 34,75 à 14,99 ms à Montmartre quand la sonde réutilisait un reflet déjà produit. À Rivoli, couper la neige donnait 28,66 ms. Ces valeurs sont des mesures de l’image entière, avec 17 images pour la première référence et 13 pour les variantes. Elles servent à choisir le travail à optimiser. Le jeu conserve la neige et recalcule les reflets à chaque image.

## Ce qui change

- La [détection des zones d’eau](../../src/gpu/reflection.hpp) exploite la distance minimale à l’eau visible établie par le terrain. Quand celle-ci dépasse 450 m, les ondulations ne déplacent déjà plus les coordonnées du reflet. Une grille de 64 × 40 cases suit l’inclinaison de la caméra dans les deux axes. Elle protège tout rayon susceptible d’atteindre l’eau et le voisinage requis par l’anticrénelage et le filtrage.
- Le [rendu de la ville](../../src/gpu/city.hpp) écarte les blocs qui ne peuvent pas contribuer au reflet en testant leur volume complet depuis la caméra symétrique. Le relief de l’horizon conserve toute sa plage de déplacement. Le chargement, l’ordre des surfaces et les changements de niveau de détail sont préservés.
- Le [programme des surfaces opaques](../../src/gpu/city.frag) permet de rejeter les fragments déjà cachés avant le calcul des matériaux. Il conserve la hauteur projetée dans le canal alpha pour le traitement des rives. Les blocs qui traversent l’eau, les surfaces ajourées, les jets des fontaines et l’horizon restent sur le chemin qui vérifie la couverture de chaque pixel.
- Le [moteur Vulkan](../../src/gpu/renderer.hpp) active ces changements pour Paris en jeu normal. La géométrie des reflets utilise un test conservateur avec une marge de 20 pixels. Près de l’eau, pour une caméra à moins de 4 m du plan d’eau, une cible trop petite ou une distance non établie, le test à longue distance reste inactif.

La condition géométrique est simple. Si le point de rencontre d’un rayon avec le plan d’eau est au moins à la distance horizontale D, la pente descendante de ce rayon ne peut pas dépasser la hauteur de la caméra divisée par D. Le test utilise le maximum sur la case entière avant tout rejet. Dans la vue symétrique, une borne supérieure sur la distance du bloc transforme la marge à l’écran en mètres. Le bloc reste dessiné dès que sa contribution est possible.

## Vérifications

Le [test CPU de couverture des reflets](../../tests/gpu_reflections.cpp) replace le drone aux deux instants du ralentissement avec le contrôleur du vol de référence. Il combine cinq angles de roulis et quatre tailles d’image. Il vérifie la couverture des rayons, les bords du filtre et les volumes des objets réfléchis, même si les immeubles cachent en réalité l’eau. Les [tests de géométrie](../../tests/gpu_city.cpp) contrôlent la séparation des surfaces ajourées. Le [contrôle des ressources](../../tests/gpu_local.cpp) vérifie aussi le programme compilé pour la vue symétrique.

Le protocole de [validation des vols Acro](../v72/README.md) mesure cinq trajets sans limiteur avec les mêmes commandes. Comparer les périodes de 60 à 66 s à Rivoli et de 37 à 42 s à Montmartre, le P99 et les images de plus de 33,33 ms. Contrôler aussi les bords de la Seine dans les virages, les vues depuis le pont d’Iéna et les deux autres cartes. Conserver les captures et les temps de vol séparément. Les mesures en profil Moyen à 60 i/s ont un budget différent.

## Extrême 110 %, 125 % et 150 %

Le même calcul de visibilité sert aux trois profils. La zone protégée autour des rayons est définie en pixels du reflet, à sa résolution réelle. La scène et les reflets restent à la même définition pendant les rotations. Un écran de 1 920 × 1 200 donne les tailles ci-dessous.

| Profil | Scène et reflet | Ombres proches |
| --- | ---: | ---: |
| Extrême 110 % | 2 112 × 1 320 | 3 072 × 3 072 |
| Extrême 125 % | 2 400 × 1 500 | 3 072 × 3 072 |
| Extrême 150 % | 2 880 × 1 800 | 3 072 × 3 072 |

Le 25 décembre 2026, sur la Radeon 780M du ThinkPad, Rivoli est passé de 41,75 à 52,53 i/s en moyenne sur deux minutes en plein écran à 110 %. À Montmartre, la vue panoramique de 37 à 42 s est passée de 30,48 à 49,04 i/s. Les deux zones les plus lourdes descendent encore par moments sous 50 i/s.

Pour le 125 % et le 150 %, la comparaison sur la même Radeon porte sur des positions identiques hors écran. Chaque moyenne comprend la simulation, la préparation des commandes et l’attente de fin du rendu Vulkan. Les captures sont prises séparément. Ces durées excluent la présentation à l’écran.

| Passage | Temps par image à 125 % | Temps par image à 150 % |
| --- | ---: | ---: |
| Rivoli, 60 à 66 s | 32,81 → 24,09 ms | 43,13 → 31,06 ms |
| Panorama du Sacré-Cœur, 37 à 42 s | 38,74 → 23,62 ms | 50,15 → 29,63 ms |
| Seine, 60 à 65 s | 26,13 → 20,43 ms | 32,97 → 25,45 ms |

Sur 48 paires d’images à 125 % et 150 %, 40 sont identiques en RVB. Sur les huit autres, 31 pixels changent au total, de 3 niveaux sur 255 au maximum.

## FPS max dans le lanceur

Ouvrir **Image → FPS max**. Le [lanceur](../../src/menu/model.hpp) garde la valeur pour les prochains vols sous Vulkan et OpenGL, y compris lors d’un changement de moteur. Les anciens profils conservent **Sans limite**. Le réglage **Compteur FPS** commande uniquement l’affichage du compteur.

| Choix | Comportement |
| --- | --- |
| Sans limite | Aucune attente supplémentaire du jeu. |
| 60 i/s | Une image toutes les 16,67 ms au mieux. |
| 120 i/s | Une image toutes les 8,33 ms au mieux. |

La [régulation](../../src/frame_limit.hpp) compte le temps déjà passé à traiter les commandes, calculer et présenter l’image. Si ce travail a consommé le temps disponible, l’image suivante peut commencer immédiatement. Le choix du plafond conserve le profil graphique et la simulation à 480 Hz. La puissance du matériel, le mode de présentation et la synchronisation verticale peuvent réduire la cadence réellement affichée.

Les tests chronométrés lancés en ligne de commande gardent leurs propres règles. Le mode historique `--medium` reste limité à 60 i/s. Les [tests du lanceur](../../tests/launch_menu.cpp) vérifient les trois choix, le chargement des anciennes sauvegardes, les valeurs invalides et le calcul des délais.
