# Paris à hauteur de drone · 26 décembre 2026

[Registre des positions](registre.csv) · [Générateur de la carte](atlas.py) · [Comparaison des vues](comparer.py)

## Lire la carte

Les retouches bleues localisent les triangles ajoutés ou remplacés dans les calques successifs, sur une grille de 12 m. Elles incluent des interventions antérieures aux relevés et peuvent se superposer. Les extensions et les toits restent disponibles séparément dans la carte interactive. Le GeoJSON contient le périmètre, la limite de vol, les 55 départs, les interventions locales et les stations signalées. Les emprises décrivent des travaux réalisés, sans garantir une finition uniforme. Un secteur sans point peut être hors relevé.

Le [contrôle commun](controle.txt) reprend 107 066 stations, dont 478 incomplètes exclues. Les comparaisons portent sur les axes OSM, tous les trois mètres au plus, au même identifiant de voie et aux mêmes coordonnées arrondies au centimètre. Chaque arrondissement est comparé à sa première inspection, [centre et 10ᵉ](../v88/alertes.csv), [9ᵉ](../v95/alertes-9.csv), [5ᵉ](../v97/alertes-5.csv) ou [7ᵉ](avant.csv).

- **Vert** · 992 des 1 365 alertes initiales ne se reproduisent plus. Ce décompte concerne les stations, plusieurs pouvant relever du même aménagement.
- **Orange** · 274 écarts sans contact. Seuil de 30 cm dans le sens de la voie sur 2 m, ou 45 cm entre le centre et un point situé 2 m sur le côté.
- **Corail** · 111 contacts de la sonde à 1,80 m au-dessus du terrain nu. Un contact prime sur un écart de relief. Les 31 anciens axes de la Canopée et les voies superposées demandent de vérifier la hauteur ou le tracé réellement praticable.

Le [registre actuel](registre.csv) compte donc 385 signaux, dont 12 nouveaux. La carte permet de cliquer un point pour retrouver sa voie OSM et ses écarts. Les valeurs d'un point vert proviennent du relevé initial. Pour la suite, privilégier les raccords du port de Montebello, les culées du pont Alexandre III et le port de la Bourdonnais. Conserver les escaliers et les différences de niveau justifiées.

## Chantier du 7ᵉ

[Avant](avant.csv) · [Après](apres.csv) · [Comparaison détaillée](bilan.csv) · [Générateur](../../tools/paris_sept99.py) · [Test](../../tests/sept99.cpp)

Le calque 130, `sept.ikh`, suit `cinq.ikh`. Sur les 54 266 blocs précédents, 32 sont repris. Les 36 ajouts portent Paris à 54 302 blocs. Sur 25 440 stations du 7ᵉ, dont deux incomplètes, les alertes passent de 299 à 44 et les contacts de 66 à 17. Le bilan conserve 43 alertes antérieures et le nouveau contact au pont d’Iéna.

- **Iéna** · À partir du départ 01, distinguer la chaussée haute et le quai Jacques-Chirac sous la traversée. Sur 80,44 m, le niveau bas reçoit trottoir, bande cyclable, murs, poutres et éclairage. Le terrain sous le point OSM 1484355844 est à 3,753 m. La sonde suivant le pont à cette hauteur rencontre le mur. Le test vérifie l’appui sur le tablier à 9,31 m et les deux sens à 11,11 m au même endroit. Le contact reste dans le registre brut.
- **Beaupassage** · Trois porches successifs depuis la rue du Bac, une branche rue de Grenelle et un porche boulevard Raspail. Les trois parcours se rejoignent dans les cours. Les six vitrines sont fixes. Les matériaux, les hauteurs sous plafond et les enseignes sont interprétés. L’intérieur des commerces et le jardin restent à détailler.
- **Rives et trottoirs** · Reprise locale des profils sur les promenades Marie de Roumanie, Gisèle-Halimi et Marceline Loridan-Ivens, puis sur l’esplanade Habib-Bourguiba avec garde-corps. 29 arbres repositionnés, notamment rue Récamier et aux abords de Fontenoy, Vauban et Breteuil. Sept grilles rue Récamier. Les raccords de revêtement restent visibles par endroits. Le chantier conserve les monuments existants.

## Sources et hypothèses

- © les contributeurs d’[OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Relation 9521, axe 5211068 à Iéna. Beaupassage suit les voies 868175268, 868175266, 868175264, 632321332 et 868175259. Ouvertures ajustées au bâti du jeu sur les blocs 16875, 16899 et 14812.
- IGN, [LiDAR HD](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0, dalle LHD_FXX_0648_6863. Repère local de Paris en mètres, X = E − 647 900, Z = 6 862 100 − N (Lambert-93), Y = altitude IGN69 − 26,9. Médianes des points sol, classe 2, autour d’Iéna. Aval (209, −217), rayon 3 m, 451 points, 4,09 m. Amont (276, −287), rayon 3 m, 461 points, 4,29 m. Niveau haut (241, −251), rayon 6 m, 1 981 points, 9,34 m. Le profil sous couverture et les détails de construction restent estimés.
- [Plan et photographies de Beaupassage, dossier 2018](https://www.gioca.paris/wp-content/uploads/2020/05/FAA_BEAUPASSAGE_DP-FR.pdf#page=10), [Franklin Azzi](https://www.franklinazzi.fr/en/projects/beaupassage) et [Emerige](https://www.groupe-emerige.com/projets/beaupassage/). Références pour les accès. Aucune photographie incorporée. Pas de dalle LiDAR locale exploitable sur ces intérieurs.

## Vérification

Les [17 axes](axes.txt) sont testés dans les deux sens à trois hauteurs et trois décalages latéraux, avec le gabarit du drone. Les huit contrôles supplémentaires portent sur les sols et la traversée au droit du signal d’Iéna. 314 contrôles réussis, collisions statiques uniquement. Comparer les [profils initiaux](profils-avant.txt) aux [profils finaux](profils-apres.txt) obtenus avec [traverse.cpp](../v97/traverse.cpp). Chaque colonne représente 10 cm de décalage. Le point marque un trajet libre dans les deux sens, le dièse deux contacts.

Vulkan hors écran, AMD Radeon 780M Graphics, RADV PHOENIX, Wayland, Extrême 110 %, 2112 × 1320, TAA, MSAA 4. 32 paires de vues et 12 vues complémentaires. Les identifiants historiques beau-grenelle et beau-bac sont inversés dans la liste initiale. Les légendes corrigent les noms en conservant les coordonnées. La vue 16 tombe sur une façade. Les vues 41 et 42 montrent le portail de Grenelle depuis la rue et la cour. Aucun chronométrage.

Reconfiguration CMake, 25 caches de lumière reconstruits pour les trois cartes, 275 empreintes vérifiées, 179 tests CTest et 191 tests Python réussis. Le fichier du calque régénéré est identique octet pour octet. Version et défis inchangés.

## Refaire la carte depuis la racine

Utiliser l’environnement de préparation de Paris et l’extrait OSM des premiers relevés. Le dossier de travail doit contenir le fond préparé par [fond.py](../v92/fond.py). La sonde utilise la carte actuellement intégrée.

```sh
w=.work/sept99
mkdir -p "$w"
osm="$osm" python3 docs/v92/fond.py "$w"
PYTHONPATH=tools python3 docs/v92/empreintes.py "$w"
c++ -O2 -std=c++20 -DNDEBUG -Isrc docs/v92/departs.cpp -o "$w/departs" -lglm -lz -lSDL3
python3 docs/v99/actualiser.py "$osm"
python3 docs/v99/atlas.py "$w"
python3 docs/v99/comparer.py quartiers-paris-1798289995027 quartiers-paris-1798290122454
```
