# Ligne 2 aérienne du boulevard de la Chapelle

Le calque `ligne2.ikh` commence au bout de la trémie existante du boulevard de Rochechouart et se termine à l'approche occidentale de Stalingrad. Il contient les stations Barbès – Rochechouart et La Chapelle, les travées du viaduc, les cheminements sur les quais et les raccordements à la voie existante. Les rames relèvent du moteur. Les deux fichiers `m2_sud.inc` et `m2_nord.inc` fournissent les centres des voies à l'altitude des tables de roulement, dans l'ordre ouest vers est.

## Emprise et remplacement

- La base après `ornano.ikh` est 63 085. Les 263 enregistrements se répartissent en 224 ajouts et 39 remplacements. La trémie du calque `neuf.ikh` reste en place. La dalle de terrain 625 est relue depuis ce calque puis réajustée sur une bande de 32 m à la sortie, avec les mêmes sommets en plan.
- Vingt-deux blocs d'architecture de la carte d'origine perdent uniquement les composantes correspondant aux faux immeubles des stations et culées, avec leurs mansardes, cheminées et balcons. Le bloc 13519 est réutilisé après suppression complète du volume antérieur. Seize groupes d'arbres conservent leurs individus et leurs pieds, avec une réduction de taille des arbres dont le houppier empiétait sur les voies ou les stations.
- Les deux ponts déjà modélisés dans `vincentbis.ikh` au-dessus des faisceaux de Paris-Nord et Paris-Est conservent leurs chaussées, treillis, piles et rails. Le calque ajoute les traverses et le rail d'alimentation dans ces intervalles. La hauteur du rail existant est interpolée aux joints réels des poutres de `paris_vincent93.Deck.viaduct`. Échantillonner le seul profil d'entrée créait un décalage d'environ 19 mm au raccord est du pont Nord.

## Cour de Lariboisière

Le module `cour.py` prolonge le calque par deux blocs, sans déplacer les voies ni modifier le terrain de base. Le soubassement et les piliers restent dans la géométrie permanente. Les détails de grille et les marquages de la cour se chargent à proximité. Les revêtements épousent les faces du terrain triangle par triangle. Le pied de l’arbre existant reste dégagé.

Les repères proviennent du relevé local OpenStreetMap, © les contributeurs, ODbL 1.0, pour le [mur](https://www.openstreetmap.org/way/24026124), le [cheminement](https://www.openstreetmap.org/way/1331498589) et la [voie de service](https://www.openstreetmap.org/way/427961551). La [vue aérienne](https://www.yoonseux.org/lariboisiegravere.html) sert de repère pour les volumes et la pierre. La grille, le calepinage et les places de stationnement sont interprétés à l’échelle du vol dans le bâti existant du jeu. Le modèle ne suit pas le chantier du nouvel hôpital.

## Gabarit de circulation

| Station | Centre de l'axe XYZ, en mètres | Longueur utile du quai | Abscisse voie sud | Abscisse voie nord |
| --- | --- | --- | --- | --- |
| Barbès – Rochechouart | 4473, 39.38, -2962.41 | 79,60 m | 210,273918 m | 210,576628 m |
| La Chapelle | 5198.5, 33.42, -3022.64 | 75,60 m | 938,558953 m | 939,330410 m |

Les polylignes ont 100 points chacune. Leur longueur horizontale atteint 1 293,300420 m au sud et 1 294,434238 m au nord. L'entraxe de 4,05 m reprend celui des deux ponts. L'écartement des nouveaux rails est de 1,435 m. La rive du quai est à 1,31 m de l'axe de la voie. Le corps du quai est établi à 0,88 m au-dessus des rails, avec parement et bandes de sécurité en relief.

## Sources et hypothèses

- Les positions sont extraites du relevé local [OpenStreetMap](https://www.openstreetmap.org/copyright), © les contributeurs d'OpenStreetMap, ODbL 1.0. Les quais de Barbès suivent les chemins [334709726](https://www.openstreetmap.org/way/334709726) et [334709727](https://www.openstreetmap.org/way/334709727). Ceux de La Chapelle suivent [334709728](https://www.openstreetmap.org/way/334709728) et [334709729](https://www.openstreetmap.org/way/334709729). Les axes de ligne sont simplifiés à partir des chemins 117884564, 117884569, 334709719, 334709722, 860778570 à 860778573 et 1359697313 à 1359697314. Les piles principales reprennent les petites emprises de transport de ce relevé. Les appuis métalliques intermédiaires sont interpolés.
- Les niveaux reprennent le terrain local et les profils des ouvrages existants issus du [LiDAR HD de l'IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. X et Z correspondent à Est Lambert-93 moins 647 900 et 6 862 100 moins Nord Lambert-93. Y correspond à IGN69 moins 26,90 m.
- Les photographies de [Barbès – Rochechouart](https://structurae.net/fr/ouvrages/station-de-metro-barbes-rochechouart-ligne-2), [La Chapelle](https://structurae.net/en/structures/la-chapelle-metro-station), [l'accès côté boulevard](https://commons.wikimedia.org/wiki/File:Acc%C3%A8s_Station_M%C3%A9tro_Chapelle_Boulevard_Chapelle_-_Paris_X_%28FR75%29_-_2022-01-29_-_1.jpg) et [l'intérieur du quai](https://commons.wikimedia.org/wiki/File:Station_Barb%C3%A8s_Rochechouart_M%C3%A9tro_Paris_Ligne_2_-_Paris_XVIII_%28FR75%29_-_2022-07-01_-_1.jpg) servent de références pour les corniches, fermes métalliques, vitrages et accès. Les photos ne sont pas incluses. Accès, descentes, mobilier, horloges, enseignes, teintes et hauteurs de couverture sont des interprétations. Les couloirs souterrains de correspondance et les autres stations n'ont pas été reconstruits.

## Reproduction et contrôle CPU

Depuis la racine du jeu, avec les dépendances Python de la carte installées, exécuter les contrôles suivants.

```sh
PYTHONPATH=tools python3 -m paris_ligne2.build --check
PYTHONPATH=tools python3 -m paris_ligne2.clearance
```

Le premier régénère les blocs et compare tous les triangles décompressés et les en-têtes. Le second relit la carte, les calques jusqu'à Ornano et le paquet fourni. Il transforme les trois modèles d'arbres comme le moteur, puis découpe les triangles candidats contre un volume de 2,46 m de large entre +0,048 et +3,98 m au-dessus de chaque voie. Il contrôle aussi l'encombrement des quais par la végétation. C'est un contrôle statique sur CPU. Les bogies, le déport des voitures en courbe, l'animation et le rendu GPU doivent être vérifiés dans le moteur.

Pour produire séparément le calque et les trajectoires dans un dossier de travail existant, utiliser par exemple la commande suivante.

```sh
PYTHONPATH=tools python3 -m paris_ligne2.build --output /tmp/ligne2.ikh --tracks /tmp
```

## Exploitation dans IKAROS

En Vulkan, `--barbes` démarre en GPS à quatorze mètres au-dessus de la rue. Un aller-retour sur chaque voie relie les deux stations. Les rames font demi-tour en station. Les deux sens utilisent des phases distinctes, une accélération progressive, une vitesse de croisière de 10,5 m/s et un arrêt de 18 s. Le comportement est conçu pour la simulation. Depuis la 0.69.0-dev, 45 voyageurs se répartissent entre les quais et les voitures. Leur animation tient compte des arrêts et de l’ouverture des portes. Les déplacements dans les escaliers et les correspondances en souterrain restent hors simulation.

Chaque navette mesure 73,8 m et comprend cinq voitures avec trois portes doubles par côté. Les pivots suivent les deux bogies de chaque voiture. Le calcul du rendu, des contacts et des reprises de vol partage ce mouvement. Les modèles M2 occupent 382 592 octets, en plus de 1 017 584 octets pour le matériel existant, avec deux niveaux de détail.

Le secteur nord bénéficie aussi d’un parvis continu devant la bouche du boulevard Ney, de nouveaux points lumineux aux accès de la ligne 4 et sous les abris du T3b, et d’une correction de la couleur du feuillage dans la brume sous Vulkan.
