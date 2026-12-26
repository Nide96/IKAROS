# Escaliers du port du Louvre et garde-corps des Tuileries

## Vol rasant

- **Entre le pont Royal et le Carrousel**. Depuis le quai François-Mitterrand, s’aligner sur le palier côté Seine puis descendre en direction du Carrousel. L’accès se prolonge sur le port, à environ 2,39 m au-dessus du zéro de la carte. Les 35 marches restituent une dénivellation de 5,69 m. Le nombre de marches est estimé. La volée conserve son parapet de pierre côté Seine, sans main courante.
- **À l’ouest du pont des Arts**. Depuis le Louvre, prendre l’une des deux volées du palier central. À gauche en regardant le fleuve, les 27 marches mènent au pont des Arts. À droite, les 29 marches mènent au Carrousel. Les garde-corps à croisillons s’interrompent devant le palier et une main courante descend le long des marches. Sol haut à 6,81 m, sol bas à 2,24 m.
- **Rampe du port**. Entre les deux escaliers, le passage le long de la Seine reste libre parallèlement à la montée. Les couronnements en pierre suivent séparément les deux murs de soutènement sur 25,90 m et 29,95 m.
- **Quai Aimé-Césaire**. Suivre la chaussée qui descend entre les deux trottoirs du quai. Les montants, la lisse supérieure et le soubassement de la rive sud suivent la lèvre de la trémie sur 93 m. Les barreaux apparaissent à proximité. Le tunnel couvert reste à traiter.

## Mesures et interprétations

Les [altitudes de terrain des quais](../v90/quais.md) sont complétées par des coupes du LiDAR HD IGN. Dalles Lambert-93 0650_6863 et 0651_6863, Licence Ouverte 2.0. Coordonnées locales en mètres, X = E − 647 900, Z = 6 862 100 − N et Y = IGN69 − 26,90. Le tableau indique le premier quartile des échos dans un rayon de 32 cm de l’axe, toutes classes confondues entre −0,5 et 12 m. Les points sous les branches et les retours du bord des murs sont interprétés avec les profils latéraux.

| Emplacement | Origine et sens de la coupe | Distances depuis l’origine | Altitudes IGN, à 10 cm près |
|---|---|---|---|
| Carrousel | 3072,044 et −357,692 vers l’est | 0, 2, 4, 6, 8, 10 et 12 m | 8,1 · 6,9 · 5,6 · 5,2 · 4,5 · 3,7 · 2,2 m |
| Pont des Arts, ouest | 3470,919 et −231,032 vers l’ouest | 0, 2, 4, 6, 8, 10 et 12 m | 6,9 · 6,7 · 5,7 · 4,7 · 3,8 · 2,9 · 2,3 m |
| Pont des Arts, est | Même origine vers l’est | 0, 2, 4, 6, 8, 10 et 12 m | 6,9 · 6,6 · 5,5 · 4,5 · 3,5 · 2,6 · 5,9 m |

Le dernier profil est mêlé à des retours de végétation. À 12 m côté est, deux points seulement sur sept se trouvent au sol, à 2,38 m et 2,39 m. En décalant la sonde de 50 cm vers la Seine, le premier quartile revient à 2,31 m.

Sur la rampe, la crête du parapet supérieur atteint environ 7 m pour un trottoir vers 6,2 m. Côté Seine, le couronnement suit la descente. À la trémie, des retours se situent à environ un mètre au-dessus du trottoir. La largeur des marches, l’espacement des barreaux, les teintes et la section des pierres sont interprétés. La géométrie des marches est intégrée aux triangles de terrain, avec des contremarches à fruit de 26 mm. Le [générateur](../../tools/paris_louvre94.py) vérifie que les emprises et les triangles touchant la Seine restent identiques octet pour octet.

Près du Carrousel, le houppier du modèle 6 du bloc 41468 traversait les premiers mètres de la descente à 1,80 m au-dessus des marches. Sur le premier mètre de volée, les retours de végétation sont au-dessus de 13 m dans une bande de 1,48 m autour de l’axe. Une rotation de 15° de cet arbre asymétrique dégage le passage, sans modifier sa taille, sa position, son modèle ou sa teinte. Cet angle est un ajustement de la simulation.

## Les 64 signaux

La [sonde](../v88/sonde.cpp) balaie 48 826 stations, dont 474 incomplètes. Sur la base v93 avec ce seul calque, le relevé reste identique au [CSV précédent](../v93/alertes.csv). Les 64 signaux de ce secteur se décomposent ainsi.

| Localisation | Stations | Explication |
|---|---:|---|
| Quai Aimé-Césaire | 31 | La mesure décalée de 2 m franchit le garde-corps et atteint la trémie. |
| Rampe du port | 12 | Deux sols à des niveaux différents de part et d’autre du soutènement. |
| Pente de la berge | 19 | La sonde latérale descend vers la Seine. |
| Pont Royal et arbre du port | 2 | L’axe touche une naissance d’arche et un tronc. Vol décalé côté Seine, comme dans le [contrôle v91](../v91/port.md). |

Le détail des abscisses et des écarts est conservé dans la [fiche des berges](../v92/berges.md). Les [tests CPU](../../tests/louvre94.cpp) ajoutent 286 contrôles du sol, 1 722 balayages dans les deux sens et 19 contacts attendus. Les trois volées sont vérifiées dans l’axe et à 31 cm de part et d’autre, à 42 cm, 1,20 m et 1,80 m au-dessus des marches. Les tests port91, quais90, berges92, ponts et guichets passent sur la variante isolée. Les dix cadrages géométriques avant et après n’incluent ni les arbres ni les textures du jeu. Ils ne mesurent pas la fluidité du rendu.

## Sources et reproduction

- © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0, extrait local. Escaliers [444342130](https://www.openstreetmap.org/way/444342130), [54201558](https://www.openstreetmap.org/way/54201558) et [444342118](https://www.openstreetmap.org/way/444342118). Murs 590769126 à 590769129, 629480828, 629480829 et 751327844.
- [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), [inventaire des arbres de la Ville de Paris](https://opendata.paris.fr/explore/assets/les-arbres/), ODbL 1.0 pour l’inventaire.
- [Vue du pont des Arts et de son garde-corps à croisillons](https://commons.wikimedia.org/wiki/File:Paris-Louvre-112-Pont_des_Arts-Palais_du_Louvre-2017-gje.jpg), 2017, pour le vocabulaire des ferronneries. L’image ne documente pas le détail exact des trois volées. Aucune photo incorporée.

```sh
py=python3
export PYTHONPATH="tools${PYTHONPATH:+:$PYTHONPATH}"
mkdir -p .work/louvre94
"$py" tools/paris_louvre94.py --out .work/louvre94/louvre94.ikh
```

Le calque intermédiaire part de 54 088 blocs après vincentbis. Il remplace trois tuiles de rive, 1895 et 1896 après berges et 1963 après portlouvre, et un groupe d’arbres, 41468. Les huit blocs ajoutés sont à réindexer à l’assemblage sous le nom louvrebis.ikh. Deux générations identiques ont produit 501 260 octets.
