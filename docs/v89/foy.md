# Bonne-Nouvelle et passage Sainte-Foy

Depuis le boulevard de Bonne-Nouvelle, monter en gardant le lampadaire du palier sur la droite et suivre la rue piétonne. Rue de la Lune, tourner à gauche pour voir le portique de Notre-Dame-de-Bonne-Nouvelle. Le clocher se lit depuis le flanc ouest, en regardant vers la rue Beauregard.

Pour traverser **Sainte-Foy**, partir du 263 rue Saint-Denis, viser la petite plaque bleue et traverser trois cours. Au bout de la partie droite, monter les treize marches puis obliquer vers la droite. La grille du 14 rue Sainte-Foy ne laisse que 80 cm. Centrer la machine et franchir le seuil doucement. Le passage est représenté en position ouverte. Les ateliers et l’église restent fermés.

## Géométrie

| Lieu | Relevé et interprétation |
| --- | --- |
| Passage Sainte-Foy | Axe [25765679](https://www.openstreetmap.org/way/25765679), deux portes, angle au point X 4492,35 et Z −1266,57. Largeur de 1,45 m sous les immeubles et de 2,24 m dans les trois cours. Largeur physique du [portillon](https://www.openstreetmap.org/node/12944267846) conservée. |
| Escalier intérieur | Les retours au sol s’étagent autour de 8,7 puis 11,1 m dans le repère du jeu. Treize contremarches de 18 cm sur un giron de 32 cm franchissent 2,34 m. La position des nez sous la couverture est interpolée entre les deux niveaux. |
| Boulevard | [Volée principale](https://www.openstreetmap.org/way/29991880) de quatorze marches, deux mains courantes, joues en pierre et palier haut. [Petite volée](https://www.openstreetmap.org/way/1097575941) décalée de près de 12 m, douze marches estimées. Reprise des pavés et bandes de rive sur 20,35 m de la [rue piétonne](https://www.openstreetmap.org/way/29991865). |
| [Église](https://www.openstreetmap.org/way/55178129) | Recul du porche, deux colonnes dégagées entre les retours du mur, grilles latérales et porte rouge. Six marches estimées entre 18,54 et 19,44 m. Sept baies cintrées sur la face ouest. Abat-son et lanternon reconstruits autour du sommet du nuage de points à 46,6 m locaux. La nef conserve sa toiture. |

La position des trois ouvertures de toiture suit les interruptions du bâti haut et les retours bas du LiDAR. Les centres des cours se trouvent à environ 18,3, 35,1 et 52,3 m du point OSM sur la façade Saint-Denis. Le coude haut est resté couvert dans le modèle. La largeur des cours, le mobilier, l’éclairage, les proportions des fenêtres et le dessin des menuiseries sont des interprétations. La rue vers le Caire, les galeries des Variétés et Montmartre restent hors du calque. Les cinq marcheurs de la voie 29991865 sont décalés de 10 m vers le sud sur le même tracé et leurs appuis suivent le nouveau profil de la chaussée. Le trafic motorisé est inchangé.

## Contrôles fonctionnels sur CPU

La [sonde de voirie](../v88/sonde.cpp) balaye une corde de 2 m dans les deux sens à 1,80 m au-dessus du terrain. Relecture des voies selon le pas du [relevé initial](../v88/releve.py), avec les deux escaliers ajoutés séparément.

| Voie | Stations | Contacts avant | Contacts après |
| --- | ---: | ---: | ---: |
| 25765679 | 33 | 19 | 0 |
| 29991865 et 55180545 | 19 | 0 | 0 |
| 19520997 | 18 | 0 | 0 |
| 29991880 et 1097575941 | 4 | 0 | 0 |

Les 21 lignes de Sainte-Foy du [CSV initial](../v88/alertes.csv) constituent un sous-ensemble des 33 stations du passage. Les écarts de relief restent attendus dans l’escalier. À deux mètres du centre, les sondes latérales sortent des murs de la venelle.

Le [test foy89](../../tests/foy89.cpp) effectue 144 balayages avec la coque du jeu, dans les deux sens et à trois hauteurs. Il vérifie 135 appuis sur les 45 marches, les parois, les côtés de la grille et la porte fermée de l’église. La [découpe du terrain](../../tools/paris_guichets_sol.py) vérifie les arêtes exposées et l’aire de chaque dalle après conversion en flottants. Les trois dalles conservent leurs contours. Le contrôle des 10 307 triangles ajoutés hors remplacements ne détecte ni triangle dégénéré ni doublon exact.

Comparaison avant et après sous Embree, sans les textures des façades ni les acteurs. Quelques cadrages reproductibles dans le repère X, Y, Z du jeu suivent. Ces vues ne donnent aucune mesure de débit de la Radeon.

| Vue | Œil | Cible | Champ horizontal |
| --- | --- | --- | ---: |
| Rue Saint-Denis | 4559, 9.8, −1237.3 | 4553.4, 9.8, −1239.8 | 75° |
| Rue Sainte-Foy | 4483, 12.6, −1279.9 | 4485.9, 12.5, −1275.96 | 76° |
| Treize marches | 4503.05, 10.1, −1261.86 | 4497, 11.6, −1264.5 | 95° |
| Parvis | 4418, 21, −1408 | 4416, 25, −1394 | 92° |
| Toiture et clocher | 4405, 66, −1383 | 4402, 40, −1354 | 66° |

## Reconstruction

[Découpe et sol](../../tools/paris_foy89.py) et [architecture](../../tools/paris_foy89_detail.py) utilisent les coordonnées réduites intégrées aux scripts. Le générateur part des 53 564 blocs après Vivienne. Les dalles 1330 et 1394 héritent de Montorgueil. Il reprend aussi la dalle 1459 et les bâtiments 14185, 14212 et 15537. Le [script d’assemblage](../../tools/paris_quartiers89.py) réindexe les 14 ajouts après Brady et le Palais-Royal avant d’installer `saintefoy.ikh`.

```sh
mkdir -p .work/foy89
python3 -B tools/paris_foy89.py --out .work/foy89/foy89.ikh
```

## Sources et limites

- © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, extrait local. IGN LiDAR HD, Licence Ouverte 2.0, dalle `LHD_FXX_0652_6864_PTS_LAMB93_IGN69`. Transformation des mètres Lambert-93 en X = Est − 647900, Z = 6862100 − Nord et Y = altitude IGN69 − 26,90.
- [Paris la douce, août 2017](https://www.parisladouce.com/2017/08/paris-passage-sainte-foy-vestige.html) pour les ateliers, les plantes, les cours et l’escalier. [Paris Promeneurs](https://paris-promeneurs.com/le-passage-sainte-foy/) pour les deux adresses. [Passage Sainte-Foy](https://fr.wikipedia.org/wiki/Passage_Sainte-Foy) et [Wikimedia Commons](https://commons.wikimedia.org/wiki/Category:Passage_Sainte-Foy_(Paris)) pour le nombre de marches et la largeur publiée.
- [Notice et photographies Monumentum, PA00086016](https://monumentum.fr/monument-historique/pa00086016/paris-2e-arrondissement-eglise-notre-dame-de-bonne-nouvelle) et [Visites guidées](https://visites-guidees.net/notre-dame-de-bonne-nouvelle-paris/) pour le porche. Les photographies de face montrent deux fûts libres. Les extrémités du portique sont intégrées aux murs.
- [Street Heart, octobre 2018](https://www.street-heart.com/PM-P02-0340%20Zag%20et%20Sia%20Paris.htm) et [Ville de Paris, bilan du budget participatif, p. 24](https://cdn.paris.fr/paris/2025/08/26/cadre-de-vie_5-8-1-nXUD.pdf#page=3) pour les escaliers. La Ville indique le retrait de l’anamorphose. Les marches du modèle sont en pierre nue.

Les photographies servent au contrôle visuel. Aucune photographie ni texture tierce n’est incorporée au calque.
