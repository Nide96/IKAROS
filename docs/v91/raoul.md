# Place Raoul-Follereau et promenade haute du quai de Valmy

Depuis le bassin, viser le grand porche au fond à gauche des douze arcades. Il débouche sur la rue Monseigneur-Rodhain. En tournant à droite puis en passant sous la seconde voûte, on rejoint le quai. Dans l'autre sens, les sept marches mènent à la promenade haute. Deux autres accès descendent vers le canal près du petit bâtiment du parking. La passerelle métallique aboutit à une entrée privée fermée.

## Relevés

Les tracés et les décomptes de marches proviennent de l'extrait commun à [la sonde des rues](../v88/releve.py), © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Les hauteurs proviennent du [LiDAR HD de l'IGN](https://geoservices.ign.fr/lidarhd), dalle 0653_6865, Licence Ouverte 2.0. Le [relevé](../../tools/paris_raoul91_survey.py) extrait le 12ᵉ et le 88ᵉ centiles des échos dans des carrés d'un mètre. Les altitudes sont en IGN69 moins 26,90 m. Le tableau donne le centile bas, qui peut tomber sur le toit ou traverser un caillebotis.

| Site et identifiants OSM | Repères mesurés | Restitution |
|---|---|---|
| [Porche nord](https://www.openstreetmap.org/way/1091942502), immeuble 63203024 | Seuil à 16,33 m, toit bas à 20,74 m puis toiture à 34,40 m, autre seuil à 16,28 m | Traversée sous immeuble. Largeur de baie choisie de 3,42 m et sols raccordés aux deux seuils. |
| [Monseigneur-Rodhain](https://www.openstreetmap.org/way/100053139), immeuble surélevé 63199417 | Toiture à 34,59 m à la station 3 | Baie de 4,90 m sous l'aile surélevée. La coupe suit les deux façades obliques. |
| [Passerelle](https://www.openstreetmap.org/way/733091195), accès privé 820423532 | À la station 3, les deux centiles valent 14,36 et 16,32 m | 21 lames métalliques et deux mains courantes au-dessus d'un sol en léger retrait. Le vestibule sous arcade reste fermé à son extrémité. Le sous-sol est omis. |
| Allée 624842123 et parking 575220161 | À 28 m, chemin à 16,24 m et toit à 19,34 m trois mètres à droite | Recalage du volume sur le côté de l'allée, porte, grilles de ventilation et couronnement. |
| Marches 1372703651, 1372703652, 1372703649, 733091200 | Accès nord à 15,90, 15,42 et 14,88 m. Accès sud à 15,53, 15,19 et 14,80 m | Deux volées de trois marches par accès, paliers, joues et mains courantes. |
| Quai 575220163 et escalier 575220164 | Au départ, 16,25 m sur la promenade et 15,01 m trois mètres à droite | Deux sols séparés par un soutènement et un garde-corps. Sept marches au nord. |
| Place 624842125 et 575244102, jardins 575245059 à 575245063 et 575245066 à 575245067, fontaine 575239099 | Le centre du bassin donne 15,84 m. Le profil de dalle longe les arcades vers 16,30 m. | Douze arcades fermées, pavement à bandes transversales, sept jardins avec clôture basse et bassin circulaire. Le plan d'eau est statique. |

Les deux porches traversants portent chacun l'attribut OSM `tunnel=building_passage`. Le nombre de travées de la façade, la forme des voûtes, la serrurerie, les dimensions intérieures, le relief des jardins et les matériaux sont des interprétations. La circulation des véhicules, les arbres et les ouvrages hydrauliques du canal restent inchangés.

Le rythme des arcades et des bandes au sol s'appuie sur la [vue publiée le 2 juin 2016](https://www.pcfparis10.fr/article/journal-paris-10/place-raoul-follereau-non-privatisation-des-arcades) par le Journal à Paris 10. Les panneaux visibles sur cette vue étaient provisoires. La [vue de Valentine Lair pour Paris Mômes](https://dansmonquartier.parismomes.fr/lieux/place-raoul-follereau-jzzlvd) aide à situer le bassin et les clôtures. Les [vues des jardins et des marches](https://www.tripadvisor.com/Attraction_Review-g187147-d14135567-Reviews-Statue_de_Raoul_Follereau-Paris_Ile_de_France.html) montrent l'écart de niveau côté canal. Dates de prise de vue inconnues. Consultation le 26 décembre 2026. Aucune photographie distribuée.

## Contrôles sur CPU

Sur les stations de la place, les alertes passent de neuf à trois. Restent les deux contacts avec des arbres et l'écart transversal au bord de la passerelle. Le contrôle de terrain mesure le support en retrait sous les lames. Les cinq appuis sur le métal sont testés séparément. Sur le tronçon 575220163 du quai, les quatre alertes disparaissent. Rue Monseigneur-Rodhain, le contact à l'entrée du porche disparaît, les deux alertes de relief latéral près de la rampe de stationnement restent présentes.

Le [test](../../tests/raoul91.cpp) effectue 180 balayages de coque dans les deux sens, 38 contrôles d'appui dont les 19 marches, et 30 vérifications d'obstacles. Ces segments sont contrôlés de façon indépendante. Les vols continus et les performances matérielles ne sont pas mesurés par ce test.

Le [générateur](../../tools/paris_raoul91.py) vérifie les empreintes des trois blocs de bâti 13548, 14375 et 14376, reprend deux dalles de terrain et ajoute 17 blocs. Le fichier intermédiaire utilise la base de 53 806 blocs, avant assemblage avec les autres secteurs.

```sh
py=python3
export PYTHONPATH="tools${PYTHONPATH:+:$PYTHONPATH}"
mkdir -p .work/raoul91
"$py" tools/paris_raoul91_survey.py .work/paris100/lidar .work/raoul91/profile.csv
"$py" tools/paris_raoul91.py --out .work/raoul91/raoul91.ikh
```
