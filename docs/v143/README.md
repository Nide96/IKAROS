# IKAROS 0.59-dev · Paris centre

## Voir les façades en vol

Lance `./jouer.sh --ma-rue`. Dans le sélecteur, appuie sur **N**. Cherche le **boulevard Saint-Germain** pour longer 75 nouvelles façades, la **rue de Rennes** pour 68 nouvelles façades ou la **rue de Rivoli** pour 27. Le [catalogue](facades.csv) donne le milieu de chaque pan en longitude et latitude. Les noms désignent la voie la plus proche et peuvent être approximatifs à un carrefour.

Monte au troisième étage. À quelques mètres du mur, regarde de biais les appuis, les menuiseries et les ferronneries. Les 4 500 nouveaux pans sont répartis sur 682 voies, tous dans un rayon de 2,5 km autour de la place du Châtelet. Le périmètre des 500 premiers est plus large. L’ensemble couvre 737 voies et 92 353 baies. Le générateur conserve les ouvertures et les matériaux du jeu, ainsi que les commerces et les entrées au niveau de la rue.

La sélection utilise la BD TOPO IGN et les métadonnées des prises de vue Panoramax déjà disponibles. Ces dernières aident à départager des candidats. Le style vient des matériaux de la carte. Aucune photographie supplémentaire n’est appliquée sur les murs. Voir les [crédits](../../CREDITS.md). Les données nécessaires au jeu sont livrées avec les sources.

## Contrôler le maillage sur CPU

CMake assemble les parties des cartes à la configuration. Les [ancrages des 5 000 façades](../../tools/paris_5000.csv) sont versionnés. Python et NumPy suffisent pour reconstruire les reliefs depuis la racine des sources configurées.

```bash
python3 -B tools/paris_ornements.py
tmp=$(mktemp)
python3 -B tools/paris_modenatures.py "$tmp"
cmp "$tmp" assets/paris/modenatures.ikd
rm -f -- "$tmp"
python3 -B tools/check_paris_modenatures.py
```

Le format IKA1 garde les 50 pages historiques puis les 1 000 pages de la 0.58, auxquelles s’ajoutent 9 000 pages. Les deux niveaux indépendants de chaque pan ont une portée nominale de 132 et 58 mètres. Le moteur regroupe les pages par tuiles de 64 mètres et limite les transferts. Les contacts utilisent le maillage complet à proximité. Les archives de relief des monuments conservent leur limite de 4 096 pages. Le chargeur des façades accepte jusqu’à 10 050 pages.

L’archive atteint 83 507 388 octets. Avant une nouvelle extension, prévoir une distribution en plusieurs parties pour respecter la limite de 80 Mio. Après une modification de la géométrie, relancer CMake et recalculer la lumière locale des cartes concernées avec la cible CPU `ikaros_local_light` et Embree 4. Mettre ensuite à jour le manifeste Linux.

## In English

Open My street, press **N**, search for Boulevard Saint-Germain or Rue de Rennes and fly past the upper floors. Paris now has 5,000 procedurally dressed fronts, including the original 500. The street names refer to nearby roads. The generator uses existing materials and offline location metadata. All trim and light volumes are precomputed. The commands above check the archive on CPU.
