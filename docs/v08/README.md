# IKAROS 0.8.0 · Paris sur la Seine

![Tour Eiffel depuis le Champ-de-Mars, capture du moteur](paris-toits.png)

## Premier essai

Lancer `./jouer.sh --paris` depuis le dépôt, ou sélectionner **04 · Paris / La Seine** dans le menu. Le pont d’Iéna se trouve juste devant le drone. Le premier repère part vers l’arche de gauche. À la sortie, le circuit contourne la pile, emprunte l’arche voisine et revient au ponton.

- Pour une démonstration FPV, appuyer sur **C** puis **Entrée**. Sur DualSense, utiliser **Triangle** puis **Croix**. Appuyer à nouveau sur **Entrée** ou **Croix** pour prendre la main.
- Pour tenter le chrono, décoller manuellement depuis le ponton, suivre les 37 balises dans l’ordre à environ 2 m au-dessus de l’eau, puis se poser sur le H. Le temps affiché couvre le vol du décollage au posé. **G** masque ou rétablit le guidage.
- Pour explorer, choisir un départ avec **N** ou **L1 + droite** avant de décoller. **B** ou **L1 + haut** bascule entre Sport et GPS en pilotage manuel. **V** aide à viser un toit. **R** ramène au ponton.
- **L** passe du soleil rasant à l’heure bleue puis à l’éclairage classique, en qualité Élevé. **O** ouvre la photo. **J** ouvre la Blackbox. La clé de carte `paris-seine-v1` permet de rejouer le vol depuis le menu.

| Départ | Repère |
|---|---|
| 01 · Pont d’Iéna | Ponton du contre-la-montre |
| 02 · Trocadéro | Parvis de Chaillot face à la tour |
| 03 · Tour Eiffel | Sous la structure, au niveau du sol |
| 04 · Bir-Hakeim | Tablier inférieur, sous le viaduc |
| 05 · Île aux Cygnes | Allée entre les deux bras de Seine |
| 06 · Invalides | Toit avec vue vers l’ouest |

[Menu](paris-menu.png) · [Sous Iéna](paris-circuit.png) · [Bir-Hakeim](paris-bir-hakeim.png) · [Île aux Cygnes](paris-ile.png) · [Avenue de Suffren](paris-rue.png)

## Étendue et précision

Le disque jouable de **1 950 m de rayon**, soit 11,95 km², est centré sur les coordonnées Lambert-93 E 647 900, N 6 862 100. Le plafond est à 1 500 m au-dessus de la Seine. Le carré de 4 096 m de côté contient également le décor au-delà de la limite. Le niveau d’eau de référence retenu est 26,90 m. Les altitudes affichées sont relatives au fleuve.

Le moteur lit la carte sur disque. Les neuf monuments et ponts détaillés ont chacun deux versions graphiques. Seule la plus précise entre dans les tests de collision. Les 4 782 blocs du décor se chargent autour de la caméra et du drone indépendamment. Les trois archives occupent environ 98 Mio.

- Le carré de données contient 19 069 emprises extrudées, 13 765 cheminées et 22 479 arbres estimés à partir du relief, de la hauteur et de la couleur du sol. Ces totaux englobent la marge extérieure.
- Les fenêtres, garde-corps et toits de zinc sont procéduraux. Certains monuments, franchissements, quais et jardins restent simplifiés. Le relief et les façades peuvent présenter des raccords visibles à basse altitude.
- 350 voitures et cinq péniches suivent des segments en boucle avec collision. Les trajectoires se répètent. Le trafic ne simule ni priorités ni navigation réelle.

Les fichiers sont destinés au simulateur. Les dimensions et dégagements n’ont pas la précision requise pour préparer un vol réel. [Sources, crédits et licences](../../assets/paris/NOTICE.txt).

## Mesures et contrôles

```bash
./jouer.sh --benchmark-paris 2 100 1
./jouer.sh --paris-gallery 1920
./verifier.sh
```

Le test graphique consacre 20 secondes au circuit et 10 secondes à une vue élevée de la tour. La caméra est scriptée, à échelle fixe, avec une phase de chauffe hors mesure. Les trois arguments choisissent le profil (0 à 2), le pourcentage de rendu (50 à 125) et la lumière (0 classique, 1 soleil, 2 heure bleue). Vérifier la ligne `Renderer` du rapport `runs/benchmark-paris-*.txt` avant de comparer les FPS. Le CSV contient les temps de trame et, si disponibles, les temps de rendu OpenGL.

Les captures Full HD de cette page proviennent du moteur OpenGL avec Mesa llvmpipe. La session ne donnait accès ni à la Radeon 780M ni à une manette physique. Le test de rendu sur processeur vérifie le parcours et l’écriture du rapport. Les performances sur le GPU restent à mesurer.

Le test `paris` utilise les commandes du pilote automatique à 480 Hz. La démo doit franchir les 37 balises et terminer sur le ponton pour les trois vents. Les autres contrôles couvrent les six décollages, les arches et tabliers, la pile d’Iéna, les ouvertures de la tour, une péniche, l’immersion, la limite de secteur et le rechargement d’un vol sauvegardé.

| Vent configuré | Temps du pilote automatique | Vitesse verticale au posé |
|---|---|---|
| 0 m/s | 59,91 s | 0,53 m/s |
| 1,25 m/s | 60,00 s | 0,53 m/s |
| 4 m/s | 60,82 s | 0,54 m/s |

## Régénérer les données

Cette opération est facultative. Le jeu et les tests utilisent directement `assets/paris/`. Le téléchargement initial requiert une connexion et les données de l’IGN peuvent évoluer. Les téléchargements sont conservés dans `.work/paris/data/`. Les modèles et le décodeur sont contrôlés par SHA-256. La préparation utilise le ciel de `assets/perth/quay.ikp` et un compilateur C++17.

```bash
python3 -m venv .work/paris/env
.work/paris/env/bin/python -m pip install numpy scipy shapely pyproj mapbox-earcut rasterio affine requests
.work/paris/env/bin/python -B tools/paris_fetch.py
.work/paris/env/bin/python -B tools/paris_pack.py
ctest --test-dir build -R '^paris$' --output-on-failure
```

Le générateur écrit `seine.ikp` pour les modèles et le ciel, `metro.iks` pour le terrain, les bâtiments, les arbres et les véhicules, et `streets.iks` pour les distances aux chaussées, trottoirs et murs. Les formats précédents de Perth restent lisibles.
