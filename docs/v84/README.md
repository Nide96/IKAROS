# Des Halles au Grand Rex

Développement du 26 décembre 2026 après le [Forum des Halles](../v83/README.md). Le [script de préparation](plan.py) génère le plan à partir des trajectoires.

## Vol libre

Depuis la racine du jeu, choisir un départ direct Vulkan.

| Commande | Trajet à essayer |
| --- | --- |
| `./jouer.sh --vulkan --extreme-110 --montorgueil` | Remonter le marché, passer L’Escargot et Stohrer, continuer par les Petits Carreaux jusqu’au portique. La sortie 2 de Sentier est à droite. Traverser Réaumur puis remonter les Petits Carreaux et la rue Poissonnière jusqu’au Grand Rex. |
| `./jouer.sh --vulkan --extreme-110 --rue-montmartre` | Suivre la rue Montmartre vers le nord. Bifurquer à droite par Mandar ou Bachaumont pour retrouver la rue Montorgueil. Au nord de Réaumur, surveiller la circulation. |

Les deux raccourcis sont propres au démarrage direct Vulkan. Les 44 sites parisiens du menu conservent leurs numéros et leurs films. La touche R reprend le départ choisi. Avec N, on passe du marché à la rue Montmartre puis au premier départ parisien. Les décors et les passants sont communs aux deux moteurs.

## Ce qui a changé

- Le [relevé](../../tools/paris_sentier.json) recense 128 tronçons sur 59 voies, soit 10,33 km cumulés, dont des amorces de rue en bordure, de grands axes et des accès de service. Il écarte les cours privées, les tunnels et les galeries couvertes. Le [pavage](../../tools/paris_montorgueil_sol.py) traite 1 974 m de parcours principaux et 32 sections piétonnes latérales. Les rues des Petits Carreaux au sud et au nord de Réaumur sont traitées séparément.
- Les [235 implantations](../../tools/paris_sentier_etals.json) réparties sur 36 rues comprennent 212 devantures et 23 aménagements de vitrines existantes. On en compte 45 rue Montmartre, 32 rue Montorgueil et 15 rue Bachaumont. 125 implantations s’appuient sur un identifiant de commerce OSM. Les autres sont des compositions locales. Sept métiers, dont 96 bistrots, avec des étals, de la vaisselle, des chaises et des produits en volume. Les vitrines restent fermées. Les [86 plaques](../../tools/paris_sentier_plaques.json) nomment 49 voies. Les façades et étages des immeubles restent ceux des calques précédents.
- Le [portique](../../tools/paris_sentier_entree.py) se franchit sous la lanterne. La bouche de métro utilise le nœud OSM 5926169099 et l’escalier 54938631. Découpe de la chaussée, 19 marches, [ferronneries](../../tools/paris_sentier_metro.py), descente et fond fermé. La station souterraine et les quais restent à modéliser. Le [Grand Rex](../../tools/paris_rex.py) existait déjà. Sa façade et ses volumes restent inchangés.
- Les [79 circuits](../../src/montorgueil_walks.hpp) couvrent 23 rues et 774 personnes, dont 141 rue Montorgueil et 248 rue Montmartre. 148 binômes dont 30 avec un jeune, 143 sacs et 59 livreurs. La proximité de la caméra détermine les circuits évalués. Des clients regardent les vitrines, les binômes se parlent, les réactions et les collisions utilisent la pose en vol. La population et les horaires sont synthétiques.
- Les voitures et leurs contacts sont désactivés sur quatre anciennes boucles qui empruntaient une voie piétonne. Leurs autres tronçons perdent aussi les voitures de ces boucles. La branche ouverte du carrefour mixte conserve sa signalisation. Les boucles d’origine restent dans les données de circulation.

## Librairies, théâtres et cinémas

Les [positions](../../tools/paris_lieux_culturels.py) partent des points OSM projetés sur les murs réels du jeu. Les [librairies](../../tools/paris_librairies.py) et les [salles](../../tools/paris_theatres.py) ont des silhouettes, des enseignes, des éclairages et des seuils distincts. Les couvertures de livres, l’affiche « Prochainement », les visuels des spectacles et la programmation sont des créations pour le jeu. Les largeurs sont adaptées aux murs, les proportions sont estimées sur photo. Les entrées sont fermées. Le modèle garde le sol des trottoirs et compense leur pente sur le soubassement.

| Lieu | Comment le retrouver | Détail à contrôler |
| --- | --- | --- |
| [Petite Égypte](https://devalence.net/projets/librairie-petite-egypte) | 35 rue des Petits Carreaux, au nord de Réaumur | Vert clair, banc, marches blanches et livres exposés |
| [Ici](https://fr.linkedin.com/pulse/cest-par-ici-la-nouvelle-librairie-des-grands-%C3%A0-paris-gervais) | Boulevard Poissonnière, ouest du Grand Rex | Rouge brique, losanges, vitrines. Décalage de 1,35 m le long du mur pour conserver le store voisin |
| [Théâtre des Variétés](https://www.theatredesvarietes.fr/le-theatre-en-images/) | 7 boulevard Montmartre | Deux ordres de quatre colonnes, balustrade, inscription rouge, fronton |
| [Théâtre des Nouveautés](https://www.ticketac.com/salles/paris-theatre-des-nouveautes.htm) et [Max Linder Panorama](https://www.jds.fr/paris/theatres-programmes/theatre-des-nouveautes-15868_L) | Boulevard Poissonnière, côte à côte | Marquises en saillie, lames métalliques du cinéma et bandeaux lumineux du théâtre |
| [Delamain](https://commons.wikimedia.org/wiki/File:Librairie_Delamain,_155_Rue_Saint-Honor%C3%A9,_75001_Paris,_November_2020.jpg) | Départ 28 Palais-Royal, puis sud-ouest vers la rue Saint-Honoré | Le store rayé remplace le store rouge générique. Seuls quatre triangles des blocs 9250 et 11414 sont retirés |
| [Shakespeare and Company](https://www.shakespeareandcompany.com/) | Départ 12 Notre-Dame, puis sud-ouest vers le 37 rue de la Bûcherie | [Façade](https://www.livreshebdo.fr/article/le-classement-des-librairies-et-des-bibliotheques-les-plus-populaires-dans-le-monde-en-2025) verte, enseigne jaune et livres en vitrine |

Le plan des rues reste centré sur le 2ᵉ arrondissement. Les vues de Delamain et Shakespeare and Company renvoient à leur secteur respectif. Les quatre librairies et les trois salles s’ajoutent aux 235 implantations du marché. Les photos de référence ne sont pas redistribuées.

## Relevé et limites

- [OpenStreetMap](https://www.openstreetmap.org/copyright), © contributeurs OpenStreetMap, ODbL 1.0. Projection Lambert-93. X = Est − 647 900, Z = 6 862 100 − Nord, Y = altitude IGN69 − 26,9. Les [tracés](../../tools/paris_sentier_releve.py) et les [coupes](../../tools/paris_montorgueil_survey.py) vérifient les empreintes des fichiers sources.
- [LiDAR HD de l’IGN](https://geoservices.ign.fr/lidarhd), Licence Ouverte 2.0. Quatre dalles, 0651 et 0652 sur 6863 et 6864. Les retours classés sol et bâtiment fournissent les sections. Sur les 160 échantillons de sol suffisamment documentés, l’écart absolu médian du maillage est de 2,4 cm et le maximum de 18,3 cm. Ces écarts concernent les axes échantillonnés. La hauteur du pavage a été conservée hors de l’escalier. Les détails verticaux des vitrines ne sont pas mesurés au LiDAR.
- Les photographies du [portique de la zone piétonne](https://www.philippemathieux.com/portique-zone-pietonne-montorgueil), du [métro Sentier](https://lartnouveau.com/artistes/guimard/metro/metro_sentier.htm), de la [rue](https://www.touchstonegallery.com/blog-all/french-connections-part-1), de [Stohrer](https://www.theinfatuation.com/paris/guides/best-bakeries-paris) et du [Rocher de Cancale](https://paris-promeneurs.com/restaurant-au-rocher-de-cancale/) ont servi de références visuelles. Dates de prise de vue parfois inconnues. L’Escargot est évoqué par une spirale dorée.
- Calque `montorgueil.ikh` ajouté après `canaldetail.ikh`. Sur les 52 922 blocs antérieurs, 27 dalles de terrain et deux blocs d’accessoires sont repris. 355 blocs sont ajoutés, total 53 277. Les autres calques restent intacts. Les géométries proches et les décors fins utilisent les distances de 132 et 58 m. À distance, le moteur conserve les silhouettes. Aucun changement de fréquence physique, de shaders ou de résolution.

## Reproduction locale

Les JSON donnent les implantations de référence. Le générateur de carte peut les relire sans réimporter le PBF ni les dalles LiDAR. Depuis la racine, dans l’environnement Python de préparation de Paris avec NumPy, Shapely 2.1, pyproj et osmium disponibles, créer une copie pour comparaison.

```bash
mkdir -p .work/controle-sentier
python3 tools/paris_montorgueil.py --out .work/controle-sentier/montorgueil.ikh
cmp .work/controle-sentier/montorgueil.ikh assets/paris/montorgueil.ikh
python3 tools/paris_montorgueil_walks.py --csv .work/controle-sentier/circuits.csv
python3 docs/v84/plan.py .work/controle-sentier/circuits.csv .work/controle-sentier/plan.html
```

Pour revoir les murs, compiler [montorgueil_probe.cpp](../../tools/montorgueil_probe.cpp) avec les en-têtes de la carte antérieure à 100 calques. Il faut mesurer les murs nus avant la pose des nouveaux commerces. Le script [paris_sentier_etals.py](../../tools/paris_sentier_etals.py) lit la sonde, les rayons de giration du CSV et les 492 commerces OSM candidats. L’option `--cache` conserve le relevé et `--plaques` écrit les choix de murs utilisables. Relever à nouveau les circuits sur la carte finie avec `python3 tools/paris_montorgueil_walks.py build/montorgueil_walks_test` si la géométrie change. Cette commande réécrit le profil C++.

Après une modification, suivre la [procédure de cuisson](../v82/controle.md) pour Paris et Perth, puis vérifier les empreintes et les tests. La grille du Forum fait 59 × 17 × 109 sondes. La validation attend désormais 25 875 072 octets de lumière locale pour Paris. Le premier contrôle sur la 780M a correctement rejeté un écart avec l’ancienne valeur de 25 074 576 octets, qui correspondait à 41 colonnes au Forum.

## Vérifications

Le générateur d’implantations réserve chaque façade culturelle, y compris l’avancée des marquises, avant de chercher les emplacements des commerces et des plaques de rue. Les 235 implantations et les 86 plaques ont été reproduites à l’identique après ajout de cette réservation. La [Librairie Gourmande](https://www.librairiegourmande.fr/contactez-nous) se trouve désormais rue Vavin. Son ancienne façade rue Montmartre n’est pas reproduite.

- Carte reconstruite deux fois à l’identique. 137 tests CTest et 171 tests Python réussis, 226 empreintes conformes. Les tests de ville et des boutiques ont permis de supprimer 168 triangles superposés du portique, d’abaisser le bandeau de Stohrer et de dégager les portes des vitrines déjà présentes.
- [Contrôles des lieux](../../tests/montorgueil.cpp) sur CPU. 57 points sur les marches, 112 balayages dans les deux sens et 63 contacts face aux vitrines. Contrôle du passage à 1,31 m devant les façades et de la fermeture des entrées. Le portique laisse passer le drone et la lanterne oppose un obstacle.
- [Contrôles des piétons](../../tests/montorgueil_walks.cpp) en circulation locale, calme et dense. À chaque passe, 154 800 contrôles corporels, 176 912 appuis, 28 600 contrôles de sacs, 1 952 contacts et 4 286 regards en direction des vitrines. Séparation minimale mesurée de 66,6 cm, écart d’appui maximal de 2,86 cm. Les profils de hauteur régénérés sur la version finale sont identiques.
- [Contrôle des 128 tronçons](controle.py) avec deux exemplaires de la [sonde](../v82/sonde.cpp), l’un compilé sur le dernier calque du canal, l’autre après les travaux. 2 539 segments d’au plus 4,5 m. Sur chacun, six volumes testés à 1,80 et 3 m, sur l’axe ou à 70 cm de part et d’autre. Aucun obstacle fixe au centre à 1,80 m. Les 80 contacts sur 15 234 volumes se retrouvent aux mêmes endroits avant et après. Une passe sur les arbres seuls en retrouve 40. Les [43 segments signalés](contacts.json) sont à examiner avant toute retouche de mobilier, en particulier rue Saint-Joseph et rue Bachaumont. Ces contrôles statiques ne prédisent pas la présence d’un passant ou d’une voiture en vol.

Les rapports locaux conservent les contrôles CPU, CTest et Python.

### Rendu sur la Radeon 780M

Les trois rapports de rendu identifient `AMD Radeon 780M Graphics (RADV PHOENIX)` avec Wayland et SDL GPU Vulkan, Extrême 110 %, TAA et MSAA 4×. Résolution interne de 2 112 × 1 320 pour une sortie de 1 920 × 1 200. La lumière locale de Paris est chargée avec 25 875 072 octets.

Le relais a validé 52 séquences de départ, dont 44 pour Paris, six pour Perth et deux pour le Val d’Or, ainsi que 200 lieux parisiens et 40 vues de détail. Quatorze nouveaux cadrages montrent le parcours et les sept lieux culturels. Ce contrôle hors écran ne mesure pas la fluidité en vol. Les 20 images par seconde du fichier d’aperçu correspondent à la cadence de lecture du film. Il reste à chronométrer le trajet en plein écran pour comparer la moyenne, le P99 et les pires images.

Le plan autonome se génère avec [plan.py](plan.py). Les options `--photos` et `--before` reçoivent les deux répertoires d’aperçus de Paris. Les images WebP du plan sont des copies réduites de captures du jeu. Les comparaisons de Montorgueil, Mandar et Montmartre nord reprennent les cadrages du 25 décembre. Les variations d’animation et d’éclairage peuvent aussi faire varier les images.
