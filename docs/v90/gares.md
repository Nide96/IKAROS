# 10ᵉ · Les deux entrées de Dubail et les rues hautes

Depuis le boulevard de Magenta, on peut traverser l’une ou l’autre arcade de Dubail. Les sorties suivent le mur oblique de la cour. En remontant vers Saint-Vincent-de-Paul, comparer le large escalier central avec les pentes latérales de Fénelon et Bossuet. Sur la promenade Haendel, longer le garde-corps à 1,80 m du sol. Une couronne d’arbre descend à droite du trajet vers l’est.

## Relevé et choix

Les tracés proviennent de l’extrait OpenStreetMap commun au [diagnostic des rues](../v88/releve.py), © contributeurs OpenStreetMap, ODbL 1.0. Les profils viennent du LiDAR HD IGN, Licence Ouverte 2.0. Le [relevé](../../tools/paris_gares90_survey.py) projette les retours des dalles COPC Lambert 93 sur des bandes de 2 m par 1 m. Les altitudes sont en IGN69 moins 26,90 m. Le tableau indique le 15ᵉ centile, en mètres, de tous les échos. Cette valeur peut tomber sur une branche, un toit ou la rue en contrebas.

| Site et voie OSM | Échos du relevé | Intervention |
|---|---|---|
| Haendel 1006515380 | À 30 m, 20,70 sur l’axe et 16,20 à trois mètres sur le côté | Palier haut en pente, rupture de niveau sur 7 cm de largeur, muret, main courante et barreaux. Raccords aux extrémités. Le jeu garde les arbres et les lampadaires. |
| Léon-Schwartzenberg 76928257 | Sur l’axe, 17,30 à 4 m puis 16,96 à 18 m. À quatre mètres sur le côté, on atteint localement 10,31 | Sol de la promenade, plinthe en pente et mur haut. La cour en contrebas reste dans l’état précédent. |
| Saint-Vincent-de-Paul 52245762 et 41814911 | Fénelon 20,00 à 12 m. Bossuet 20,20 à 10 m | Caniveaux et murs latéraux au pied du parvis. Conservation des escaliers et du portique existants. |
| Avenue de Verdun 64609509 | 15,49 à 6 m sur l’axe | Suppression de la bosse entre les lampadaires et le retour de façade. |
| Gustave-Goublier 111652418 | Toit vers 28,69 à 6 m | Porche en plein cintre sous l’immeuble conservé. Deux files de colonnes et bordures. |
| Industrie 111755371 et 20169035 | Couverture haute à l’ouest et seconde bande de toiture à 28,27 à la station −24 | Deux tronçons sous construction reliés par une cour. Les élévations sous les toits sont interprétées. |
| Dubail 634882907 et 316303363 | Toit côté faubourg à 28,63 et côté Magenta à 32,74 | Un passage court à l’ouest et deux voûtes biaises côté boulevard. Les façades extérieures et le fond de la cour sont sur des plans différents. |

Le [calque](../../tools/paris_gares90.py) vérifie les empreintes des quatre blocs de bâti avant toute coupe. Les blocs 14233 et 14278 reprennent la géométrie déjà retouchée. Les hauteurs libres, dimensions des baies, colonnes, claveaux, éclairages décoratifs et couronnements sont des choix de restitution. Aucun écho du dessus ne suffit à fixer la hauteur d’une voûte. Sur ces voies, aucune nouvelle circulation de piétons ou de voitures n’est créée.

### Repérage photographique

- [Colonnes et arcades rue Gustave Goublier](https://parismamanetmoi.com/2015/02/08/colonnes-et-arcades-rue-gustave-goublier/), 14 Minutes de Paris, 8 février 2015. La vue sous le porche guide les files de colonnes et l’arrondi de la baie.
- [Passage Dubail](https://commons.wikimedia.org/wiki/Category:Passage_Dubail_(Paris)) et [passage de l’Industrie](https://commons.wikimedia.org/wiki/Category:Passage_de_l%27Industrie_(Paris)), dossiers photographiques de Wikimedia Commons. [Vue des arcades de Dubail](https://www.pinterest.com/pin/60587557458895356/) depuis le boulevard. La date de prise de vue de cette reproduction est inconnue.
- [Rue Haendel](https://soundlandscapes.wordpress.com/category/paris-streets/rue-georg-frederich-haendel/), Soundlandscapes, et [vue de juin 2021](https://fr.wikipedia.org/wiki/Rue_Georg-Friedrich-Haendel). La structure du garde-corps est interprétée. [Rue Léon-Schwartzenberg](https://commons.wikimedia.org/wiki/Category:Rue_L%C3%A9on-Schwartzenberg_(Paris)), dossier de repérage.

Références consultées le 26 décembre 2026. Aucune photo ni texture issue de ces sites n’est distribuée. Les images conservent leurs licences respectives.

## Contrôles et suite

Le [test](../../tests/gares90.cpp) vérifie 180 balayages dans les deux sens et 71 appuis. Il touche également les piédroits, les voûtes, la branche basse et le soutènement séparant les deux sols. À Haendel la marge testée de chaque côté de l’axe passe de 55 cm à 22 cm à 2,52 m de hauteur sous la branche. Les balayages restent des contrôles statiques.

Sur les 112 stations, 47 sortent du relevé. Les 65 restantes se répartissent en 20 signaux de relief seul et 45 contacts, dont 29 avec le bâti, 10 avec des arbres et 6 avec des détails. Pour 21 contacts la sonde trouve une corde libre décalée de 1,50 m au plus. [Le registre](bilan.csv) indique le bloc et le décalage pour chaque station.

**Prochaine reconnaissance** · Place Raoul-Follereau, six contacts de bâti, deux d’arbres et un écart de niveau. Les retours voisins dépassent 18 m contre 16 m le long du chemin. Il faut établir le profil de l’accès et celui du passage métallique avant une coupe. Poursuivre rue Francis-Jammes, rue Boy-Zelenski et passage du Prado. À Brady le seul contact de la sonde concerne un détail sur le boulevard, hors de la trajectoire validée du défi.

Pour reproduire les coupes, lancer depuis la racine avec les dépendances Python de la carte.

```sh
python3 tools/paris_gares90_survey.py .work/paris100/lidar .work/gares90/sections.csv
python3 tools/paris_gares90.py --out .work/gares90/gares.ikh
```
