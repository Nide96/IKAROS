# IKAROS 0.21 · Phase 9 · Architecture de Paris

Dans le lanceur, choisir **Paris, Rivoli · Tuileries**. En vol libre, entrer dans la galerie du Meurice, longer les vitrines puis ressortir par une rue transversale. Revenir au-dessus des arcades pour suivre les deux rangs de balcons et monter jusqu’aux brisis en ardoise. Pour retrouver le cadrage de la démo, regarder la façade à droite vers 15 s.

```bash
./jouer.sh --vulkan --medium --rivoli
```

## Du relevé au jeu

| Élément | Source du placement | Interprétation dans le jeu |
|---|---|---|
| 59 pans de façade, rue de Rivoli et rue du Louvre | 72 projections sur 58 bâtiments, altitudes et extrémités du maillage livré | Corniches, bandeaux et modillons. Sur les 32 façades à arcades, deux balcons filants par façade avec barreaux, croisillons, mains courantes et retours. |
| 322 baies commerciales | Largeur des travées et position du vitrage dans la carte | Encadrements en volume, impostes, socles, laiton et poignées. L’intérieur visible change avec l’angle de vue. Les locaux restent fermés et plusieurs baies peuvent appartenir à un même commerce. |
| 125 fenêtres de toit | Pentes LiDAR, coordonnées en mètres et trame des ouvertures du jeu | Dormants, appuis et croisillons autour du verre existant. Les positions des fenêtres sont estimées. |
| 14 904 ardoises et 535 tuiles | Pans de la carte, trame du matériau et décalage entre rangées | Nez des tuiles et premiers rangs d’ardoises en relief. Les pans de zinc gardent leur finition. |
| 104 souches probables | Groupes de retours LiDAR dépassant la toiture locale | Position et hauteur dérivées des mesures. Les 375 conduits et leurs couronnements sont une interprétation. |
| Deux monuments | Relevés de profondeur, maillages résidents et vues de référence | Quatre Renommées aux angles de la grande arche et groupe central du fronton de la Madeleine. Les formes sont stylisées. |

### LiDAR

Les six dalles du [LiDAR HD de l’IGN](https://www.data.gouv.fr/datasets/nuages-de-points-lidar-hd) sont identifiées par leur nom et leur empreinte dans [le script de mesure](../../tools/paris_architecture_survey.py). L’origine du jeu est à 647 900 m est, 6 862 100 m nord en Lambert-93. La cote zéro du jeu est à 26,90 m IGN69. Le calcul retient les classes 1 et 6, puis transforme les points dans le repère du bâtiment.

La recherche des souches compare chaque retour au plus haut triangle de toiture à sa verticale. Elle retient les dépassements de 0,86 à 4,40 m, regroupe les points sur une grille de 42 cm et élimine les groupes de moins de six retours. Elle contrôle l’emprise, la pente aux quatre coins, la hauteur et l’espacement. Une sortie de ventilation peut être confondue avec une cheminée.

| Zone | Points dans l’emprise de contrôle | Hauteur au centile 99,9 dans le repère du jeu | Points dans les fenêtres de profondeur |
|---|---:|---:|---:|
| Arc de triomphe | 18 941 | 81,39 m | 13 et 10 côté Champs-Élysées, 40 et 39 sur l’autre face |
| Madeleine | 54 726 | 44,65 m | 517 dans la fenêtre du fronton |

Ces hauteurs servent à vérifier le calage des deux modèles. Les intervalles de profondeur bornent le relief posé sur la maçonnerie. Les relevés aériens sont trop clairsemés sur les murs pour restituer les visages ou les motifs fins. Le [fichier de mesures](../../tools/paris_architecture.json) conserve les effectifs et les centiles 10, 50 et 95 de profondeur, ainsi que l’origine, le sommet, l’axe, les dimensions et le nombre de retours de chaque souche.

### Photographies et sculpture

Les [projections Panoramax](../../assets/paris/facades.json) d’Immergis pour la Ville de Paris guident les bandeaux et les proportions de la rue. Les reliefs sont dessinés en volume dans [le générateur](../../tools/paris_sculptures.py). Les photographies de monuments ont servi à lire les poses et les profils. Aucun fichier photographique supplémentaire n’est intégré au jeu.

* Les poses des Renommées de James Pradier s’appuient sur les photographies de Vassil, [trompette](https://commons.wikimedia.org/wiki/File:Paris_Arc_de_Triomphe_06.jpg) et [palme](https://commons.wikimedia.org/wiki/File:Paris_Arc_de_Triomphe_07B.jpg), et le [dossier du Centre des monuments nationaux, p. 13](https://www.paris-arc-de-triomphe.fr/enseignants/ressources-pedagogiques/documents/dossier-thematique-les-decors-sculptes-de-l-arc-de-triomphe#page=13).
* Pour la Madeleine, la [photographie du fronton par JLPC](https://commons.wikimedia.org/wiki/File:Paris_%C3%89glise_Madeleine_fronton_d%C3%A9tail_2014.jpg) guide le drapé central, les ailes et la figure agenouillée du Jugement dernier de Lemaire.

Les modèles de base, les données IGN et les photographies de rue sont crédités dans la [notice de Paris](../../assets/paris/NOTICE.txt).

## Rendu et collisions

Les deux moteurs lisent les mêmes triangles que le calcul des contacts. Le fichier complémentaire [relief.ikd](../../assets/paris/relief.ikd) utilise des secteurs compressés d’au plus 6 500 triangles. Le chargement sépare les plages d’altitude et regroupe les éléments par distance d’affichage. Les détails fins apparaissent à 58 m, les volumes principaux à 132 m et les sculptures à 232 m. Une marge de 8 m évite les basculements répétés quand le drone stationne près d’un seuil. Les contacts restent indépendants de ces seuils.

Le parcours piéton limite la saillie des boiseries basses à moins de 8 cm sous les arcades. Les décors suspendus sont fixés sur les mains courantes à quinze emplacements. La seizième fixation reste dans la maçonnerie. Les [tests du passage](../../tests/rivoli.cpp) vérifient les 16 extrémités, le dégagement des vitrines, la collision sur le balcon et une souche. Le [contrôle des secteurs](../../tests/gpu_city.cpp) recherche les doubles exacts et les conflits de finition dans chaque bloc de détail.

## Vérification en vol

Le relais Codex du ThinkPad a terminé les vols de la version corrigée sous l’identifiant `a7c0a070991945b8b5df8f5d`. Le jeu a sélectionné **AMD Radeon 780M Graphics (RADV PHOENIX)** au démarrage. Les deux rapports confirment ce moteur, avec SDL GPU, Vulkan, Wayland et une fenêtre de 1 920 × 1 200. Le profil Moyen dynamique limite la cadence à 60 i/s, avec MSAA 4× et anticrénelage temporel adaptatif. Les durées incluent l’attente du limiteur.

| [Vol](vols.csv) | Images | Moyenne (i/s) | 1 % bas (i/s) | P99 (ms) | Maximum (ms) | Images > 20,83 ms |
|---|---:|---:|---:|---:|---:|---:|
| Rivoli | 1 800 | 59,99 | 59,86 | 16,68 | 16,79 | 0 |
| Seine | 1 800 | 59,99 | 59,75 | 16,68 | 17,31 | 0 |

La scène et le reflet sont restés à 100 % de leur résolution. Le passage sur la Seine comporte une image dont le temps de travail dépasse 16,67 ms. Les [quatre caméras par trajet](cameras.csv) ajoutent 2 400 images, toutes sous 20,83 ms. La caméra cinéma sur la Seine culmine à 16,72 ms. Il s’agit d’un passage par trajet sur cette version. Les relevés décrivent la cadence affichée et ne mesurent pas isolément le coût du GPU.

Le [contrôle séparé du reflet](miroir.csv) alterne deux méthodes sur 48 poses, selon le [protocole de la phase 9](../v52/README.md). Le calcul utilisé en jeu se limite au champ visible. Ses deux séries culminent à 16,74 et 16,67 ms. La variante de comparaison par distance radiale dépasse deux fois 20,83 ms. Les couleurs RVB des deux captures de fin de série sont identiques.

### Scintillement

À 15 s, caméra fixe, les [28 comparaisons successives](angles.csv) entre huit captures ne détectent aucune variation RVB dans les quatre zones contrôlées. En mouvement, la mesure suit des points du décor sur 42 images. Elle compte les variations rapides de luminance de plus de 16 niveaux sur 255 après compensation du mouvement. Les résultats ci-dessous utilisent le même filtre adaptatif.

| Zone | [Avant le relief](avant.csv) | [Premier essai](essai/stabilite.csv) | [Après correction](stabilite.csv) |
|---|---:|---:|---:|
| Rivoli, vue entière | 0,97 % | 1,30 % | 1,12 % |
| Rivoli, arcades | 1,24 % | 1,95 % | 1,56 % |
| Seine, vue entière | 1,11 % | 1,11 % | 1,11 % |

Les ferronneries masquent désormais une version atténuée des barreaux présents dans la photo. Leur contraste baisse avec la distance. Sur les arcades, le premier essai et le second ont chacun 691 981 observations. Le contraste local moyen passe de 6,03 à 5,89, contre 5,49 avant l’ajout de relief. Les détails supplémentaires modifient aussi les occultations. Il reste davantage de variations en vol qu’avant les travaux sur cette zone. Ces fenêtres de 0,7 s ne permettent pas de conclure sur toute la ville.

Les [empreintes des traces](traces.csv) et [des captures originales](captures.csv) permettent de retrouver les mesures et les vues de contrôle locales. Les gros plans des monuments et des façades ont été pris hors chronométrage. La capture antérieure à Rivoli correspond au vol `123621305720213a5f6400b3`, le premier essai avec relief à `691561cb33a012633c4a429f`.

## Reproduction

Le jeu lit directement les 512 blocs du fichier IKA1 de 5 314 854 octets. Ils regroupent 490 992 triangles répartis entre les trois distances. La génération n’est nécessaire que pour modifier les modèles. Avec Python et NumPy, à la racine du projet, on peut la vérifier dans un dossier temporaire.

```bash
controle=$(mktemp -d)
python3 -B tools/paris_architecture.py --output "$controle/relief.ikd"
cmp "$controle/relief.ikd" assets/paris/relief.ikd
```

Pour vérifier aussi l’extraction des points bruts, utiliser Python 3.11 ou plus récent, NumPy et laspy avec lazrs. Indiquer dans `LIDAR` le dossier contenant les six fichiers COPC identifiés dans le script. Les deux reconstructions ont reproduit les fichiers livrés à l’octet près dans l’environnement de validation.

```bash
python3 -B tools/paris_architecture_survey.py --lidar "$LIDAR" --output "$controle/mesures.json"
cmp "$controle/mesures.json" tools/paris_architecture.json
```

Dans un dossier de compilation déjà configuré avec la cible Vulkan, les 55 contrôles CTest et 48 tests Python ont réussi. Les 34 modules SPIR-V et sept paires de shaders OpenGL ont été vérifiés hors ligne. Les vols matériels de cette série couvrent Vulkan à Paris uniquement.

```bash
cmake --build build --parallel 6 --target all ikaros_gpu
ctest --test-dir build --output-on-failure --parallel 4
python3 -B -m unittest discover -s tests -p 'test_*.py'
for shader in build/gpu/*.spv; do spirv-val --target-env vulkan1.1 "$shader" || exit 1; done
```

Avec les traces locales du relais, la commande suivante recalcule les tableaux de vol, de caméras, de stabilité et de reflet ainsi que les empreintes des traces, sans relancer le jeu.

```bash
python3 -B tools/analyse_phase9.py a7c0a070991945b8b5df8f5d --out runs/controle-architecture
```
