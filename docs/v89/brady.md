# Passage Brady et escalier de la rue d’Alsace

[Retour aux quatre secteurs](README.md)

## Du faubourg Saint-Denis au faubourg Saint-Martin

Choisir **Paris 52**. Passer sous le porche côté Saint-Denis et suivre la ligne de losanges bleus. Les étals de Velan se trouvent à droite. En arrivant boulevard de Strasbourg, sortir de la galerie et tourner à droite. Le passage piéton est décalé d’environ 13 m vers le sud. Après la traversée, remonter à gauche pour retrouver la ruelle pavée. Elle oblique juste avant le porche du faubourg Saint-Martin.

En sens inverse, revenir par le même porche. À Strasbourg, tourner à gauche pour retrouver le passage piéton. Un obstacle fixe subsiste sur le trottoir est vers X 4814,49 et Z −1542,46. La trajectoire vérifiée passe un mètre au nord. Sur le boulevard, passer au-dessus de la circulation. Le test ne garantit aucune trouée entre deux véhicules.

### Défi 52 · Route des épices

Depuis la carte, sélectionner le départ puis **X**. En vol libre sur ce départ, utiliser **F4**, **L1 + Carré** ou **LB + X**. Les records et les fantômes ont leur propre identifiant `brady-v1`. Une course vers Strasbourg traverse quatre portes de rayon 74 cm. Les deux sens sont libres en dehors du chrono.

| Porte | Distance depuis la première | Hauteur au-dessus du sol, environ | Repère |
|---|---:|---:|---|
| 1 | 0 m | 2,24 m | Sous le porche, légèrement à droite |
| 2 | 41 m | 1,06 m | Descente à gauche devant Velan |
| 3 | 70 m | 2,61 m | Remontée à droite entre les lanternes |
| 4 | 101 m | 1,70 m | Retour vers l’axe, avant le boulevard |

| Médaille | Objectif | Vol de référence Sport à 480 Hz |
|---|---:|---:|
| Bronze | 9,7 s | 9,644 s |
| Argent | 6,7 s | 6,681 s |
| Or | 5,5 s | 5,474 s |

Les trois temps proviennent du [contrôleur de référence](../../tests/trial_times.cpp). Les commandes sont mises à jour à 60 Hz. Le chrono commence au franchissement de la première porte. Le test contrôle aussi la position du fantôme aux quatre passages.

### Mesures et interprétations

Le [générateur](../../tools/paris_brady.py) reprend les deux extrémités de la [partie couverte](https://www.openstreetmap.org/way/111652425), le [passage piéton](https://www.openstreetmap.org/way/111652428), la [ruelle](https://www.openstreetmap.org/way/1194238628) et le [porche oriental](https://www.openstreetmap.org/way/111652423). Trois empreintes de blocs sont contrôlées avant découpe. L’axe ouest mesure environ 106,5 m. Le bâtiment sur rue subsiste au-dessus du premier porche. La verrière occupe les abscisses 12,36 à 105,45 m. Les 22 travées métalliques, la largeur intérieure de 3,92 m et les niveaux d’égout et de faîtage de 14,01 et 15,43 m sont une restitution. Le nuage de points couvre surtout les toitures. Le sol sous le verre est interpolé entre les seuils et les retours bas.

Le décor comprend 50 travées de boutique sous couverture et 8 en plein air. Plusieurs baies peuvent appartenir à un même commerce. Treize noms sont issus de l’extrait local, dont Pooja, Velan, Sommier et New Delhi. Les enseignes, les teintes des boiseries, les marchandises et l’agencement des étals sont interprétés. Les vitrines restent fermées. Les inscriptions et les filets du sol sont découpés dans les triangles du pavage. Aucune seconde surface n’est posée à la même hauteur. Les trajectoires des passants et des véhicules restent celles de la ville.

### Rue d’Alsace

Depuis le bas, les [26 premières marches](https://www.openstreetmap.org/way/86216622) montent de 19,46 à 23,48 m. Deux volées de 21 marches chacune, [à l’est](https://www.openstreetmap.org/way/86216620) et [à l’ouest](https://www.openstreetmap.org/way/86216624), rejoignent le palier à 27,65 m. Les marches font partie du terrain. Le [profil](../../tools/paris_alsace.py) relie les paliers relevés en suivant des courbes régulières. La forme exacte des balustres, de la porte et des lanternes est interprétée. Une alerte transversale subsiste à la limite du palier et du niveau bas de la gare. Les façades complètes des deux gares restent à traiter.

### Vérifications

Le [test CPU](../../tests/brady.cpp) vérifie 348 balayages de coque dont 36 sur la liaison au boulevard, 2 427 appuis, 928 contacts sur les parois, 808 sondes sur la toiture, quatre ouvertures vers le ciel et les 68 marches d’Alsace. Il enchaîne avec le vol Acro aller et retour depuis le vrai point de départ. Le contrôleur agit uniquement sur les manches, circulation active et vent coupé. En 128,5 s, le drone parcourt 507 m et repasse sous les deux porches. Les seuils de contrôle sont à moins de 50 cm de la trajectoire horizontale.

Pour exporter une trace à 60 échantillons par seconde, utiliser `build/brady_test .work/brady-vol.csv`. Les champs correspondent à `freestyle::Sample::fields`. Le modèle de collision du verre est contrôlé séparément de la lumière du ciel. Les contrôles statiques des superpositions de pierre et de zinc ne mesurent pas le scintillement en mouvement.

### Sources du relevé du 26 décembre 2026

- Tracés et points de vente © [contributeurs OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Extrait parisien de travail, SHA-256 `aaae1985604d779a10a1df4229d91ee39643dfaaad2c6b8750d950abbb9af920`.
- [LiDAR HD IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Dalles 0652_6864 et 0652_6865. Lambert-93, X = Est − 647900, Z = 6862100 − Nord, Y = IGN69 − 26,90. Le [relevé](../../tools/paris_brady_survey.py) vérifie les empreintes des fichiers COPC. Les [quantiles des retours](mesures.csv) combinent tous les échos, y compris les murs. Fenêtres de 2 × 1 m le long des axes et carrés de 1,50 m sur les paliers.
- [Notice Mérimée PA75100007](https://pop.culture.gouv.fr/notice/merimee/PA75100007), [Passages et Galeries](https://passagesetgaleries.fr/passage-brady/) et [Paris je t’aime](https://parisjetaime.com/culture/passage-brady-p1583) pour la disposition du passage.
- Vues de référence de [Paris la douce, 2017](https://1.bp.blogspot.com/-Pia8HvtZ2gY/Wgcz96Y94_I/AAAAAAAAwgE/Pu2CivfvOww-h6GPbbGRqAXQlmXcuqzswCLcBGAs/s1600/passage-brady-paris-10-2.jpg), [Sortir à Paris](https://www.sortiraparis.com/album-photo/191-passage-brady), [École Camondo](https://recherche.ecolecamondo.fr/veilles-et-insomnies/la-concierge-est-dans-lescalier/la-concierge-est-dans-lescalier-107/) et [Seat 61](https://www.seat61.com/changing-stations-in-paris.htm). Dates de prise de vue non établies pour les trois dernières. Aucune photo redistribuée.
