# 1ᵉʳ · La Canopée, du jardin à la rue Pierre-Lescot

Décoller depuis le jardin Nelson-Mandela avec `./jouer.sh --vulkan --extreme-110 --paris 21`. Rejoindre la colonnade de gauche pour longer le Café des Halles ou celle de droite pour passer devant Sucre Fin. Les deux bandes de pierre suivent le bord du patio et mènent au parvis Pierre-Lescot. À la sortie, franchir les deux rangées de bornes à un mètre du sol et garder les panneaux en vue. Le panneau sud déborde sur la droite du trajet si l’on prolonge sa ligne à un mètre de l’axe.

## Deux parcours, trois paliers

Les voies [173314679](https://www.openstreetmap.org/way/173314679) et [409117859](https://www.openstreetmap.org/way/409117859) de l’extrait local © contributeurs OpenStreetMap, [ODbL](https://www.openstreetmap.org/copyright), remontent toutes deux à un relevé d’avril 2016. Les versions datent respectivement du 2 mars et du 9 novembre 2022. Elles décrivent deux voies piétonnes en béton éclairées. Leurs attributs ne précisent ni la cote du sol ni l’implantation des vitrines.

Sur les 101 stations de ces tracés, les [31 contacts de la sonde](bilan.csv) restent dans les mêmes blocs. Les lignes passent à travers les commerces, les vitrages ou le mobilier dans le modèle actuel. Par exemple, l’axe nord suit la façade des quatre boutiques à quelques centimètres près. Les 31 signaux restent à l’inventaire. Les deux cheminements proposés pour le jeu dévient ces lignes vers l’espace disponible entre poteaux et garde-corps. Chacun mesure **127,87 m**. La bande centrale de 2,84 m et ses bordures de 17 cm sont intégrées dans le dallage, sans plaque supplémentaire. Elles préservent les 19 magasins accessibles, les vitrines fixes, les portes culturelles et les deux terrasses du [Forum](../v83/README.md).

Le contrôle des paliers a révélé d’autres défauts. Les garde-corps coupaient les accès des passerelles sur 1,60 m au nord et au sud et 53 cm à l’est. La poutre périphérique dépassait de 10 cm au-dessus des tabliers, avec un ressaut atteignant 18,55 cm côté Lescot. Les vitrages de protection s’arrêtent maintenant aux montants des passerelles. Les deux derniers mètres de chaque accès rejoignent la pente de la galerie. La différence de cote à rattraper à l’est est de 8,55 cm. La passerelle orientale est élargie côté nord, de 4,11 m à 5 m, pour garder la trajectoire FPV historique au-dessus du tablier après fermeture du garde-corps. Cette largeur relève de l’interprétation du jeu. Un chanfrein de 3 cm rentre sous les dalles pour absorber les écarts d’arrondi des sommets.

## Parvis Pierre-Lescot

Les deux rangées de pierre remplacent les douze potelets génériques du parvis. Le [générateur de mobilier](../../tools/furniture.py) exclut ces anciens emplacements pour laisser libres les intervalles entre les bornes. Le mobilier commun conserve 826 objets à Paris et 277 à Perth.

- Les [photos du 8 mai 2025](https://panoramax.ign.fr/#pic=6b27271d-566d-405d-ac76-8b207256fe25) et [du même passage vers le nord](https://panoramax.ign.fr/#pic=abf7c6d4-bd18-4eb8-a1aa-edb36caed93f), Immergis pour la Ville de Paris sur Panoramax IGN, Licence Ouverte 2.0, montrent les bornes en pierre, les supports d’orientation, la couleur du sol et les lames verticales des ailes. La [vue du patio du 3 septembre 2025](https://panoramax.ign.fr/#pic=e7a14ea9-dd2c-46a6-a666-bb6cc0c60111) complète les références des [Halles](../v57/halles.md). Les photographies restent hors des ressources du jeu.
- La [dalle LiDAR HD IGN 0652_6863](https://data.geopf.fr/telechargement/download/LiDARHD-NUALID/NUALHD_1-0__LAZ_LAMB93_KE_2025-06-06/LHD_FXX_0652_6863_PTS_LAMB93_IGN69.copc.laz), Licence Ouverte 2.0, confirme deux alignements de 17 bornes. Le filtre sur les points non classés retient 122 et 128 retours. Leurs médianes longitudinales dans le repère des Halles sont de 116,888 et 124,826 m. Leurs altitudes médianes dans le jeu sont de 8,99 et 8,84 m. L’ajustement régulier à 1,70 m d’entraxe est une approximation. La dernière station de la première rangée ne dispose que d’un seul retour retenu. Les dimensions retenues pour les blocs sont de 92 × 54 × 39,1 cm et leurs assises suivent le sol simulé.
- Le texte et la forme des deux panneaux, les joints de dallage, les chanfreins et le rythme des 48 lames de façade sont interprétés. Les hauteurs des lames suivent le [relevé de couverture](../../tools/paris_halles_survey.py). Une zone triangulaire de voirie générique entre les anciens calques des Halles et de Châtelet retrouve le dallage du parvis.

## Reproduction et contrôle CPU

Le [générateur](../../tools/paris_canopee91.py) part des 53 806 blocs de la carte après Marais. Il remplace exactement 740 triangles d’ouvrage et de garde-corps par comparaison des sommets et attributs empaquetés. Il recoupe les dalles 1776, 1777, 1840 et 1841 sans changer leur emprise, préserve les autres éléments de quatre blocs de structure et neuf blocs de détails, puis ajoute quatre blocs. Les inscriptions des panneaux utilisent la portée de proximité de 132 m.

Depuis la racine du jeu, le paramètre facultatif `--lidar` revérifie les deux alignements. Le calque intermédiaire doit être réindexé à l’assemblage sous le nom `parvis.ikh`.

```sh
py=python3
export PYTHONPATH="tools${PYTHONPATH:+:$PYTHONPATH}"
d=.work/controle91
mkdir -p "$d"
"$py" tools/paris_canopee91.py --out "$d/canopee91.ikh" \
    --lidar .work/paris/data/lidar/LHD_FXX_0652_6863_PTS_LAMB93_IGN69.copc.laz
ctest --test-dir build --output-on-failure -R '^(canopee91|forum|forum_surface|halles|halles_social|chatelet)$'
```

Le [test](../../tests/canopee91.cpp) vérifie 4 453 appuis et 17 710 balayages de coque, en incluant les obstacles qui doivent arrêter le drone. Il suit les deux parcours à trois hauteurs et trois déports dans les deux sens et contrôle les paliers tous les 2 cm. Les six tests ci-dessus passent isolément sur la base v90 avec ce seul ajout. Les visites des Halles et de Châtelet couvrent respectivement 4 800 et 7 200 images simulées. Le test des paliers et des cheminements passe également sur la carte assemblée de 53 887 blocs. Ces contrôles ne mesurent pas la fluidité sur GPU.
