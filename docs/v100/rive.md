# 5ᵉ · Les quais bas et deux rues étroites

[Relevé initial](../v99/registre.csv) · [Générateur](../../tools/paris_rive100.py) · [Travaux précédents](../v98/README.md)

Sur le calque isolé du 5ᵉ, les 16 909 stations de référence passent de 160 à 30 signalements, dont 22 à 3 contacts. Deux sondages incomplets restent exclus. Aucune nouvelle alerte. Les 130 alertes levées concernent des positions de mesure. Une même intervention peut en résoudre plusieurs.

| Secteur | Avant | Après | Reprise |
|---|---:|---:|---|
| Port de Montebello | 37 | 15 | Dégagement du chemin piéton au pied de la culée du pont au Double. Les fers, le tablier, la maçonnerie haute et la ligne d'eau sont conservés. |
| Port de la Tournelle | 50 | 5 | Profil adouci sous le pont et sur quatre tronçons de rive. |
| Port Saint-Bernard | 27 | 0 | Six tronçons de promenade raccordés au terrain de part et d'autre. |
| Chat-qui-Pêche et Bouvart | 16 | 0 | Sol pavé et retrait partiel de la façade qui empiétait sur chaque axe, de 83 cm et 52 cm au maximum. Le mur de fond de l'impasse est conservé. |
| Jardin des Plantes | 15 | 0 | Reprise de l'allée Marcellin-Boule et d'un segment de Chevreul. Suppression d'un seul arbre, implantation X 4777,5 et Z 1525,5, dont le houppier interceptait le gabarit. |
| Jean-de-Beauvais et Poissy | 6 | 1 | Réduction du dévers sur les tronçons les plus marqués. |
| Port-Royal et autres pentes | 9 | 9 | Maintien des deux étages du boulevard et des profils de pente non confirmés comme défauts visuels. |

Les trois contacts restants viennent de la sonde au sol sous le boulevard de Port-Royal. Le [test du 5ᵉ](../../tests/cinq98.cpp) traite séparément le tablier et les rues basses. À Montebello les quinze alertes restantes portent sur l'écart de niveau en travers du quai. Les quatre raccords en pente des accès de la Tournelle et un point en rive sont à revoir avant toute reprise supplémentaire.

## Contrôle en vol rasant

Suivre l'axe du quai à Montebello depuis (4268,55 / 3,91 / 512,54) jusqu'à (4293,45 / 3,99 / 529,21). La trajectoire reste sur le port, sans détour sur la Seine. En direction de la Tournelle, passer sous le pont à Y = 4,12 m. Dans l'impasse Bouvart, faire demi-tour avant la façade du fond.

Le balayage statique sur CPU reprend les deux sens à trois hauteurs, centre et décalage vertical de 35 cm. La ligne centrale passe pour ces deux quais, le Chat-qui-Pêche, Bouvart et Marcellin-Boule. Ce contrôle ne mesure ni les performances du GPU ni le comportement des passants.

Les 22 blocs repris et le nouveau bloc d'habillage partent des 54 302 blocs parisiens de la version précédente. La comparaison binaire des 4 728 triangles touchant le lit de la Seine sur les dalles reprises confirme leur conservation. Les 192 sommets communs contrôlés entre dalles reprofilées gardent des altitudes identiques des deux côtés.

## Sources et limites

Tracés © contributeurs OpenStreetMap, ODbL 1.0, et géométrie locale de Paris, issue notamment des levés IGN LiDAR HD sous Licence Ouverte 2.0. Les profils empruntent les altitudes du jeu et les [relevés du 5ᵉ](../v97/README.md). Les retraits de façade, les matériaux et la sous-face de la culée sont des interprétations de jeu. Aucun nouveau relevé photographique ou topographique.

Les voies OpenStreetMap 28896178, 79088060, 79088061 et 23602889 servent de références pour les trois ports. Les ruelles correspondent aux voies 4221386 et 22817521. Les deux allées reprennent 28879395 et 28879256.
