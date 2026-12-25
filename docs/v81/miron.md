# Rue François-Miron, nos 11, 13 et 68

## Ce qui a changé

Le [calque Miron](../../tools/paris_miron.py) distingue les deux pignons du Faucheur et du Mouton à l’angle de la rue Cloche-Perce. Au 68, le relief des vantaux et du balcon, les lucarnes, la rotonde, le portique à colonnes et la galerie de la cour de Beauvais remplacent le volume côté rue et habillent les retours conservés. Depuis le ciel, on peut descendre au centre de la cour puis suivre le vestibule jusqu’au revers de la porte fermée. Il n’y a pas de traversée depuis la chaussée.

Les [maisons](../../tools/paris_miron_bois.py), la [façade de Beauvais](../../tools/paris_miron_beauvais.py) et sa [cour](../../tools/paris_miron_cour.py) sont dessinées en géométrie. Les ouvertures, les enseignes et les sculptures sont des interprétations visuelles. Les photos et les nuages de points ne sont pas inclus dans le jeu. La rue garde ses niveaux, son mobilier, ses sources lumineuses et sa circulation. Châlon-Luxembourg, Saint-Gervais et les autres sites voisins ne font pas partie de cette intervention.

## Repères et sources

Les [deux maisons](https://www.paris.fr/pages/sur-les-traces-du-paris-medieval-3584/) correspondent aux objets OpenStreetMap [1123456865](https://www.openstreetmap.org/way/1123456865) et [1123456866](https://www.openstreetmap.org/way/1123456866). L’[hôtel de Beauvais](https://paris.cour-administrative-appel.fr/qui-sommes-nous/histoire-et-patrimoine/histoire-de-l-hotel-de-beauvais) correspond au [130742087](https://www.openstreetmap.org/way/130742087). Les limites mitoyennes suivent les arêtes déjà présentes dans la carte pour éviter une fissure entre bâtiments. Les coordonnées de jeu prennent X = E − 647 900, Z = 6 862 100 − N, Y = altitude IGN69 − 26,90 m.

| Emplacement | Images examinées | Détails interprétés |
| --- | --- | --- |
| 11 et 13 | [Juillet 2026](https://commons.wikimedia.org/wiki/File:Maisons_du_Moyen_%C3%82ge_(Paris)-2026-07-msu--4137.jpg), [ensemble](https://commons.wikimedia.org/wiki/File:Maisons_du_Moyen_%C3%82ge_Paris_Aug_2026_01.jpg), [plaque](https://commons.wikimedia.org/wiki/File:Maisons_du_Moyen_%C3%82ge_Paris_Aug_2026_02.jpg) et [angle](https://commons.wikimedia.org/wiki/File:Maisons_du_Moyen_%C3%82ge_Paris_Aug_2026_03.jpg) d’août 2026 | Poteaux rapprochés, croix et écharpes, fenêtres à petits bois, lanterne en applique, [Vinosféra](https://vinosfera.fr/pages/contact) et [Maison Faust](https://maisonfaust.fr/contact/) |
| Cloche-Perce | [Panoramax OSM France, 18 mars 2025](https://panoramax.openstreetmap.fr/api/pictures/846d702e-2b98-4fb4-a2a3-7c08ebf8a795/sd.jpg) | Débouché entre le 13 et le 15. L’échafaudage provisoire n’est plus présent sur les vues de 2026. |
| 68 | [Façade](https://commons.wikimedia.org/wiki/File:Cour_Administrative_Appel_-_Paris_IV_(FR75)_-_2024-03-09_-_5.jpg), [accès](https://commons.wikimedia.org/wiki/File:Cour_Administrative_Appel_-_Paris_IV_(FR75)_-_2024-03-09_-_1.jpg), [menuiserie](https://commons.wikimedia.org/wiki/File:Cour_Administrative_Appel_-_Paris_IV_(FR75)_-_2024-03-09_-_2.jpg), [balcon](https://commons.wikimedia.org/wiki/File:Cour_Administrative_Appel_-_Paris_IV_(FR75)_-_2024-03-09_-_3.jpg) et [médaillons](https://commons.wikimedia.org/wiki/File:Cour_Administrative_Appel_-_Paris_IV_(FR75)_-_2024-03-09_-_4.jpg) du 9 mars 2024 | Sept travées, bossages, porte à deux vantaux, mascarons, balustres et drapeaux |
| Cour | [Ensemble](https://commons.wikimedia.org/wiki/File:H%C3%B4tel_de_Beauvais_cour_int%C3%A9rieure.jpg), [fond de cour](https://commons.wikimedia.org/wiki/File:Paris-Beauvais-Innenhof1.JPG) et [rotonde](https://commons.wikimedia.org/wiki/File:Paris-Beauvais-Innenhof2.JPG) | Vues plus anciennes pour les baies, les colonnes, les garde-corps et la couverture de la chapelle |

Le [relevé LiDAR HD IGN](https://geoservices.ign.fr/lidarhd) utilise la dalle `LHD_FXX_0652_6862_PTS_LAMB93_IGN69.copc.laz`. L’[extraction](../../tools/paris_miron_survey.py) fixe 19 fenêtres de mesure. Le [résultat](../../tools/paris_miron.json) donne l’empreinte SHA-256, l’effectif et le niveau de chaque fenêtre. Les 2 304 échantillons comprennent 1 057 retours de sol, 1 059 de bâti et 188 non classés.

| Coupe | Niveau Y en mètres |
| --- | --- |
| Seuil des maisons, faîtages du 11 et du 13 | 9,37 / 28,81 / 25,392 |
| Seuil, corniche et faîtage du 68 | 8,42 / 28,566 / 33,98 |
| Portique, cœur et fond de cour | 9,15 / 9,23 / 9,45 |

Le seuil du 68 suit le trottoir existant à environ 8,62 m. Le débord bas du toit du 13 est estimé 47 cm sous la section mesurée en retrait. La pente, le profil des balcons et les détails des étages ne sont pas des cotes d’architecte.

Sur le côté est de la cour, une interruption de plus de 3 m apparaissait entre deux volumes. La coupe locale U 18–21, V 25–27,7 livre 188 retours de classe 1 dans un plan étroit, avec un 95e centile à 22,63 m. Le [rapport archéologique sur l’hôtel](https://www.researchgate.net/publication/358857044_Vestiges_medievaux_et_moderne_decouverts_sur_le_site_de_l_%27hotel_de_Beauvais_a_Paris_4e_arrondissement_Revue_Archeologique_d%27Ile-de-France_ISSN_2101-3608_Paris_193-254) documente le mur renard. Le modèle relie les deux bâtiments par une paroi mince. La classe 1 seule ne permet pas de reconnaître le matériau de ce mur.

## Remplacements et contrôles

Le générateur refuse de reprendre du bâti ou un accessoire déjà affecté par un calque antérieur. Il confronte également les deux emprises aux triangles des blocs ajoutés par ces calques. Chaque ligne de `CUTS` identifie les indices d’origine, la taille du bloc, la couche et le préfixe SHA-256 des triangles retirés. Les bornes ci-dessous commencent à zéro et sont incluses.

| Blocs de départ | Triangles remplacés | Nombre |
| --- | --- | --- |
| 17362 | 433–446 et 3211–3352, corps des maisons | 156 |
| 17392 | 377–408 et 3058–3208, logis principal de Beauvais | 183 |
| 7409, 7472 | 197–208 et 204–215, souches génériques | 24 |
| 9814, 11976 | 10–11 sur chacun, store du 11 | 4 |
| 21218, 24804, 28389, 31974 | Deux balcons filants et leurs garde-corps sur les maisons | 16 |
| 33820, 35310, 36800, 38288 | Deux balcons filants du 68, quatre emplacements réutilisés | 16 |

Au total, 399 triangles génériques sont retirés dans 14 blocs. Sur la dalle 2167 lue après les aménagements du Marais, neuf triangles de sol ordinaire sont redécoupés en 151 triangles pour la seule cour. Le contour et les autres triangles de la dalle sont conservés. Le calque comporte 30 enregistrements, dont 15 ajouts. La base du fichier est recalculée après Sens, ce qui change son empreinte par rapport à une maquette chargée directement après Marais nord.

La commande de mesure nécessite la dalle IGN et laspy avec prise en charge COPC. Le JSON fourni suffit ensuite à la construction du calque avec NumPy et Shapely.

```sh
python3 tools/paris_miron_survey.py /chemin/vers/les/dalles-ign --out /tmp/miron.json
cmp /tmp/miron.json tools/paris_miron.json
python3 tools/paris_miron.py --source assets/paris --out /tmp/miron.ikh
```

Le [test CPU](../../tests/miron.cpp) vérifie la collision de la coque dans les deux sens et les hauteurs sur l’archive effectivement chargée. Les 248 vérifications comprennent les pignons, l’ancienne emprise des balcons, la rue Cloche-Perce, le mur renard, la cour, les colonnes, le passage et les vantaux. Le trajet sur l’axe de François-Miron suit dix tronçons à Y 12,5, 14,4 et 17,3 m. L’essai du vestibule va de X 5 019,95 et Z 220,97 à X 5 023,36 et Z 200,40. Les contrôles fonctionnels CPU ne mesurent pas la vitesse de rendu.
