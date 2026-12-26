# 10ᵉ · De Verdun à la place du Colonel-Fabien

En vol rasant, longer les deux fosses de l’[avenue de Verdun](https://www.openstreetmap.org/way/575293001), puis rejoindre l’impasse Boutron. Les pastilles en relief marquent les trois hauts de volée. À la descente, viser l’une des deux bandes claires pour passer à côté des lampadaires centraux.

## Ce qui change

- **[Square de Verdun](https://www.openstreetmap.org/way/78443895), avenue et [place Raoul-Follereau](https://www.openstreetmap.org/way/1354298084)** · Cinq grilles ajourées en fonte suivent le dévers au pied des arbres. Leur diamètre extérieur est de 1,40 m, leur jour central dépend de la section de chaque tronc. La couronne métallique reste un obstacle. Le revêtement immédiatement adjacent porte le drone.
- **[Impasse Boutron](../v92/gares.md)** · Six bandes à plots épousent les trois paliers. Quatre lampadaires, dont celui de l’avenue, reçoivent des socles boulonnés ajustés au sol du jeu. Les rampes, les 32 marches, les lanternes et leurs positions restent inchangées.
- **[Place du Colonel-Fabien](https://www.openstreetmap.org/way/1498284484)** · La couronne trop basse d’un même arbre touchait la sonde en deux points. Le calque redimensionne seulement l’instance 21 du bloc 41305 et raccorde le tronc au sol. Position, orientation et teinte conservées.

## Mesures et interprétation

Dans la dalle LiDAR HD IGN `LHD_FXX_0653_6865_PTS_LAMB93_IGN69.copc.laz`, un disque de rayon 1,90 m centré sur le tronc de Fabien (653 822,195 et 6 864 389,828 m en Lambert-93) donne 195 échos du sol en classe 2 et 29 de végétation haute en classe 5. Après retrait des 26,90 m du repère du jeu, la médiane du sol vaut 28,640 m et le 95ᵉ centile de la végétation 33,194 m. On retient donc 4,55 m de haut. Le dégagement sous les premières branches de 2,45 m est une interprétation, comme le dessin des grilles, des plots et des socles. Le couvert voisin limite la précision de l’estimation.

Sources locales du 26 décembre 2026 · © contributeurs OpenStreetMap, ODbL 1.0, et LiDAR HD IGN, Licence Ouverte 2.0. Les vues de référence de [Boutron](../v92/gares.md) et [Follereau](../v91/raoul.md) documentent le contexte. Aucune nouvelle photographie ne confirme le détail du mobilier.

## Contrôle CPU

Sur la base de 54 088 blocs arrêtée à `vincentbis.ikh`, le [générateur](../../tools/paris_verdun94.py) ajoute sept blocs et en remplace un. Les 5 020 triangles supplémentaires se répartissent entre le raccord du tronc (8), les socles à 132 m (664) et les reliefs à 58 m (4 348).

```sh
python3 tools/paris_verdun94.py --out .work/verdun94/verdun94.ikh
```

Le [relevé](../v88/releve.py) avec ce seul calque fait passer le 10ᵉ de 18 à 16 signaux sans nouvelle alerte. Les cinq arbres et quatre lampadaires de Verdun, Boutron et Follereau restent détectés. Le dénivelé près de la passerelle de Follereau reste inchangé. Le [test local](../../tests/verdun94.cpp) contrôle les deux sens de passage, les appuis et les obstacles. Les tests Gares 92 et Raoul-Follereau passent également. Les sept couples de vues CPU incluent les arbres du modèle de collision. Ces vues ne mesurent ni l’éclairage Vulkan ni le scintillement en mouvement.
