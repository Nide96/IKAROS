# Quais, rempart et rues de la rive droite

Les [relevés](../../tools/paris_rivedroite.json) conservent les tailles d’échantillons et les empreintes des trois dalles 0651_6863, 0652_6863 et 0653_6862. L’[outil de mesure](../../tools/paris_rivedroite_survey.py) extrait des coupes dans le [LiDAR HD de l’IGN](https://www.data.gouv.fr/datasets/nuages-de-points-lidar-hd), en Lambert-93 et IGN69. Il compare le contenu de chaque dalle au relevé utilisé. Les cotes du jeu sont exprimées en mètres dans son propre repère.

## Quai de la Mégisserie

La [rangée de commerces](../../tools/paris_megisserie.py) suit la pente du quai. Les auvents remplacent les stores génériques. Les plantes sont disposées des deux côtés d’une allée, avec des présentoirs de graines, des tables et des pots près des façades.

La [vue Panoramax IGN du 8 mai 2025](https://panoramax.ign.fr/api/pictures/b7667cf2-4715-4f87-a1e4-b5d39fd5bac7/sd.jpg) sert à placer les boutiques par rapport aux arbres. Les photographies de [Vilmorin](https://www.leparisien.fr/economie/la-france-leur-doit-encore-son-leadership-dans-les-semences-de-la-graine-de-genie-chez-les-vilmorin-05-06-2025-VU5XIFLOFVE4VLA4TQP7JFVGRI.php), de [Casa Nova](https://www.casanovafrance.com/boutique) et de [Mégie](https://epicurisme-mag.com/megie-une-parenthese-botanique-sur-les-quais-de-paris/) guident les teintes et la disposition du mobilier. Chaque plante est une interprétation. L’inventaire réel des commerces varie.

## Rue Charlemagne

Sur le [terrain de sport](https://www.openstreetmap.org/way/56163088), le sol est redécoupé dans les deux dalles de voirie traversées. Les 136 triangles concernés deviennent 3 792 triangles, lignes de jeu comprises. Les tracés font partie du sol pour éviter que deux surfaces se disputent le même pixel. Les poteaux, les paniers, les buts et les filets encadrent la piste. La bouche des buts est ouverte.

Le [modèle](../../tools/paris_charlemagne.py) suit plusieurs coupes du mur, de ses tours et du terrain. Les hauteurs des tronçons intermédiaires sont interpolées. Les photos de la [Ville de Paris](https://www.paris.fr/pages/sur-la-piste-de-l-enceinte-medievale-philippe-auguste-rive-droite-episode-1-2-20729), le [projet de NP2F photographié par Antoine Espinasseau](https://www.np2f.com/projet/stadium-charlemagne/) et la [vue Panoramax du 5 avril 2026](https://panoramax.openstreetmap.fr/api/pictures/e866a9df-e70b-4757-ae58-387480d05ac4/sd.jpg) aident à lire les parties couvertes ou difficiles à isoler dans les points.

## Place des Vosges

Deux façades de 141,66 m débordaient sur les rues. Le [générateur](../../tools/paris_vosges.py) reprend les limites des bâtiments au droit des deux débouchés au lieu d’attribuer la même longueur à chaque aile. Les deux côtés font désormais environ 131,9 m et 130,7 m. Les arcades, vitrines et toitures se terminent aux nouveaux angles. Le volume de collision suit cette géométrie.

Le [relevé des toits](../../tools/paris_vosges_survey.py) et les vues Panoramax du 9 juin 2025, [côté ouest](https://panoramax.openstreetmap.fr/api/pictures/98624c14-86b8-4cab-a87e-eb64ec121a7f/sd.jpg) et [côté est](https://panoramax.openstreetmap.fr/api/pictures/b5eb187e-921d-4661-983a-13f496a20ff0/sd.jpg), complètent le plan. Les [tests de géométrie](../../tests/test_paris_vosges.py) et les [traversées avec le gabarit du drone](../../tests/reperes.cpp) contrôlent les deux rues et les porches.

## Reproduire les deux derniers calques

Après la reconstitution des cartes par CMake, utiliser les mesures fournies avec NumPy et Shapely. Les résultats temporaires restent hors de la carte installée.

```sh
out=$(mktemp -d)
python3 tools/paris_rivedroite.py --source assets/paris --out "$out"
cmp assets/paris/megisserie.ikh "$out/megisserie.ikh"
cmp assets/paris/charlemagne.ikh "$out/charlemagne.ikh"
```

Le [contrôle CPU](../../tests/rive_sites.cpp) vérifie le passage du drone parmi les étals, les obstacles, l’enceinte et la continuité du sol. Les photographies de référence ne sont pas redistribuées.
