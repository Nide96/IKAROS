# Paris 5ᵉ · Du boulevard de Port-Royal aux quais

[Inspection initiale](../v97/README.md) · [Bilan des stations](bilan.csv) · [Trajectoires](profils.txt)

Le 129ᵉ calque parisien, `cinq.ikh`, se charge après `neuf.ikh`. Sur les 54 178 blocs précédents, 57 sont repris. Les 88 ajouts portent Paris à 54 266 blocs. Les départs et les défis restent inchangés.

## Les douze priorités du relevé

| Fiches | Intervention | Limites |
|---|---|---|
| 01, 02 | Sous Port-Royal, Pascal et Broca ont chacun une rue basse, des trottoirs, deux murs, un plafond à poutres et un tablier portant le boulevard. Le tablier fait 40 m sur chaque ouvrage. | L’axe de Pascal associe les voies OSM 164010800 et 35097958. Broca suit 35098112. La hauteur libre, les garde-corps et le découpage des chaussées sont estimés. Les escaliers latéraux ne sont pas restitués. La dalle IGN 0652_6860 est absente du lot local. |
| 03, 04 | Rue Rollin, deux escaliers symétriques tournent sur les paliers. Chaque trajet comporte deux volées de quinze marches puis cinq marches basses. L’allée Mangin rejoint le niveau haut de la serre sur une pente continue. | Les paliers s’appuient sur les coupes IGN. Les marches basses et les murs d’échiffre sont interprétés. |
| 05 à 10 | Six traversées dans le bâti existant, rue Jean-Calvin, passages des Postes, des Patriarches et du Clos-Bruneau, impasse des Bœufs et cour d’honneur du Muséum. Les seuils, les deux extrémités, le sol et les collisions sont repris ensemble. Onze marches au Clos-Bruneau. | Les axes couverts, les contacts de la version précédente et les plans des façades du jeu servent de repères. Voûtes, dimensions intérieures, enseignes et éclairage sont des interprétations. Ces traversées virtuelles ne renseignent pas sur les droits d’accès réels. |
| 11, 12 | Les profils de Malebranche et de la Montagne-Sainte-Geneviève suivent la voie basse, avec mur de soutènement et garde-corps. La chaussée voisine garde son propre niveau. | Les corrections sont locales. Les longueurs des murs sont adaptées aux dévers de la carte. |

## Reprises rapides

- **13 à 18 et 28**. Marches et rampes de Jaillot, deux tronçons de l’allée Théodore-Vacquer, reprise de Lhomond et de la rue Mouffetard. Sept arbres décalés avec leur collision, dont deux équipés de grilles rue Mouffetard. Au Jardin des Plantes, neuf segments d’allées avec bordures suivent le relief existant.
- **19 et 20**. Reprise partielle du sol au droit de la Tournelle et de Montebello. Les culées, les triangles touchant l’eau et le fleuve sont préservés. Le gabarit passe sur le tronçon testé de la Tournelle. **À Montebello, deux contacts avec la structure du pont au Double persistent** sur l’axe du quai. Un décalage d’environ 3 m vers la Seine libère le profil testé à Y = 4,1 m. Ce détour peut survoler l’eau.
- **21 à 27**. À Cluny, les maçonneries des thermes sont distinguées des croisées de l’hôtel. Portails et baies sur Saint-Séverin, Saint-Nicolas-du-Chardonnet, Saint-Médard, Saint-Julien-le-Pauvre et Saint-Jacques-du-Haut-Pas. À Sainte-Geneviève, soubassement, entrée, inscription et grandes baies. Le générateur cible les murs d’habitation génériques compris dans les emprises retenues et garde les volumes et toitures. Les décors sont stylisés. Aucun nouveau relevé photographique de terrain.

Les six vérifications 29 à 34 restent ouvertes. Les axes de la rue du Chat-qui-Pêche et de l’impasse Bouvart laissent déjà des trajectoires décalées. Les immeubles attenants ont été conservés.

## Ce que les tests établissent

Le [test de collision](../../tests/cinq98.cpp) comprend 243 vérifications sur les obstacles fixes. Pour onze traversées, le gabarit du drone balaie les deux sens à trois hauteurs et trois décalages. Les tests de niveau couvrent aussi les paliers de Rollin et le boulevard au-dessus des tunnels. Les [profils de référence](../v97/axes.txt) restent identiques pour le comparatif de 31 lignes, espacées de 10 cm. Un point indique une ligne libre, un dièse un contact dans les deux sens. Aucun des huit passages auparavant bloqués sur toute la largeur ne bloque encore la ligne centrale.

Le relevé garde les mêmes 16 909 stations et les deux profils incomplets sont exclus comme précédemment. Les 210 alertes deviennent 160, dont 114 le long des trois ports. Les contacts passent de 34 à 22. Une alerte signale une position de mesure. Plusieurs positions peuvent décrire un même obstacle.

| Évolution | Stations | Interprétation |
|---|---:|---|
| Levées | 57 | Dont les 22 mesures de Malebranche et de la Montagne-Sainte-Geneviève. |
| Maintenues | 153 | Dont 16 contacts dans les deux rues étroites déjà traversables en se décalant, deux au pont au Double et un arbre allée Marcellin-Boule. |
| Nouvelles | 7 | Quatre mesures de terrain nu au niveau inférieur sous Port-Royal, dont trois contacts. Le test C++ vérifie séparément le boulevard aux quatre coordonnées. Deux raccords de pente à la Tournelle et le pied des marches de Rollin dépassent encore le seuil de 30 cm sur 2 m. |

## Reproduction et données

Les [fiches du 5ᵉ](../v97/reperes.txt) et les [coupes LiDAR](../v97/lidar.csv) documentent la base du chantier. X, Z et Y sont en mètres, E = 647900 + X, N = 6862100 − Z en Lambert-93, altitude IGN69 = 26,90 + Y. Axes et [emprises simplifiées pour le jeu](../../tools/paris_cinq98_monuments.json) © contributeurs OpenStreetMap, ODbL 1.0, extrait local paris.osm.pbf. LiDAR HD IGN, Licence Ouverte 2.0. [Crédits](../../CREDITS.md).

Depuis la racine du projet, avec l’environnement de préparation local, régénérer hors des fichiers jouables puis comparer avant de refaire les sondes.

```sh
py=python3
export PYTHONPATH="tools${PYTHONPATH:+:$PYTHONPATH}"
osm=.work/phase3-023/furniture/paris.osm.pbf
mkdir -p .work/controle98
"$py" tools/paris_cinq98.py --out .work/controle98/cinq.ikh
cmp .work/controle98/cinq.ikh assets/paris/cinq.ikh
"$py" docs/v98/comptage.py "$osm"
```

La découpe de 34 dalles vérifie les bords et la conservation des surfaces projetées. La régénération du calque est identique octet par octet. La procédure de [recalcul](../v82/controle.md) a produit 25 fichiers d’éclairage pour Paris, Perth et le Val d’Or. Le manifeste compte 274 empreintes.

## Vérification en jeu

Les 178 tests CTest et 191 tests Python réussissent. Le rapport du relais confirme Vulkan, Wayland et la Radeon 780M Graphics (RADV PHOENIX), Extrême 110 %, rendu interne 2112 × 1320, sortie hors écran 1920 × 1200, TAA, MSAA 4× et circulation active. Les caméras habituelles ont été restaurées à l’identique.

L’album autonome contient 49 comparaisons à cadrage identique et huit vues complémentaires. Les vues des deux tunnels montrent la continuité de la chaussée basse. À Mangin, la vue n° 4 montre le raccord depuis le haut. L’ancienne caméra basse se retrouve sous le terrain corrigé, comme le montre la vue n° 35. Le nouveau cadrage n° 55 est au-dessus de l’allée. Les bâtiments masquent une partie des contrechamps. Les captures fixes ne permettent pas de conclure sur la fluidité ni sur le scintillement en mouvement. Les deux clips du relais et la rotation de contrôle sous la verrière Vivienne sont exclus de l’album.

Pour reconstruire l’album avec les PNG locaux et ImageMagick, lancer `python3 docs/v98/comparer.py quartiers-paris-1798288244063`.

## Mesure de la mémoire au démarrage

Le [compteur Linux](../../src/gpu/startup_memory.hpp) est activé uniquement par le [test de démarrage](../../src/gpu/startup_benchmark.hpp). Le relais exécute un processus neuf par combinaison de carte et de cache Mesa, en Extrême 110 % hors écran. Le second démarrage réutilise le cache de shaders créé au premier. Le test ne vide pas le cache de fichiers de Linux. Le lanceur, le son et la présentation physique à l’écran sont hors mesure.

- **RAM**. À la première image terminée sur le GPU, le processus lit son maximum résident depuis le lancement (`VmHWM`) et sa taille résidente courante (`VmRSS`). Une autre lecture a lieu à l’image 64, avant les captures de contrôle.
- **Mémoire graphique**. Jusqu’à la première image, le processus relève les compteurs AMD de ses propres clients DRM avec une pause de 10 ms entre lectures. Un même client est compté une seule fois. Le maximum observé peut manquer une pointe plus courte que l’intervalle entre deux relevés. Les champs `resident` et `memory` sont conservés séparément, de même que les domaines VRAM et GTT. Une case vide signale un compteur indisponible.
- **Interprétation**. Ces compteurs peuvent couvrir des pages communes. Ne pas additionner RSS, VRAM et GTT pour estimer la mémoire physique occupée. Le contrôle porte sur le chargement et les premières images. La consommation maximale d’un vol prolongé reste à mesurer.

Après validation du rapport par le relais, `python3 docs/v98/memoire.py IDENTIFIANT` extrait les six résultats en Mio et conserve les compteurs bruts en Kio.

### Relevés sur la 780M

Les mesures du 26 décembre 2026 sont résumées dans le tableau ci-dessous.

Radeon 780M Graphics, RADV PHOENIX, Vulkan sous Wayland, TAA et MSAA 4×. Rendu interne et reflets en 2112 × 1320, sortie en 1920 × 1200. Le tableau donne les valeurs en Mio, sauf la dernière colonne. Le pic RAM retient le plus grand relevé de VmHWM ou VmRSS jusqu’à la première image. Sur Rivoli à froid, le maximum lu pendant le chargement dépasse de 1,17 Mio la valeur de VmHWM relue à la première image. Les valeurs sont arrondies. Les pics des différents compteurs ne sont pas forcément simultanés.

| Carte | Cache Mesa | Pic RAM | RAM image 1 | RAM image 64 | VRAM résidente image 1 | VRAM résidente image 64 | Pic GTT résident | GTT résident image 64 | Première image (ms) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Paris · Rivoli | froid | 676,55 | 388,22 | 402,61 | 1459,05 | 1491,37 | 831,34 | 9,50 | 2360,88 |
| Paris · Rivoli | chaud | 650,21 | 351,45 | 370,91 | 1459,05 | 1491,37 | 828,95 | 9,50 | 778,28 |
| Perth | froid | 609,91 | 398,36 | 398,60 | 802,02 | 802,34 | 288,11 | 3,72 | 1270,01 |
| Perth | chaud | 583,43 | 387,93 | 388,37 | 802,02 | 802,34 | 288,42 | 3,88 | 595,81 |
| Val d’Or | froid | 157,27 | 94,42 | 94,50 | 481,37 | 481,61 | 71,99 | 3,50 | 342,58 |
| Val d’Or | chaud | 143,38 | 80,49 | 80,54 | 481,37 | 481,60 | 71,11 | 3,50 | 286,29 |

Pour les six démarrages, le maximum de VRAM résidente observé jusqu’à la première image correspond à la valeur de cette image. À Paris, le GTT résident à froid atteint 831,34 Mio pendant le chargement, puis retombe à 7,22 Mio à la première image. La VRAM augmente de 32,32 Mio entre les images 1 et 64. Les deux lancements par carte couvrent chacun un état de cache différent. Ces temps incluent l’instrumentation mémoire.
