# Paris en vol · De la Bastille à la Nation

Ces modifications concernent la carte locale après la RC 0.22. Les [toitures](toitures.md) suivent le même système de coordonnées dans l’ensemble de la ville.

## Trouver les deux places

Dans le lanceur, choisir Paris et ouvrir la carte. Les départs **40 · Place de la Nation** et **41 · Place de la Bastille** suivent les 39 départs existants. Un départ direct reste possible depuis le répertoire du projet.

```bash
./jouer.sh --vulkan --paris 40 --medium
./jouer.sh --vulkan --paris 41 --medium
```

Le disque historique de 4 km de rayon autour du point (2 048, 0) est conservé. Un couloir de 485 m de rayon autour du segment (5 650, 676) – (7 610, 995) l’étend vers la Nation. Le joueur peut franchir le raccord le long du faubourg Saint-Antoine. Le freinage en limite de carte utilise la même frontière dans les différents modes de vol. Le prolongement lointain vers Vincennes est un décor. Le sol, la végétation et les façades y restent simplifiés.

## Nation

- Les cheminements, le terre-plein, les traversées et les plantations s’appuient sur les relevés IGN, [le projet de la Ville de Paris](https://www.paris.fr/pages/reinventons-la-nation-4701) et [la présentation des deux places](https://mairie11.paris.fr/pages/les-places-de-la-bastille-et-de-la-nation-9772).
- Le Triomphe de la République reprend le groupe de Dalou, le globe, le char, les deux lions et les figures qui l’accompagnent. Les volumes, les poses, les crinières et les plis sont interprétés à partir des [collections du Petit Palais](https://www.parismuseescollections.paris.fr/fr/petit-palais/oeuvres/le-triomphe-de-la-republique), de [vues rapprochées](https://laparisienneetsesphotos.eklablog.com/place-de-la-nation-le-triomphe-de-la-republique-a107439218) et de [plusieurs profils du bronze](https://videenville.paris/galeries/le-triomphe-de-la-republique-place-de-la-nation/).
- Les deux accès au métro comportent une trémie, des escaliers, des garde-corps et des enseignes inspirées des [accès Guimard de Nation](https://monumentum.fr/monument-historique/pa00086580/paris-12e-arrondissement-metropolitain-station-nation).
- Les colonnes cannelées et les pavillons reprennent la [barrière du Trône](https://monumentum.fr/monument-historique/pa00086560/paris-12e-arrondissement-barriere-du-trone). Saint Louis se trouve au nord et Philippe Auguste au sud. Voir aussi les [repères historiques du 11ᵉ](https://mairie11.paris.fr/pages/autour-de-l-histoire-et-du-patrimoine-9794).

## Bastille et bassin de l’Arsenal

- La place et le port sont reliés par trois volées de 6, 24 et 25 marches avec deux paliers, suivant les [illustrations du nouvel escalier](https://www.paris.fr/pages/un-escalier-pour-ouvrir-la-bastille-vers-le-port-de-l-arsenal-15488). Le bassin, les quais, les bateaux, la verrière et le viaduc ferroviaire sont distincts. La surface d’eau remplace les anciennes fermetures du bassin. Voir [le réaménagement de la place](https://www.paris.fr/pages/bientot-une-nouvelle-place-de-la-bastille-6093).
- La grille, le balcon, le globe et le Génie de la Liberté ont été repris. La silhouette ailée, la torche et la chaîne brisée s’appuient sur le [Centre des monuments nationaux](https://www.colonne-de-juillet.fr/decouvrir/une-colonne-chargee-de-symboles) et sur [des photographies de la colonne](https://www.eutouring.com/images_colonne_de_juillet.html). L’ancien sommet a été retiré du rendu proche et lointain.

## Comment lire les mesures

Les [onze contrôles locaux](paris-est.csv) sont exprimés en mètres. Le repère utilise X vers l’est, Z vers le sud et Y vers le haut. Les coordonnées valent X = E − 647 900, Z = 6 862 100 − N et Y = altitude IGN69 − 26,90. Le fichier indique les rayons, les nombres de retours, les centiles et la valeur maximale. Un maximum isolé peut appartenir à un élément fin ou au feuillage. Il ne donne pas à lui seul la hauteur d’une statue. Les photographies guident les parties masquées et les détails que les points ne résolvent pas. Les photos de référence ne sont pas incluses.

Les [outils de relevé](../../tools/paris_est_survey.py) lisent trois dalles de la mission KE du LiDAR HD et les couches IGN de bâtiments, routes, terrain, hauteur et orthophotographies. Les arbres du faubourg proviennent de [Paris Data](https://opendata.paris.fr/explore/dataset/les-arbres/). La [notice de la carte](../../assets/paris/NOTICE.txt) précise les droits et transformations.

## Contrôle en vol

Le trajet local commence sur la tour Montparnasse, survole les 63 emplacements de la série précédente et ajoute la Nation entre la Bastille et la place des Vosges. Il se termine à la porte de Versailles. La caméra suit le drone en mode Acro. Le contrôleur agit sur les manches à 480 Hz, sans téléportation. Les liaisons accélèrent progressivement jusqu’à cinq fois la cadence normale et les approches reviennent à vitesse normale.

```bash
./jouer.sh --vulkan --visite-63
```

Ce parcours de contrôle est réservé au ThinkPad de test en plein écran 1 920 × 1 200 sous Wayland et RADV. **Espace** marque une pause, **H** masque ou rétablit les légendes, **Échap** quitte. Le rapport indique les repères franchis. Il ne contient pas de mesure de performance. La validation CPU couvre les 1 036 320 pas de simulation et le cadrage géométrique de chaque point. Elle ne garantit pas la visibilité de tous les détails derrière les obstacles.
